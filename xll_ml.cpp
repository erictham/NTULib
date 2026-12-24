// xll_ml.cpp
// -----------------------------------------------------------------------------
// Excel worksheet functions for ml_core (Excel 2013+ XLL SDK, XLOPER12).
//
//   Classifiers: each _TRAIN returns a "name::version" handle
//   =NTU_ADABOOST_TRAIN(name, features, labels, [rounds], [min_leaf])
//   =NTU_DTREE_TRAIN(name, features, labels, [max_depth], [min_leaf], [min_gain])
//   =NTU_LOGIT_TRAIN(name, features, labels, [lambda])
//   =NTU_ML_PREDICT(model, features)                 predicted labels
//   =NTU_ML_PROBA(model, features, [class])          P(class) or one column per class
//   =NTU_ML_INFO(model)                              model summary table
//   =NTU_LOGIT_COEF(model, [feature_names])          term | log-odds | odds ratio
//   =NTU_DTREE_RULES(model, [feature_names])         the tree as indented rules
//
//   Clustering: results directly, no handle
//   =NTU_KMEANS(data, k, [standardize], [starts], [seed])          cluster 1..k per row
//   =NTU_KMEANS_CENTERS(data, k, [standardize], [starts], [seed])  cluster | rows | centre
//   =NTU_DBSCAN(data, eps, [min_points], [standardize])            cluster per row, 0 = noise
//
// Data layout: one observation per row, one feature per column.
//
// Integration: from xlAutoOpen, after xlGetName, call ntu_ml_register(&xDLL);
// from xlAutoClose call ntu_ml_shutdown(). No xlAutoFree12 is needed: results live in
// thread-local storage. This file does not include mlpack; ml_core.cpp does.
// -----------------------------------------------------------------------------
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX   // stop <windows.h> defining min/max macros that break std::min
#endif
#include <windows.h>
#endif
#include "xlcall.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <deque>
#include <exception>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "ml_core.hpp"

using namespace ntu::ml;

#ifdef _WIN32
#define NTU_CC __stdcall
#else
#define NTU_CC
#endif
#define NTU_EXPORT extern "C" __declspec(dllexport)

static_assert(sizeof(XCHAR) == sizeof(wchar_t), "XCHAR must be wchar_t-sized");

namespace {

const wchar_t* const kCategory = L"NTUFinLab ML";
// Help pages: <kHelpBase><slug>.html!0  (the !0 is required by Excel)
const wchar_t* const kHelpBase = L"https://erictham.github.io/NTULib/functions/";
const std::size_t kMaxXlStr = 32767;

// ---- Return buffer (one per calculation thread) ------------------------------

struct ReturnBuffer {
    XLOPER12 top;
    std::vector<XLOPER12> cells;
    std::deque<std::wstring> strings;   // deque: element addresses stay stable

