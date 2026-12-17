// xll_sentiment.cpp
// -----------------------------------------------------------------------------
// Excel worksheet functions for sentiment_core (Excel 2013+ XLL SDK, XLOPER12).
//
//   =NTU_SENTIMENT(text, [custom_lexicon])               compound score  [-1, 1]
//   =NTU_SENTIMENT_LABEL(text, [threshold], [custom_lexicon])  Positive/Negative/Neutral
//   =NTU_SENTIMENT_DETAIL(text, [custom_lexicon])        compound | pos | neg | hits
//   =NTU_NB_TRAIN(name, texts, labels, [alpha], [use_bigrams])  -> "name::version"
//   =NTU_NB_PREDICT(model, text)                         predicted label
//   =NTU_NB_PROBA(model, text, [class])                  P(class) or one column per class
//   =NTU_NB_TOPWORDS(model, class, [n])                  n x 2: feature | log-odds
//   =NTU_NB_INFO(model)                                  model summary table
//   =NTU_NB_SAVE(model, path)                            writes model to a text file
//   =NTU_NB_LOAD(path, [name])                           loads it back -> handle
//
// 'text' may be a single cell or a range; range input spills (dynamic arrays) or
// can be array-entered in older Excel. custom_lexicon is a 2-column range:
// word/phrase | valence (use 0 to neutralise a built-in word).
//
// Integration with an existing XLL (NTULib / NTUFinLab):
//   * Add sentiment_core.cpp and this file to the Visual Studio project
//     (compile as C++17; turn precompiled headers off for these two files).
//   * From your existing xlAutoOpen, after xlGetName, call
//         ntu_sentiment_register(&xDLL);
//   * No xlAutoFree12 is needed: results live in thread-local storage, which
//     Microsoft documents as safe for thread-safe ("$") functions.
//   * To build this file as its own XLL instead, define NTU_SENTIMENT_STANDALONE.
// -----------------------------------------------------------------------------
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX   // stop <windows.h> defining min/max macros that break std::min
#endif
#include <windows.h>
#endif
#include "xlcall.h"

#include <algorithm>
#include <cwchar>
#include <deque>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "sentiment_core.hpp"

using namespace ntu::sentiment;

#ifdef _WIN32
#define NTU_CC __stdcall
#else
#define NTU_CC
#endif
#define NTU_EXPORT extern "C" __declspec(dllexport)

static_assert(sizeof(XCHAR) == sizeof(wchar_t), "XCHAR must be wchar_t-sized");

namespace {

const wchar_t* const kCategory = L"NTUFinLab Text";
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

bool argBool(const XLOPER12* x, bool def) { return argDouble(x, def ? 1.0 : 0.0) != 0.0; }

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

// Optional 2-column override range: term | valence.
std::unique_ptr<Lexicon> parseOverrides(const XLOPER12* x) {
    if (isMissing(x)) return nullptr;
    Grid g = asGrid(x);
    if (g.cols < 2) throw std::invalid_argument("custom_lexicon needs 2 columns");
    auto lex = std::make_unique<Lexicon>();
    for (int r = 0; r < g.rows; ++r) {
        const XLOPER12& term = g.cells[r * g.cols];
        const XLOPER12& val = g.cells[r * g.cols + 1];
        std::wstring t;
        if (!cellText(term, t) || t.empty()) continue;
        if (baseType(&val) != xltypeNum) continue;   // skip header rows etc.
        lex->set(t, val.val.num);
    }
    return lex;
}

// Apply f(text) -> XLOPER12 to every cell; same shape out as in.
template <class F>
LPXLOPER12 mapText(const XLOPER12* in, F f) {
    ReturnBuffer& b = rb();
    b.reset();
    const Grid g = asGrid(in);
    b.cells.reserve(static_cast<std::size_t>(g.size()));
    for (int i = 0; i < g.size(); ++i) {
        const XLOPER12& c = g.cells[i];
        std::wstring t;
        if (!cellText(c, t)) {
            b.cells.push_back(baseType(&c) == xltypeErr ? ReturnBuffer::err(c.val.err)
                                                        : ReturnBuffer::err(xlerrValue));
        } else if (t.empty() && g.isMulti) {
            b.cells.push_back(b.str(L""));            // keep blanks blank in spilled output
        } else {
            b.cells.push_back(f(b, t));
        }
    }
    return g.isMulti ? b.multi(g.rows, g.cols) : b.scalar(b.cells[0]);
}

bool lookupModel(const XLOPER12* handle, ModelEntry& e) {
    std::wstring h;
    if (!cellText(*handle, h) || h.empty()) return false;
    return ModelRegistry::instance().get(h, e);
}

XLOPER12 labelValue(ReturnBuffer& b, const ModelEntry& e, const std::wstring& label) {
    if (e.numericLabels) return ReturnBuffer::num(std::wcstod(label.c_str(), nullptr));
    return b.str(label);
}

}  // namespace

