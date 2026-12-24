// ml_core.hpp
// -----------------------------------------------------------------------------
// Machine learning for NTUFinLab: AdaBoost, decision tree, logistic regression,
// k-means and DBSCAN, using mlpack. No Excel or Windows code.
//
// This header does NOT include mlpack. Only ml_core.cpp does, so the slow mlpack
// compile and its special compiler flags stay confined to that one file.
// -----------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace ntu {
namespace ml {

// One observation per row, stored row by row. mlpack wants one observation per
// COLUMN stored column by column, which is the same memory layout, so ml_core.cpp
// hands this buffer to mlpack without copying or transposing it.
struct Matrix {
    std::size_t rows = 0, cols = 0;
    std::vector<double> v;
    const double* row(std::size_t r) const { return v.data() + r * cols; }
};

// ---- Classifiers -------------------------------------------------------------

struct RuleLine {
    int depth = 0;
    int feature = -1;           // -1 for the root line
    bool lessEqual = false;     // feature <= threshold, otherwise feature > threshold
    double threshold = 0.0;
    std::size_t rows = 0;       // training rows that reach this node
    std::size_t majority = 0;   // most common class there
    double share = 0.0;         // its share of those rows
    bool leaf = false;
};

class Classifier {
public:
    virtual ~Classifier() {}
    virtual std::wstring algorithm() const = 0;
    virtual std::vector<std::pair<std::wstring, double>> settings() const = 0;
    // rows x numClasses, row by row; each row sums to 1.
    virtual std::vector<double> proba(const Matrix& X) const = 0;
    // Empty unless the model is a logistic regression (intercept first) / a decision tree.
    virtual std::vector<double> coefficients() const { return {}; }
    virtual std::vector<RuleLine> rules() const { return {}; }

    std::vector<std::size_t> predict(const Matrix& X) const;

    std::size_t numClasses = 0, numFeatures = 0;
};

// y holds class indices 0..numClasses-1. All throw std::invalid_argument on bad input.
std::shared_ptr<Classifier> trainAdaBoost(const Matrix& X, const std::vector<std::size_t>& y,
                                          std::size_t numClasses, std::size_t rounds,
                                          std::size_t minLeaf);
std::shared_ptr<Classifier> trainDecisionTree(const Matrix& X, const std::vector<std::size_t>& y,
                                              std::size_t numClasses, std::size_t maxDepth,
                                              std::size_t minLeaf, double minGain);
std::shared_ptr<Classifier> trainLogistic(const Matrix& X, const std::vector<std::size_t>& y,
                                          std::size_t numClasses, double lambda);

// ---- Clustering --------------------------------------------------------------

struct KMeansResult {
    std::vector<std::size_t> labels;   // 1..k, numbered by first appearance in the data
    std::vector<std::size_t> sizes;
    Matrix centers;                    // k x features, in the units of the input
};

KMeansResult kmeans(const Matrix& X, std::size_t k, std::size_t starts, unsigned seed,
                    bool standardize);

// 1..number of clusters, numbered by first appearance; 0 = noise.
std::vector<std::size_t> dbscan(const Matrix& X, double eps, std::size_t minPoints,
                                bool standardize);

// ---- Model registry (same "name::version" handles as NTU_NB_TRAIN) -----------

enum class LabelKind { Text, Number, Boolean };

struct ModelEntry {
    std::shared_ptr<const Classifier> model;
    std::vector<std::wstring> classes;     // text form of each class, in class order
    LabelKind kind = LabelKind::Text;
    std::size_t rowsUsed = 0, rowsSkipped = 0;
    double trainAccuracy = 0.0;
    unsigned version = 0;
    std::wstring name;
};

class ModelRegistry {
public:
    static ModelRegistry& instance();
    std::wstring put(const std::wstring& name, ModelEntry e);          // returns the handle
    bool get(const std::wstring& handleOrName, ModelEntry& out) const;
    void clear();

private:
    mutable std::mutex mu_;
    std::map<std::wstring, ModelEntry> models_;   // key = lower-cased name
};

}  // namespace ml
}  // namespace ntu