    void reset() {
        cells.clear();
        strings.clear();
        top.xltype = xltypeNil;
    }
    XLOPER12 str(const std::wstring& s) {
        const std::size_t n = (std::min)(s.size(), kMaxXlStr);
        strings.emplace_back(n + 1, L'\0');
        std::wstring& b = strings.back();
        b[0] = static_cast<wchar_t>(n);                 // Pascal-style length prefix
        std::copy(s.begin(), s.begin() + static_cast<std::ptrdiff_t>(n), b.begin() + 1);
        XLOPER12 x;
        x.xltype = xltypeStr;
        x.val.str = reinterpret_cast<XCHAR*>(&b[0]);
        return x;
    }
    static XLOPER12 num(double d) {
        XLOPER12 x;
        x.xltype = xltypeNum;
        x.val.num = d;
        return x;
    }
    static XLOPER12 err(int code) {
        XLOPER12 x;
        x.xltype = xltypeErr;
        x.val.err = code;
        return x;
    }
    static XLOPER12 boolean(bool b) {
        XLOPER12 x;
        x.xltype = xltypeBool;
        x.val.xbool = b ? 1 : 0;
        return x;
    }
    LPXLOPER12 scalar(const XLOPER12& v) {
        top = v;
        return &top;
    }
    LPXLOPER12 multi(int rows, int cols) {   // call after all cells are pushed
        top.xltype = xltypeMulti;
        top.val.array.lparray = cells.data();
        top.val.array.rows = rows;
        top.val.array.columns = cols;
        return &top;
    }
    LPXLOPER12 error(int code) { return scalar(err(code)); }
};

ReturnBuffer& rb() {
    thread_local ReturnBuffer b;
    return b;
}

// ---- Argument helpers --------------------------------------------------------

DWORD baseType(const XLOPER12* x) { return x->xltype & ~(xlbitXLFree | xlbitDLLFree); }

bool isMissing(const XLOPER12* x) {
    return !x || baseType(x) == xltypeMissing || baseType(x) == xltypeNil;
}

std::wstring fmtNum(double d) {
    wchar_t buf[64];
    std::swprintf(buf, 64, L"%.15g", d);
    return buf;
}

// Text value of a cell. Returns false for errors / unsupported types.
bool cellText(const XLOPER12& x, std::wstring& out) {
    switch (baseType(&x)) {
        case xltypeStr:
            out.assign(reinterpret_cast<const wchar_t*>(x.val.str) + 1,
                       static_cast<std::size_t>(x.val.str[0]));
            return true;
        case xltypeNum: out = fmtNum(x.val.num); return true;
        case xltypeInt: out = std::to_wstring(x.val.w); return true;
        case xltypeBool: out = x.val.xbool ? L"TRUE" : L"FALSE"; return true;
        case xltypeNil:
        case xltypeMissing: out.clear(); return true;
        default: return false;
    }
}

double argDouble(const XLOPER12* x, double def) {
    if (isMissing(x)) return def;
    switch (baseType(x)) {
        case xltypeNum: return x->val.num;
        case xltypeInt: return x->val.w;
        case xltypeBool: return x->val.xbool ? 1.0 : 0.0;
        default: throw std::invalid_argument("expected a number");
    }
}

struct Grid {
    int rows = 1, cols = 1;
    const XLOPER12* cells = nullptr;
    bool isMulti = false;
    int size() const { return rows * cols; }
};

Grid asGrid(const XLOPER12* x) {
    Grid g;
    if (baseType(x) == xltypeMulti) {
        g.rows = x->val.array.rows;
        g.cols = x->val.array.columns;
        g.cells = x->val.array.lparray;
        g.isMulti = true;
    } else {
        g.cells = x;
    }
    return g;
}

bool argFlag(const XLOPER12* x, bool def) { return argDouble(x, def ? 1.0 : 0.0) != 0.0; }

// Whole number between lo and hi.
std::size_t argCount(const XLOPER12* x, double def, double lo, double hi, const char* what) {
    const double d = argDouble(x, def);
    if (!(d >= lo && d <= hi) || d != std::floor(d))
        throw std::invalid_argument(std::string(what) + " must be a whole number from " +
                                    std::to_string(static_cast<long long>(lo)) + " to " +
                                    std::to_string(static_cast<long long>(hi)));
    return static_cast<std::size_t>(d);
}

LPXLOPER12 errorText(const std::exception& ex) {
    ReturnBuffer& b = rb();
    b.reset();
    const std::string m = ex.what();
    return b.scalar(b.str(L"Error: " + std::wstring(m.begin(), m.end())));
}

// ---- Reading feature tables --------------------------------------------------

enum class RowState { Ok, Blank, Bad };

bool isBlank(const XLOPER12& x) {
    const DWORD t = baseType(&x);
    return t == xltypeNil || t == xltypeMissing || (t == xltypeStr && x.val.str[0] == 0);
}

// Appends row r to 'out' if every cell is a number (TRUE/FALSE count as 1/0).
// Blank = every cell empty. Bad = anything else; nothing is appended.
RowState readRow(const Grid& g, int r, std::vector<double>& out) {
    const std::size_t start = out.size();
    int blanks = 0;
    for (int c = 0; c < g.cols; ++c) {
        const XLOPER12& x = g.cells[r * g.cols + c];
        if (isBlank(x)) {
            ++blanks;
            continue;
        }
        switch (baseType(&x)) {
            case xltypeNum: out.push_back(x.val.num); break;
            case xltypeInt: out.push_back(x.val.w); break;
            case xltypeBool: out.push_back(x.val.xbool ? 1.0 : 0.0); break;
            default: break;
        }
    }
    if (out.size() - start == static_cast<std::size_t>(g.cols)) return RowState::Ok;
    out.resize(start);
    return blanks == g.cols ? RowState::Blank : RowState::Bad;
}

struct Table {
    Matrix X;                       // usable rows only
    std::vector<RowState> state;    // one per input row
};

Table readTable(const XLOPER12* x) {
    const Grid g = asGrid(x);
    Table t;
    t.X.cols = static_cast<std::size_t>(g.cols);
    for (int r = 0; r < g.rows; ++r) {
        t.state.push_back(readRow(g, r, t.X.v));
        if (t.state.back() == RowState::Ok) ++t.X.rows;
    }
    return t;
}

// What to show for a row that could not be used: blank stays blank, bad data is #VALUE!.
XLOPER12 unusable(ReturnBuffer& b, RowState s) {
    return s == RowState::Blank ? b.str(L"") : ReturnBuffer::err(xlerrValue);
}

LPXLOPER12 finish(ReturnBuffer& b, int rows, int cols) {
    return rows * cols == 1 ? b.scalar(b.cells[0]) : b.multi(rows, cols);
}

// ---- Training ----------------------------------------------------------------

// Reads name / features / labels, trains with fit(X, y, numClasses), returns the handle.
template <class Fit>
LPXLOPER12 train(const XLOPER12* name, const XLOPER12* features, const XLOPER12* labels, Fit fit) {
    ReturnBuffer& b = rb();
    b.reset();
    std::wstring nm;
    if (!cellText(*name, nm) || nm.empty()) throw std::invalid_argument("model name required");

    const Grid gx = asGrid(features), gy = asGrid(labels);
    if (gy.rows != 1 && gy.cols != 1) throw std::invalid_argument("labels must be one column");
    if (gx.rows != gy.size())
        throw std::invalid_argument("features and labels must have the same number of rows");

    Matrix X;
    X.cols = static_cast<std::size_t>(gx.cols);
    std::vector<const XLOPER12*> used;
    std::size_t skipped = 0;
    for (int r = 0; r < gx.rows; ++r) {
        const XLOPER12& y = gy.cells[r];
        std::wstring t;
        const bool noLabel = isBlank(y);
        const RowState s = noLabel || !cellText(y, t) ? RowState::Bad : readRow(gx, r, X.v);
        if (s == RowState::Ok) {
            used.push_back(&y);
            ++X.rows;
        } else {
            std::vector<double> scratch;    // wholly empty rows are not worth reporting
            if (!noLabel || readRow(gx, r, scratch) != RowState::Blank) ++skipped;
        }
    }
    if (used.empty()) throw std::invalid_argument("no usable training rows");

    // Classes: numbers in numeric order, FALSE before TRUE, text in alphabetical order.
    ModelEntry e;
    auto all = [&](DWORD type) {
        return std::all_of(used.begin(), used.end(),
                           [&](const XLOPER12* x) { return baseType(x) == type; });
    };
    e.kind = all(xltypeNum) ? LabelKind::Number : all(xltypeBool) ? LabelKind::Boolean : LabelKind::Text;
    std::vector<std::size_t> y(used.size());
    auto encode = [&](auto valueOf) {
        std::map<decltype(valueOf(*used[0])), std::size_t> index;
        for (const XLOPER12* x : used) index.emplace(valueOf(*x), 0);
        for (auto& kv : index) {
            kv.second = e.classes.size();
            e.classes.emplace_back();
        }
        for (std::size_t i = 0; i < used.size(); ++i) {
            y[i] = index[valueOf(*used[i])];
            cellText(*used[i], e.classes[y[i]]);
        }
    };
    if (e.kind == LabelKind::Number) encode([](const XLOPER12& x) { return x.val.num; });
    else encode([](const XLOPER12& x) { std::wstring t; cellText(x, t); return t; });
    if (e.classes.size() > 50)
        throw std::invalid_argument("more than 50 distinct labels; labels must be categories");

    e.model = fit(X, y, e.classes.size());
    e.rowsUsed = X.rows;
    e.rowsSkipped = skipped;
    const std::vector<std::size_t> p = e.model->predict(X);
    std::size_t right = 0;
    for (std::size_t i = 0; i < p.size(); ++i) right += p[i] == y[i] ? 1 : 0;
    e.trainAccuracy = static_cast<double>(right) / static_cast<double>(p.size());
    return b.scalar(b.str(ModelRegistry::instance().put(nm, std::move(e))));
}

bool lookupModel(const XLOPER12* handle, ModelEntry& e) {
    std::wstring h;
    if (!cellText(*handle, h) || h.empty()) return false;
    return ModelRegistry::instance().get(h, e);
}

XLOPER12 labelValue(ReturnBuffer& b, const ModelEntry& e, std::size_t k) {
    const std::wstring& s = e.classes[k];
    if (e.kind == LabelKind::Number) return ReturnBuffer::num(std::wcstod(s.c_str(), nullptr));
    if (e.kind == LabelKind::Boolean) return ReturnBuffer::boolean(s == L"TRUE");
    return b.str(s);
}

// Feature names from an optional range; x1, x2, ... where missing.
std::vector<std::wstring> featureNames(const XLOPER12* names, std::size_t n) {
    std::vector<std::wstring> out(n);
    if (!isMissing(names)) {
        const Grid g = asGrid(names);
        if (static_cast<std::size_t>(g.size()) != n)
            throw std::invalid_argument("feature_names needs one name per feature");
        for (std::size_t i = 0; i < n; ++i)
            if (!cellText(g.cells[i], out[i])) out[i].clear();
    }
    for (std::size_t i = 0; i < n; ++i)
        if (out[i].empty()) out[i] = L"x" + std::to_wstring(i + 1);
    return out;
}

std::wstring fmtShort(double d) {
    wchar_t buf[64];
    std::swprintf(buf, 64, L"%.6g", d);
    return buf;
}

KMeansResult runKMeans(const Table& t, const XLOPER12* k, const XLOPER12* standardize,
                       const XLOPER12* starts, const XLOPER12* seed) {
    if (isMissing(k)) throw std::invalid_argument("k required");
    return kmeans(t.X, argCount(k, 0, 1, 1000, "k"), argCount(starts, 10, 1, 1000, "starts"),
                  static_cast<unsigned>(argCount(seed, 1, 0, 2147483647, "seed")),
                  argFlag(standardize, false));
}

// One cluster number per input row.
LPXLOPER12 clusterColumn(const Table& t, const std::vector<std::size_t>& labels) {
    ReturnBuffer& b = rb();
    b.reset();
    std::size_t next = 0;
    for (RowState s : t.state)
        b.cells.push_back(s == RowState::Ok
                              ? ReturnBuffer::num(static_cast<double>(labels[next++]))
                              : unusable(b, s));
    return finish(b, static_cast<int>(t.state.size()), 1);
}

}  // namespace

