// ml_core.cpp
// -----------------------------------------------------------------------------
// The only file that includes mlpack. See h/ml_core.hpp for the interface.
//
// Armadillo is used without BLAS/LAPACK: nothing here needs them, so the XLL has no
// OpenBLAS DLL to ship and links with the static runtime (/MT). OpenMP is left off
// for the same reason (vcomp140.dll).
// -----------------------------------------------------------------------------
#define ARMA_DONT_USE_WRAPPER
#define ARMA_DONT_USE_BLAS
#define ARMA_DONT_USE_LAPACK
#define ARMA_DONT_USE_ARPACK
#define ARMA_DONT_USE_SUPERLU
#define ARMA_DONT_USE_HDF5
#define ARMA_DONT_USE_OPENMP
#define ARMA_DONT_PRINT_ERRORS
#define ARMA_WARN_LEVEL 0

#include <mlpack/core.hpp>
#include <mlpack/methods/adaboost.hpp>
#include <mlpack/methods/decision_tree.hpp>
#include <mlpack/methods/kmeans.hpp>
#include <mlpack/methods/logistic_regression.hpp>
#include <mlpack/methods/range_search.hpp>

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <limits>
#include <stdexcept>

#include "ml_core.hpp"

namespace ntu {
namespace ml {

namespace {

using Labels = arma::Row<size_t>;

// View of X as mlpack expects it (features x observations). No copy is made.
arma::mat view(const Matrix& X) {
    return arma::mat(const_cast<double*>(X.v.data()), X.cols, X.rows, false, true);
}

Labels toLabels(const std::vector<std::size_t>& y) {
    Labels l(y.size());
    for (std::size_t i = 0; i < y.size(); ++i) l[i] = y[i];
    return l;
}

void checkTraining(const Matrix& X, const std::vector<std::size_t>& y, std::size_t numClasses) {
    if (X.rows == 0 || X.cols == 0) throw std::invalid_argument("no usable training rows");
    if (y.size() != X.rows) throw std::invalid_argument("features and labels differ in length");
    if (numClasses < 2) throw std::invalid_argument("need at least 2 distinct labels");
}

// Column means and sample standard deviations. Constant columns get sd = 1.
struct Scaler {
    arma::vec mean, sd;
    explicit Scaler(const arma::mat& X) : mean(arma::mean(X, 1)), sd(X.n_rows, arma::fill::ones) {
        if (X.n_cols > 1) sd = arma::stddev(X, 0, 1);
        for (arma::uword i = 0; i < sd.n_elem; ++i)
            if (!(sd[i] > 1e-12 * (std::max)(1.0, std::abs(mean[i])))) sd[i] = 1.0;
    }
    arma::mat apply(const arma::mat& X) const {
        arma::mat Z = X.each_col() - mean;
        Z.each_col() /= sd;
        return Z;
    }
};

// ---- Decision tree -----------------------------------------------------------

class TreeModel : public Classifier {
public:
    TreeModel(const Matrix& Xin, const std::vector<std::size_t>& y, std::size_t K,
              std::size_t maxDepth, std::size_t minLeaf, double minGain)
        : maxDepth_(maxDepth), minLeaf_(minLeaf), minGain_(minGain) {
        const arma::mat X = view(Xin);
        // mlpack counts the root as level 1, so its depth 1 is a single leaf. Here max_depth is
        // the number of splits from root to leaf (1 = a stump), as in scikit-learn; 0 = no limit.
        tree_.Train(X, toLabels(y), K, minLeaf, minGain, maxDepth == 0 ? 0 : maxDepth + 1);

        // Route the training rows through the tree to count rows and classes per node.
        std::vector<std::size_t> idx(Xin.rows);
        for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
        RuleLine root;
        describe(tree_, X, y, K, idx, root);
    }
    std::wstring algorithm() const override { return L"Decision tree"; }
    std::vector<std::pair<std::wstring, double>> settings() const override {
        double leaves = 0;
        for (const RuleLine& r : rules_) leaves += r.leaf ? 1 : 0;
        return {{L"max_depth", static_cast<double>(maxDepth_)},
                {L"min_leaf", static_cast<double>(minLeaf_)},
                {L"min_gain", minGain_},
                {L"leaves", leaves}};
    }
    std::vector<double> proba(const Matrix& X) const override {
        Labels pred;
        arma::mat p;
        tree_.Classify(view(X), pred, p);            // classes x rows
        return std::vector<double>(p.begin(), p.end());
    }
    std::vector<RuleLine> rules() const override { return rules_; }

private:
    using Tree = mlpack::DecisionTree<>;             // Gini gain, binary numeric splits