// =============================================================================
// Lexicon functions
// =============================================================================

NTU_EXPORT LPXLOPER12 NTU_CC NtuSentiment(LPXLOPER12 text, LPXLOPER12 custom) {
    try {
        auto ov = parseOverrides(custom);
        const Lexicon& lex = Lexicon::builtIn();
        return mapText(text, [&](ReturnBuffer&, const std::wstring& t) {
            return ReturnBuffer::num(lex.score(t, ov.get()).compound);
        });
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuSentimentLabel(LPXLOPER12 text, LPXLOPER12 threshold,
                                               LPXLOPER12 custom) {
    try {
        const double th = argDouble(threshold, 0.05);
        auto ov = parseOverrides(custom);
        const Lexicon& lex = Lexicon::builtIn();
        return mapText(text, [&](ReturnBuffer& b, const std::wstring& t) {
            return b.str(labelFromScore(lex.score(t, ov.get()).compound, th));
        });
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuSentimentDetail(LPXLOPER12 text, LPXLOPER12 custom) {
    try {
        auto ov = parseOverrides(custom);
        const Lexicon& lex = Lexicon::builtIn();
        ReturnBuffer& b = rb();
        b.reset();
        const Grid g = asGrid(text);
        for (int i = 0; i < g.size(); ++i) {
            std::wstring t;
            if (!cellText(g.cells[i], t)) {
                for (int k = 0; k < 4; ++k) b.cells.push_back(ReturnBuffer::err(xlerrValue));
                continue;
            }
            const LexiconScore s = lex.score(t, ov.get());
            b.cells.push_back(ReturnBuffer::num(s.compound));
            b.cells.push_back(ReturnBuffer::num(s.positive));
            b.cells.push_back(ReturnBuffer::num(s.negative));
            b.cells.push_back(ReturnBuffer::num(s.hits));
        }
        return b.multi(g.size(), 4);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

// =============================================================================
// Naive Bayes functions
// =============================================================================

NTU_EXPORT LPXLOPER12 NTU_CC NtuNbTrain(LPXLOPER12 name, LPXLOPER12 texts, LPXLOPER12 labels,
                                        LPXLOPER12 alpha, LPXLOPER12 bigrams) {
    ReturnBuffer& b = rb();
    b.reset();
    try {
        std::wstring nm;
        if (!cellText(*name, nm) || nm.empty()) return b.scalar(b.str(L"Error: model name required"));

        const Grid gt = asGrid(texts), gl = asGrid(labels);
        if (gt.size() != gl.size())
            return b.scalar(b.str(L"Error: texts and labels must be the same size"));

        std::vector<std::wstring> X, y;
        bool numeric = true;
        for (int i = 0; i < gt.size(); ++i) {
            std::wstring t, l;
            if (!cellText(gt.cells[i], t) || !cellText(gl.cells[i], l)) continue;
            if (t.empty() || l.empty()) continue;                 // skip blank rows
            if (baseType(&gl.cells[i]) != xltypeNum) numeric = false;
            X.push_back(t);
            y.push_back(l);
        }

        NaiveBayes::Options opt;
        opt.alpha = argDouble(alpha, 1.0);
        opt.bigrams = argBool(bigrams, true);

        auto model = std::make_shared<NaiveBayes>();
        model->train(X, y, opt);
        const std::wstring handle = ModelRegistry::instance().put(nm, model, numeric);
        return b.scalar(b.str(handle));
    } catch (const std::exception& ex) {
        std::string m = ex.what();
        return b.scalar(b.str(L"Error: " + std::wstring(m.begin(), m.end())));
    } catch (...) {
        return b.error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuNbPredict(LPXLOPER12 handle, LPXLOPER12 text) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        return mapText(text, [&](ReturnBuffer& b, const std::wstring& t) {
            return labelValue(b, e, e.model->predict(t));
        });
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuNbProba(LPXLOPER12 handle, LPXLOPER12 text, LPXLOPER12 cls) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);

        if (!isMissing(cls)) {                         // one probability per text
            std::wstring c;
            if (!cellText(*cls, c)) return rb().error(xlerrValue);
            const int k = e.model->classIndex(c);
            if (k < 0) return rb().error(xlerrValue);
            return mapText(text, [&](ReturnBuffer&, const std::wstring& t) {
                return ReturnBuffer::num(e.model->predictProba(t)[static_cast<std::size_t>(k)]);
            });
        }

        // No class: one row per text, one column per class (order as NTU_NB_INFO).
        ReturnBuffer& b = rb();
        b.reset();
        const Grid g = asGrid(text);
        const int K = static_cast<int>(e.model->classes().size());
        for (int i = 0; i < g.size(); ++i) {
            std::wstring t;
            if (!cellText(g.cells[i], t)) {
                for (int k = 0; k < K; ++k) b.cells.push_back(ReturnBuffer::err(xlerrValue));
                continue;
            }
            for (double p : e.model->predictProba(t)) b.cells.push_back(ReturnBuffer::num(p));
        }
        return b.multi(g.size(), K);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuNbTopWords(LPXLOPER12 handle, LPXLOPER12 cls, LPXLOPER12 n) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        std::wstring c;
        if (!cellText(*cls, c) || e.model->classIndex(c) < 0) return rb().error(xlerrValue);
        const double nn = argDouble(n, 10.0);
        if (nn < 1) return rb().error(xlerrNum);

        const auto top = e.model->topFeatures(c, static_cast<std::size_t>(nn));
        ReturnBuffer& b = rb();
        b.reset();
        if (top.empty()) return b.error(xlerrNA);
        for (const auto& kv : top) {
            b.cells.push_back(b.str(kv.first));
            b.cells.push_back(ReturnBuffer::num(kv.second));
        }
        return b.multi(static_cast<int>(top.size()), 2);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

NTU_EXPORT LPXLOPER12 NTU_CC NtuNbInfo(LPXLOPER12 handle) {
    try {
        ModelEntry e;
        if (!lookupModel(handle, e)) return rb().error(xlerrNA);
        const NaiveBayes& m = *e.model;
        ReturnBuffer& b = rb();
        b.reset();
        auto row = [&](const std::wstring& k, const XLOPER12& v) {
            b.cells.push_back(b.str(k));
            b.cells.push_back(v);
        };
        row(L"model", b.str(e.name + L"::" + std::to_wstring(e.version)));
        row(L"documents", ReturnBuffer::num(static_cast<double>(m.documents())));
        row(L"vocabulary", ReturnBuffer::num(static_cast<double>(m.vocabularySize())));
        row(L"alpha", ReturnBuffer::num(m.options().alpha));
        row(L"bigrams", ReturnBuffer::boolean(m.options().bigrams));
        for (std::size_t k = 0; k < m.classes().size(); ++k)
            row(L"docs in class " + m.classes()[k],
                ReturnBuffer::num(static_cast<double>(m.documents(k))));
        return b.multi(static_cast<int>(b.cells.size() / 2), 2);
    } catch (...) {
        return rb().error(xlerrValue);
    }
}

// =============================================================================
// Persistence functions
// =============================================================================

namespace {
std::wstring exceptionText(const std::exception& ex) {
    return L"Error: " + fromUtf8(ex.what());
}
}  // namespace

// Writes whenever it recalculates, i.e. after NTU_NB_TRAIN produces a new handle.
NTU_EXPORT LPXLOPER12 NTU_CC NtuNbSave(LPXLOPER12 handle, LPXLOPER12 path) {
    ReturnBuffer& b = rb();
    b.reset();
    try {
        std::wstring h, p;
        if (!cellText(*handle, h) || h.empty()) return b.error(xlerrNA);
        if (!cellText(*path, p) || p.empty()) return b.scalar(b.str(L"Error: path required"));
        const std::wstring written = ModelRegistry::instance().saveToFile(h, p);
        return b.scalar(b.str(L"Saved " + h + L" to " + written));
    } catch (const std::exception& ex) {
        return b.scalar(b.str(exceptionText(ex)));
    } catch (...) {
        return b.error(xlerrValue);
    }
}

// Registered volatile so models come back by themselves when a workbook is reopened.
// Unchanged files are not re-read and keep the same handle.
NTU_EXPORT LPXLOPER12 NTU_CC NtuNbLoad(LPXLOPER12 path, LPXLOPER12 name) {
    ReturnBuffer& b = rb();
    b.reset();
    try {
        std::wstring p, n;
        if (!cellText(*path, p) || p.empty()) return b.scalar(b.str(L"Error: path required"));
        if (!cellText(*name, n)) return b.error(xlerrValue);
        return b.scalar(b.str(ModelRegistry::instance().loadFromFile(p, n)));
    } catch (const std::exception& ex) {
        return b.scalar(b.str(exceptionText(ex)));
    } catch (...) {
        return b.error(xlerrValue);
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
    const wchar_t* slug;   // help page file name, e.g. ntu-sentiment
    std::vector<const wchar_t*> argHelp;
};

const std::vector<FnSpec>& specs() {
    static const std::vector<FnSpec> s = {
        {L"NtuSentiment", L"QQQ$", L"NTU_SENTIMENT", L"text,custom_lexicon",
         L"Lexicon sentiment score in [-1, 1] (negation, intensifiers, 'but' aware).",
         L"ntu-sentiment",
         {L"Text cell or range", L"Optional 2-column range: word or phrase | valence"}},
        {L"NtuSentimentLabel", L"QQQQ$", L"NTU_SENTIMENT_LABEL",
         L"text,threshold,custom_lexicon", L"Positive / Negative / Neutral from the lexicon score.",
         L"ntu-sentiment-label",
         {L"Text cell or range", L"Neutral band half-width (default 0.05)",
          L"Optional 2-column range: word or phrase | valence"}},
        {L"NtuSentimentDetail", L"QQQ$", L"NTU_SENTIMENT_DETAIL", L"text,custom_lexicon",
         L"Returns compound | positive share | negative share | lexicon hits per text.",
         L"ntu-sentiment-detail",
         {L"Text cell or range", L"Optional 2-column range: word or phrase | valence"}},
        {L"NtuNbTrain", L"QQQQQQ$", L"NTU_NB_TRAIN", L"name,texts,labels,alpha,use_bigrams",
         L"Trains a multinomial Naive Bayes text classifier; returns a model handle.",
         L"ntu-nb-train",
         {L"Model name", L"Range of training texts", L"Range of labels (same size)",
          L"Smoothing (default 1)", L"Include word pairs (default TRUE)"}},
        {L"NtuNbPredict", L"QQQ$", L"NTU_NB_PREDICT", L"model,text",
         L"Predicted label from a trained Naive Bayes model.",
         L"ntu-nb-predict",
         {L"Handle from NTU_NB_TRAIN", L"Text cell or range"}},
        {L"NtuNbProba", L"QQQQ$", L"NTU_NB_PROBA", L"model,text,class",
         L"Class probability, or one column per class if class is omitted.",
         L"ntu-nb-proba",
         {L"Handle from NTU_NB_TRAIN", L"Text cell or range", L"Optional class label"}},
        {L"NtuNbTopWords", L"QQQQ$", L"NTU_NB_TOPWORDS", L"model,class,n",
         L"Most indicative features of a class with their log-odds.",
         L"ntu-nb-topwords",
         {L"Handle from NTU_NB_TRAIN", L"Class label", L"Number of features (default 10)"}},
        {L"NtuNbInfo", L"QQ$", L"NTU_NB_INFO", L"model",
         L"Summary of a trained model (documents, vocabulary, classes).",
         L"ntu-nb-info",
         {L"Handle from NTU_NB_TRAIN"}},
        {L"NtuNbSave", L"QQQ$", L"NTU_NB_SAVE", L"model,path",
         L"Saves a trained model to a UTF-8 text file; rewrites it after each retrain.",
         L"ntu-nb-save",
         {L"Handle from NTU_NB_TRAIN", L"Full file path, e.g. C:\\Models\\headlines.ntunb"}},
        {L"NtuNbLoad", L"QQQ!$", L"NTU_NB_LOAD", L"path,name",
         L"Loads a saved model and returns a handle for NTU_NB_PREDICT and friends.",
         L"ntu-nb-load",
         {L"Full path of a file written by NTU_NB_SAVE",
          L"Optional model name (default: file name without extension)"}},
    };
    return s;
}

}  // namespace

// Call from xlAutoOpen with the DLL name obtained via xlGetName.
// Returns the number of functions registered successfully.
NTU_EXPORT int NTU_CC ntu_sentiment_register(LPXLOPER12 xDLL) {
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

// Optional: free trained models (e.g. from xlAutoClose).
NTU_EXPORT void NTU_CC ntu_sentiment_shutdown(void) { ModelRegistry::instance().clear(); }

#ifdef NTU_SENTIMENT_STANDALONE
NTU_EXPORT int NTU_CC xlAutoOpen(void) {
    XLOPER12 xDLL;
    Excel12v(xlGetName, &xDLL, 0, nullptr);
    ntu_sentiment_register(&xDLL);
    LPXLOPER12 p = &xDLL;
    Excel12v(xlFree, nullptr, 1, &p);
    return 1;
}

NTU_EXPORT int NTU_CC xlAutoClose(void) {
    ntu_sentiment_shutdown();
    return 1;
}
#endif