// =============================================================================
// Classifiers
// =============================================================================

NTU_EXPORT LPXLOPER12 NTU_CC NtuAdaBoostTrain(LPXLOPER12 name, LPXLOPER12 features,
                                              LPXLOPER12 labels, LPXLOPER12 rounds,
                                              LPXLOPER12 minLeaf) {
    try {
        const std::size_t n = argCount(rounds, 50, 1, 10000, "rounds");
        const std::size_t leaf = argCount(minLeaf, 1, 1, 1000000, "min_leaf");
        return train(name, features, labels,
                     [&](const Matrix& X, const std::vector<std::size_t>& y, std::size_t K) {
                         return trainAdaBoost(X, y, K, n, leaf);
                     });
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuDTreeTrain(LPXLOPER12 name, LPXLOPER12 features,
                                           LPXLOPER12 labels, LPXLOPER12 maxDepth,
                                           LPXLOPER12 minLeaf, LPXLOPER12 minGain) {
    try {
        const std::size_t depth = argCount(maxDepth, 5, 0, 100, "max_depth");
        const std::size_t leaf = argCount(minLeaf, 5, 1, 1000000, "min_leaf");
        const double gain = argDouble(minGain, 1e-7);
        if (!(gain >= 0.0 && gain < 1.0))
            throw std::invalid_argument("min_gain must be at least 0 and less than 1");
        return train(name, features, labels,
                     [&](const Matrix& X, const std::vector<std::size_t>& y, std::size_t K) {
                         return trainDecisionTree(X, y, K, depth, leaf, gain);
                     });
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuLogitTrain(LPXLOPER12 name, LPXLOPER12 features,
                                           LPXLOPER12 labels, LPXLOPER12 lambda) {
    try {
        const double l = argDouble(lambda, 0.0);
        if (!(l >= 0.0)) throw std::invalid_argument("lambda must be >= 0");
        return train(name, features, labels,
                     [&](const Matrix& X, const std::vector<std::size_t>& y, std::size_t K) {
                         return trainLogistic(X, y, K, l);
                     });
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuMlPredict(LPXLOPER12 handle, LPXLOPER12 features) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        const Table t = readTable(features);
        if (t.X.cols != e.model->numFeatures) return rb().error(xlerrValue);
        const std::vector<std::size_t> p = e.model->predict(t.X);
        ReturnBuffer& b = rb();
        b.reset();
        std::size_t next = 0;
        for (RowState s : t.state)
            b.cells.push_back(s == RowState::Ok ? labelValue(b, e, p[next++]) : unusable(b, s));
        return finish(b, static_cast<int>(t.state.size()), 1);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuMlProba(LPXLOPER12 handle, LPXLOPER12 features, LPXLOPER12 cls) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        const std::size_t K = e.classes.size();
        std::size_t first = 0, count = K;                // default: one column per class
        if (!isMissing(cls)) {
            std::wstring c;
            if (!cellText(*cls, c)) return rb().error(xlerrValue);
            const auto it = std::find(e.classes.begin(), e.classes.end(), c);
            if (it == e.classes.end()) return rb().error(xlerrValue);
            first = static_cast<std::size_t>(it - e.classes.begin());
            count = 1;
        }
        const Table t = readTable(features);
        if (t.X.cols != e.model->numFeatures) return rb().error(xlerrValue);
        const std::vector<double> p = e.model->proba(t.X);
        ReturnBuffer& b = rb();
        b.reset();
        std::size_t next = 0;
        for (RowState s : t.state) {
            for (std::size_t k = first; k < first + count; ++k)
                b.cells.push_back(s == RowState::Ok ? ReturnBuffer::num(p[next * K + k])
                                                    : unusable(b, s));
            if (s == RowState::Ok) ++next;
        }
        return finish(b, static_cast<int>(t.state.size()), static_cast<int>(count));
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuMlInfo(LPXLOPER12 handle) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        ReturnBuffer& b = rb();
        b.reset();
        auto row = [&](const std::wstring& k, const XLOPER12& v) {
            b.cells.push_back(b.str(k));
            b.cells.push_back(v);
        };
        row(L"model", b.str(e.name + L"::" + std::to_wstring(e.version)));
        row(L"algorithm", b.str(e.model->algorithm()));
        row(L"rows used", ReturnBuffer::num(static_cast<double>(e.rowsUsed)));
        row(L"rows skipped", ReturnBuffer::num(static_cast<double>(e.rowsSkipped)));
        row(L"features", ReturnBuffer::num(static_cast<double>(e.model->numFeatures)));
        row(L"training accuracy", ReturnBuffer::num(e.trainAccuracy));
        for (const auto& s : e.model->settings()) row(s.first, ReturnBuffer::num(s.second));
        for (std::size_t k = 0; k < e.classes.size(); ++k)
            row(L"class " + std::to_wstring(k + 1), labelValue(b, e, k));
        return b.multi(static_cast<int>(b.cells.size() / 2), 2);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuLogitCoef(LPXLOPER12 handle, LPXLOPER12 names) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        const std::vector<double> c = e.model->coefficients();
        if (c.empty()) throw std::invalid_argument("not a logistic regression model");
        const std::vector<std::wstring> f = featureNames(names, e.model->numFeatures);
        ReturnBuffer& b = rb();
        b.reset();
        b.cells.push_back(b.str(L"term"));
        b.cells.push_back(b.str(L"log-odds of " + e.classes[1]));
        b.cells.push_back(b.str(L"odds ratio"));
        for (std::size_t i = 0; i < c.size(); ++i) {
            const double odds = std::exp(c[i]);
            b.cells.push_back(b.str(i == 0 ? L"intercept" : f[i - 1]));
            b.cells.push_back(ReturnBuffer::num(c[i]));
            b.cells.push_back(std::isfinite(odds) ? ReturnBuffer::num(odds)
                                                  : ReturnBuffer::err(xlerrNum));
        }
        return b.multi(static_cast<int>(c.size()) + 1, 3);
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuDTreeRules(LPXLOPER12 handle, LPXLOPER12 names) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        const std::vector<RuleLine> rules = e.model->rules();
        if (rules.empty()) throw std::invalid_argument("not a decision tree model");
        const std::vector<std::wstring> f = featureNames(names, e.model->numFeatures);
        ReturnBuffer& b = rb();
        b.reset();
        for (const RuleLine& r : rules) {
            std::wstring s;
            if (r.feature < 0) {
                s = L"all rows";
            } else {
                s.assign(static_cast<std::size_t>(r.depth) * 4, L' ');
                s += f[static_cast<std::size_t>(r.feature)] + (r.lessEqual ? L" <= " : L" > ") +
                     fmtShort(r.threshold);
            }
            if (r.leaf)
                s += L"  ->  " + e.classes[r.majority] + L" (" + fmtShort(std::round(r.share * 100)) +
                     L"% of " + std::to_wstring(r.rows) + L" rows)";
            b.cells.push_back(b.str(s));
        }
        return finish(b, static_cast<int>(rules.size()), 1);
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

// =============================================================================
// Clustering
// =============================================================================

NTU_EXPORT LPXLOPER12 NTU_CC NtuKMeans(LPXLOPER12 data, LPXLOPER12 k, LPXLOPER12 standardize,
                                       LPXLOPER12 starts, LPXLOPER12 seed) {
    try {
        const Table t = readTable(data);
        return clusterColumn(t, runKMeans(t, k, standardize, starts, seed).labels);
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuKMeansCenters(LPXLOPER12 data, LPXLOPER12 k,
                                              LPXLOPER12 standardize, LPXLOPER12 starts,
                                              LPXLOPER12 seed) {
    try {
        const Table t = readTable(data);
        const KMeansResult r = runKMeans(t, k, standardize, starts, seed);
        ReturnBuffer& b = rb();
        b.reset();
        b.cells.push_back(b.str(L"cluster"));
        b.cells.push_back(b.str(L"rows"));
        for (std::size_t j = 0; j < r.centers.cols; ++j)
            b.cells.push_back(b.str(L"x" + std::to_wstring(j + 1)));
        for (std::size_t c = 0; c < r.centers.rows; ++c) {
            b.cells.push_back(ReturnBuffer::num(static_cast<double>(c + 1)));
            b.cells.push_back(ReturnBuffer::num(static_cast<double>(r.sizes[c])));
            for (std::size_t j = 0; j < r.centers.cols; ++j)
                b.cells.push_back(ReturnBuffer::num(r.centers.row(c)[j]));
        }
        return b.multi(static_cast<int>(r.centers.rows) + 1, static_cast<int>(r.centers.cols) + 2);
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuDbscan(LPXLOPER12 data, LPXLOPER12 eps, LPXLOPER12 minPoints,
                                       LPXLOPER12 standardize) {
    try {
        const double e = argDouble(eps, 0.0);
        if (!(e > 0.0)) throw std::invalid_argument("eps must be > 0");
        const std::size_t m = argCount(minPoints, 5, 1, 1000000, "min_points");
        const bool z = argFlag(standardize, false);
        const Table t = readTable(data);
        return clusterColumn(t, dbscan(t.X, e, m, z));
    } catch (const std::exception& ex) {
        return errorText(ex);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

// =============================================================================
// Registration
// =============================================================================

namespace {

struct FnSpec {
    const wchar_t* proc;   // exported C name
    const wchar_t* type;   // Q = XLOPER12 value, $ = thread-safe
    const wchar_t* name;   // worksheet name
    const wchar_t* args;
    const wchar_t* help;
    const wchar_t* slug;   // help page file name, e.g. ntu-ml-predict
    std::vector<const wchar_t*> argHelp;
};

const std::vector<FnSpec>& specs() {
    static const wchar_t* const kX = L"Range of numbers: one row per observation, one column per feature";
    static const wchar_t* const kY = L"One column of labels, one per row: text, numbers or TRUE/FALSE";
    static const wchar_t* const kH = L"Handle from a _TRAIN function";
    static const wchar_t* const kN = L"Optional range with one name per feature (default x1, x2, ...)";
    static const wchar_t* const kZ = L"TRUE rescales each column to mean 0, sd 1 first (default FALSE)";
    static const wchar_t* const kS = L"Random starts; the best is kept (default 10)";
    static const wchar_t* const kR = L"Random seed (default 1); the same seed gives the same clusters";
    static const std::vector<FnSpec> s = {
        {L"NtuAdaBoostTrain", L"QQQQQQ$", L"NTU_ADABOOST_TRAIN", L"name,features,labels,rounds,min_leaf",
         L"Trains an AdaBoost classifier (boosted decision stumps); returns a model handle.",
         L"ntu-adaboost-train",
         {L"Model name", kX, kY, L"Boosting rounds (default 50)", L"Fewest rows in a leaf (default 1)"}},
        {L"NtuDTreeTrain", L"QQQQQQQ$", L"NTU_DTREE_TRAIN",
         L"name,features,labels,max_depth,min_leaf,min_gain",
         L"Trains a decision tree classifier; returns a model handle.", L"ntu-dtree-train",
         {L"Model name", kX, kY, L"Most splits from root to leaf (default 5, 0 = no limit)",
          L"Fewest rows in a leaf (default 5)", L"Smallest Gini gain worth a split (default 1E-7)"}},
        {L"NtuLogitTrain", L"QQQQQ$", L"NTU_LOGIT_TRAIN", L"name,features,labels,lambda",
         L"Trains a two-class logistic regression; returns a model handle.", L"ntu-logit-train",
         {L"Model name", kX, kY, L"L2 (ridge) penalty, >= 0 (default 0)"}},
        {L"NtuMlPredict", L"QQQ$", L"NTU_ML_PREDICT", L"model,features",
         L"Predicted label for each row, from a trained model.", L"ntu-ml-predict", {kH, kX}},
        {L"NtuMlProba", L"QQQQ$", L"NTU_ML_PROBA", L"model,features,class",
         L"Class probability for each row, or one column per class if class is omitted.",
         L"ntu-ml-proba", {kH, kX, L"Optional class label"}},
        {L"NtuMlInfo", L"QQ$", L"NTU_ML_INFO", L"model",
         L"Summary of a trained model (rows, features, training accuracy, settings, classes).",
         L"ntu-ml-info", {kH}},
        {L"NtuLogitCoef", L"QQQ$", L"NTU_LOGIT_COEF", L"model,feature_names",
         L"Coefficients and odds ratios of a logistic regression.", L"ntu-logit-coef",
         {L"Handle from NTU_LOGIT_TRAIN", kN}},
        {L"NtuDTreeRules", L"QQQ$", L"NTU_DTREE_RULES", L"model,feature_names",
         L"The splits of a decision tree, one per row, indented by depth.", L"ntu-dtree-rules",
         {L"Handle from NTU_DTREE_TRAIN", kN}},
        {L"NtuKMeans", L"QQQQQQ$", L"NTU_KMEANS", L"data,k,standardize,starts,seed",
         L"k-means clustering: cluster number (1 to k) for each row.", L"ntu-kmeans",
         {kX, L"Number of clusters", kZ, kS, kR}},
        {L"NtuKMeansCenters", L"QQQQQQ$", L"NTU_KMEANS_CENTERS", L"data,k,standardize,starts,seed",
         L"k-means clustering: size and centre of each cluster, in the units of the data.",
         L"ntu-kmeans-centers", {kX, L"Number of clusters", kZ, kS, kR}},
        {L"NtuDbscan", L"QQQQQ$", L"NTU_DBSCAN", L"data,eps,min_points,standardize",
         L"DBSCAN clustering: cluster number for each row, 0 = noise.", L"ntu-dbscan",
         {kX, L"Neighbourhood radius, > 0",
          L"Points within eps, itself included, that make a core point (default 5)", kZ}},
    };
    return s;
}

}  // namespace

// Call from xlAutoOpen with the DLL name obtained via xlGetName.
// Returns the number of functions registered successfully.
NTU_EXPORT int NTU_CC ntu_ml_register(LPXLOPER12 xDLL) {
    int ok = 0;
    for (const FnSpec& f : specs()) {
        std::deque<std::wstring> store;
        std::vector<XLOPER12> ops;
        auto addStr = [&](const wchar_t* w) {
            const std::wstring t(w);
            store.emplace_back(t.size() + 1, L'\0');
            std::wstring& s = store.back();
            s[0] = static_cast<wchar_t>(t.size());
            std::copy(t.begin(), t.end(), s.begin() + 1);
            XLOPER12 x;
            x.xltype = xltypeStr;
            x.val.str = reinterpret_cast<XCHAR*>(&s[0]);
            ops.push_back(x);
        };

        ops.push_back(*xDLL);
        addStr(f.proc);
        addStr(f.type);
        addStr(f.name);
        addStr(f.args);
        XLOPER12 macroType;
        macroType.xltype = xltypeNum;
        macroType.val.num = 1;                 // 1 = worksheet function
        ops.push_back(macroType);
        addStr(kCategory);
        addStr(L"");                           // shortcut
        const std::wstring helpTopic = std::wstring(kHelpBase) + f.slug + L".html!0";
        addStr(helpTopic.c_str());             // help topic: opens the function's web page
        addStr(f.help);
        for (const wchar_t* a : f.argHelp) addStr(a);
        addStr(L"");                           // Function Wizard truncation work-around

        std::vector<LPXLOPER12> ptrs;
        for (XLOPER12& o : ops) ptrs.push_back(&o);

        XLOPER12 res;
        if (Excel12v(xlfRegister, &res, static_cast<int>(ptrs.size()), ptrs.data()) ==
            xlretSuccess) {
            ++ok;
            LPXLOPER12 pr = &res;
            Excel12v(xlFree, nullptr, 1, &pr);
        }
    }
    return ok;
}

// Free trained models (call from xlAutoClose).
NTU_EXPORT void NTU_CC ntu_ml_shutdown(void) { ModelRegistry::instance().clear(); }