    void describe(const Tree& node, const arma::mat& X, const std::vector<std::size_t>& y,
                  std::size_t K, const std::vector<std::size_t>& idx, RuleLine line) {
        std::vector<std::size_t> count(K, 0);
        for (std::size_t i : idx) ++count[y[i]];
        const auto top = std::max_element(count.begin(), count.end());
        line.rows = idx.size();
        line.majority = static_cast<std::size_t>(top - count.begin());
        line.share = idx.empty() ? 0.0 : static_cast<double>(*top) / static_cast<double>(idx.size());
        line.leaf = node.NumChildren() == 0;
        rules_.push_back(line);
        if (line.leaf) return;

        const std::size_t dim = node.SplitDimension();
        const double cut = node.ClassProbabilities()[0];   // internal nodes store the threshold
        std::vector<std::size_t> part[2];
        for (std::size_t i : idx) part[X(dim, i) <= cut ? 0 : 1].push_back(i);
        for (int side = 0; side < 2; ++side) {
            RuleLine child;
            child.depth = line.depth + 1;
            child.feature = static_cast<int>(dim);
            child.lessEqual = side == 0;
            child.threshold = cut;
            describe(node.Child(static_cast<std::size_t>(side)), X, y, K, part[side], child);
        }
    }

    Tree tree_;
    std::size_t maxDepth_, minLeaf_;
    double minGain_;
    std::vector<RuleLine> rules_;
};

// ---- AdaBoost ----------------------------------------------------------------
// Boosted decision stumps. mlpack's multi-class voting misbehaves with stumps: once a
// weak learner is right less than half the time its vote turns negative. So with more
// than two classes, one two-class booster is trained per class (one-vs-rest).

class BoostModel : public Classifier {
public:
    BoostModel(const Matrix& Xin, const std::vector<std::size_t>& y, std::size_t K,
               std::size_t rounds, std::size_t minLeaf)
        : K_(K), rounds_(rounds), minLeaf_(minLeaf) {
        const arma::mat X = view(Xin);
        const std::size_t boosters = K == 2 ? 1 : K;
        for (std::size_t b = 0; b < boosters; ++b) {
            const std::size_t positive = K == 2 ? 1 : b;
            Labels l(y.size());
            for (std::size_t i = 0; i < y.size(); ++i) l[i] = y[i] == positive ? 1 : 0;
            Booster m;
            m.Train(X, l, 2, rounds, 1e-6, minLeaf);
            boosters_.push_back(std::move(m));
        }
    }
    std::wstring algorithm() const override { return L"AdaBoost (decision stumps)"; }
    std::vector<std::pair<std::wstring, double>> settings() const override {
        double used = 0;
        for (const Booster& b : boosters_) used += static_cast<double>(b.WeakLearners());
        return {{L"rounds", static_cast<double>(rounds_)},
                {L"min_leaf", static_cast<double>(minLeaf_)},
                {L"stumps used", used}};
    }
    std::vector<double> proba(const Matrix& Xin) const override {
        const arma::mat X = view(Xin);
        std::vector<double> out(Xin.rows * K_);
        for (std::size_t b = 0; b < boosters_.size(); ++b) {
            Labels pred;
            arma::mat p;
            boosters_[b].Classify(X, pred, p);       // 2 x rows: share of the weighted vote
            for (std::size_t i = 0; i < Xin.rows; ++i) {
                double pos = p(1, i);
                if (!std::isfinite(pos)) pos = 0.5;  // no stump beat a coin toss
                if (K_ == 2) {
                    out[i * 2] = 1.0 - pos;
                    out[i * 2 + 1] = pos;
                } else {
                    out[i * K_ + b] = pos;
                }
            }
        }
        if (K_ > 2) {
            for (std::size_t i = 0; i < Xin.rows; ++i) {
                double s = 0.0;
                for (std::size_t k = 0; k < K_; ++k) s += out[i * K_ + k];
                for (std::size_t k = 0; k < K_; ++k)
                    out[i * K_ + k] = s > 0 ? out[i * K_ + k] / s : 1.0 / static_cast<double>(K_);
            }
        }
        return out;
    }

private:
    using Booster = mlpack::AdaBoost<mlpack::ID3DecisionStump>;
    std::size_t K_, rounds_, minLeaf_;
    std::vector<Booster> boosters_;
};

// ---- Logistic regression -----------------------------------------------------
// Fitted on standardised features, which L-BFGS needs when columns have very different
// scales (e.g. a leverage ratio next to total assets). Coefficients are converted back
// to the original units. The penalty applies to the standardised coefficients.

class LogitModel : public Classifier {
public:
    LogitModel(const Matrix& Xin, const std::vector<std::size_t>& y, double lambda)
        : lambda_(lambda) {
        const arma::mat X = view(Xin);
        const Scaler s(X);
        mlpack::LogisticRegression<> lr;
        ens::L_BFGS opt;
        opt.MaxIterations() = 1000;
        opt.MinGradientNorm() = 1e-8;
        lr.Train(s.apply(X), toLabels(y), opt, lambda);

        const arma::rowvec w = lr.Parameters();
        beta_.assign(X.n_rows + 1, 0.0);
        beta_[0] = w[0];
        for (arma::uword j = 0; j < X.n_rows; ++j) {
            beta_[j + 1] = w[j + 1] / s.sd[j];
            beta_[0] -= beta_[j + 1] * s.mean[j];
        }
        for (double b : beta_)
            if (!std::isfinite(b)) throw std::runtime_error("logistic regression did not converge");
    }
    std::wstring algorithm() const override { return L"Logistic regression"; }
    std::vector<std::pair<std::wstring, double>> settings() const override {
        return {{L"lambda", lambda_}};
    }
    std::vector<double> proba(const Matrix& X) const override {
        std::vector<double> out(X.rows * 2);
        for (std::size_t i = 0; i < X.rows; ++i) {
            double z = beta_[0];
            for (std::size_t j = 0; j < X.cols; ++j) z += beta_[j + 1] * X.row(i)[j];
            const double p = 1.0 / (1.0 + std::exp(-z));
            out[i * 2] = 1.0 - p;
            out[i * 2 + 1] = p;
        }
        return out;
    }
    std::vector<double> coefficients() const override { return beta_; }

private:
    double lambda_;
    std::vector<double> beta_;
};

template <class M>
std::shared_ptr<Classifier> finish(std::shared_ptr<M> m, const Matrix& X, std::size_t K) {
    m->numClasses = K;
    m->numFeatures = X.cols;
    return m;
}

}  // namespace

std::vector<std::size_t> Classifier::predict(const Matrix& X) const {
    const std::vector<double> p = proba(X);
    std::vector<std::size_t> out(X.rows);
    for (std::size_t i = 0; i < X.rows; ++i) {
        const auto b = p.begin() + static_cast<std::ptrdiff_t>(i * numClasses);
        out[i] = static_cast<std::size_t>(
            std::max_element(b, b + static_cast<std::ptrdiff_t>(numClasses)) - b);
    }
    return out;
}

std::shared_ptr<Classifier> trainAdaBoost(const Matrix& X, const std::vector<std::size_t>& y,
                                          std::size_t K, std::size_t rounds, std::size_t minLeaf) {
    checkTraining(X, y, K);
    return finish(std::make_shared<BoostModel>(X, y, K, rounds, minLeaf), X, K);
}

std::shared_ptr<Classifier> trainDecisionTree(const Matrix& X, const std::vector<std::size_t>& y,
                                              std::size_t K, std::size_t maxDepth,
                                              std::size_t minLeaf, double minGain) {
    checkTraining(X, y, K);
    return finish(std::make_shared<TreeModel>(X, y, K, maxDepth, minLeaf, minGain), X, K);
}

std::shared_ptr<Classifier> trainLogistic(const Matrix& X, const std::vector<std::size_t>& y,
                                          std::size_t K, double lambda) {
    checkTraining(X, y, K);
    if (K != 2) throw std::invalid_argument("logistic regression needs exactly 2 distinct labels");
    return finish(std::make_shared<LogitModel>(X, y, lambda), X, K);
}

// ---- k-means -----------------------------------------------------------------

namespace {
// k-means++ starting centres: each new centre is a data point drawn with probability
// proportional to its squared distance from the nearest centre chosen so far.
// Replaces mlpack::KMeansPlusPlusInitialization, which in mlpack 4.8.0 divides a pointer
// difference by sizeof(double) and so only ever draws from the first eighth of the data.
struct PlusPlusInit {
    template <class MatType>
    static void Cluster(const MatType& X, const size_t k, arma::mat& centers) {
        centers.set_size(X.n_rows, k);
        centers.col(0) = X.col(static_cast<arma::uword>(
            mlpack::RandInt(0, static_cast<int>(X.n_cols))));
        arma::vec d2(X.n_cols);
        d2.fill(std::numeric_limits<double>::infinity());
        for (size_t c = 1; c < k; ++c) {
            double total = 0.0;
            for (arma::uword i = 0; i < X.n_cols; ++i) {
                d2[i] = (std::min)(d2[i], mlpack::SquaredEuclideanDistance::Evaluate(
                                              X.col(i), centers.col(c - 1)));
                total += d2[i];
            }
            if (!(total > 0.0))
                throw std::invalid_argument("fewer distinct rows than clusters; use a smaller k");
            double u = mlpack::Random() * total;
            arma::uword pick = d2.index_max();       // fallback if rounding exhausts the loop
            for (arma::uword i = 0; i < X.n_cols; ++i) {
                u -= d2[i];
                if (u < 0.0) {
                    pick = i;
                    break;
                }
            }
            centers.col(c) = X.col(pick);
        }
    }
};
}  // namespace

KMeansResult kmeans(const Matrix& Xin, std::size_t k, std::size_t starts, unsigned seed,
                    bool standardize) {
    if (Xin.rows == 0) throw std::invalid_argument("no usable rows");
    if (k < 1 || k > Xin.rows) throw std::invalid_argument("k must be between 1 and the row count");
    const arma::mat raw = view(Xin);
    const arma::mat X = standardize ? Scaler(raw).apply(raw) : raw;

    // mlpack::RandomSeed() adds a per-thread offset, which would make the answer depend on
    // the Excel calculation thread. Seeding this thread's generator directly does not.
    mlpack::RandGen().seed(seed);

    mlpack::KMeans<mlpack::EuclideanDistance, PlusPlusInit> km(1000);
    Labels best;
    double bestSse = std::numeric_limits<double>::infinity();
    for (std::size_t s = 0; s < starts; ++s) {
        Labels a;
        arma::mat c;
        km.Cluster(X, k, a, c);
        double sse = 0.0;
        for (arma::uword i = 0; i < X.n_cols; ++i)
            sse += arma::accu(arma::square(X.col(i) - c.col(a[i])));
        if (sse < bestSse) {
            bestSse = sse;
            best = a;
        }
    }
    if (best.n_elem == 0) throw std::runtime_error("k-means failed");

    // Renumber clusters by first appearance; recompute centres from the original data.
    KMeansResult r;
    std::vector<std::size_t> id(k, 0);
    std::size_t next = 0;
    r.labels.resize(Xin.rows);
    for (std::size_t i = 0; i < Xin.rows; ++i) {
        if (id[best[i]] == 0) id[best[i]] = ++next;
        r.labels[i] = id[best[i]];
    }
    if (next < k) throw std::invalid_argument("fewer distinct rows than clusters; use a smaller k");
    r.sizes.assign(k, 0);
    r.centers.rows = k;
    r.centers.cols = Xin.cols;
    r.centers.v.assign(k * Xin.cols, 0.0);
    for (std::size_t i = 0; i < Xin.rows; ++i) {
        const std::size_t c = r.labels[i] - 1;
        ++r.sizes[c];
        for (std::size_t j = 0; j < Xin.cols; ++j) r.centers.v[c * Xin.cols + j] += Xin.row(i)[j];
    }
    for (std::size_t c = 0; c < k; ++c)
        for (std::size_t j = 0; j < Xin.cols; ++j)
            r.centers.v[c * Xin.cols + j] /= static_cast<double>(r.sizes[c]);
    return r;
}

// ---- DBSCAN ------------------------------------------------------------------
// Textbook DBSCAN on mlpack's tree-based range search. mlpack::DBSCAN is not used because it
// turns a whole cluster into noise when neighbouring clusters claim enough of its border
// points to leave fewer than minPoints behind.

std::vector<std::size_t> dbscan(const Matrix& Xin, double eps, std::size_t minPoints,
                                bool standardize) {
    if (Xin.rows == 0) throw std::invalid_argument("no usable rows");
    const arma::mat raw = view(Xin);
    const arma::mat X = standardize ? Scaler(raw).apply(raw) : raw;

    mlpack::RangeSearch<> search(X);
    std::vector<std::vector<size_t>> found;
    std::vector<std::vector<double>> dist;
    // Neighbours of one point, itself included. One query at a time, so a large eps
    // cannot exhaust memory.
    auto neighbours = [&](std::size_t i) -> const std::vector<size_t>& {
        search.Search(arma::mat(X.col(i)), mlpack::Range(0.0, eps), found, dist);
        return found[0];
    };

    std::vector<std::size_t> out(Xin.rows, 0);       // 0 = noise or not reached yet
    std::vector<char> queried(Xin.rows, 0);
    std::vector<std::size_t> queue;
    std::size_t cluster = 0;
    for (std::size_t s = 0; s < Xin.rows; ++s) {
        if (queried[s] || out[s] != 0) continue;
        queried[s] = 1;
        const std::vector<size_t>& first = neighbours(s);
        if (first.size() < minPoints) continue;      // not a core point
        out[s] = ++cluster;
        queue.assign(first.begin(), first.end());
        while (!queue.empty()) {
            const std::size_t p = queue.back();
            queue.pop_back();
            if (out[p] == 0) out[p] = cluster;
            if (queried[p]) continue;
            queried[p] = 1;
            const std::vector<size_t>& nb = neighbours(p);
            if (nb.size() < minPoints) continue;     // border point: joins but does not extend
            for (size_t q : nb)
                if (out[q] == 0) {
                    out[q] = cluster;
                    queue.push_back(q);
                }
        }
    }
    // Renumber by first appearance: a border row can precede the row that founded its cluster.
    std::vector<std::size_t> id(cluster + 1, 0);
    std::size_t next = 0;
    for (std::size_t& c : out) {
        if (c == 0) continue;
        if (id[c] == 0) id[c] = ++next;
        c = id[c];
    }
    return out;
}

// ---- Registry ----------------------------------------------------------------

namespace {
std::wstring keyOf(std::wstring s) {
    const std::size_t p = s.rfind(L"::");
    if (p != std::wstring::npos) s.resize(p);
    for (wchar_t& c : s) c = static_cast<wchar_t>(std::towlower(static_cast<std::wint_t>(c)));
    return s;
}
}  // namespace

ModelRegistry& ModelRegistry::instance() {
    static ModelRegistry r;
    return r;
}

std::wstring ModelRegistry::put(const std::wstring& name, ModelEntry e) {
    std::lock_guard<std::mutex> lock(mu_);
    ModelEntry& slot = models_[keyOf(name + L"::")];
    e.name = name;
    e.version = slot.version + 1;
    slot = std::move(e);
    return name + L"::" + std::to_wstring(slot.version);
}

bool ModelRegistry::get(const std::wstring& handle, ModelEntry& out) const {
    std::lock_guard<std::mutex> lock(mu_);
    const auto it = models_.find(keyOf(handle));
    if (it == models_.end()) return false;
    out = it->second;
    return true;
}

void ModelRegistry::clear() {
    std::lock_guard<std::mutex> lock(mu_);
    models_.clear();
}

}  // namespace ml
}  // namespace ntu
