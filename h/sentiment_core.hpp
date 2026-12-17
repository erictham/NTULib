// sentiment_core.hpp
// -----------------------------------------------------------------------------
// Text sentiment classification for the NTUFinLab XLL.
// Pure C++17, no Excel or Windows dependency, so it can be unit-tested on its own.
//
// Two models:
//   1. Lexicon  - rule-based scorer in the spirit of VADER (Hutto & Gilbert 2014):
//                 word valences, negation, intensifiers/dampeners, "but" shifts,
//                 exclamation emphasis, normalised to a compound score in [-1, 1].
//                 Ships with a small hand-written finance/general word list that
//                 users can extend or override from an Excel range.
//   2. NaiveBayes - multinomial Naive Bayes trained on labelled text in Excel,
//                 with Laplace smoothing, optional bigrams and negation marking
//                 (Das & Chen 2007 style "NOT_" prefixes).
// -----------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ntu {
namespace sentiment {

// ---- Tokenisation -----------------------------------------------------------

struct Token {
    std::wstring text;   // lower-cased word, or a single punctuation mark
    bool boundary;       // true for . , ; : ! ?  (ends negation / modifier scope)
};

std::wstring toLower(const std::wstring& s);         // also maps curly quotes to '
std::string toUtf8(const std::wstring& w);           // UTF-16 (Windows) or UTF-32 -> UTF-8
std::wstring fromUtf8(const std::string& s);         // invalid bytes -> U+FFFD
std::vector<Token> tokenize(const std::wstring& text);
bool isNegator(const std::wstring& word);            // not, never, no, *n't, ...

// ---- Lexicon model ----------------------------------------------------------

struct LexiconScore {
    double compound = 0.0;   // normalised score in [-1, 1]
    double positive = 0.0;   // share of sentiment mass that is positive  [0, 1]
    double negative = 0.0;   // share of sentiment mass that is negative  [0, 1]
    int hits = 0;            // number of lexicon terms matched
};

class Lexicon {
public:
    Lexicon() = default;

    // Built-in word list (valences roughly on a -4..+4 scale).
    static const Lexicon& builtIn();

    // Add or replace a term. Multi-word phrases are allowed ("beat estimates").
    // A valence of 0 neutralises a built-in word (e.g. "liability" in accounting text).
    void set(const std::wstring& term, double valence);
    bool find(const std::wstring& normalisedTerm, double& valence) const;

    std::size_t size() const { return terms_.size(); }
    std::size_t maxPhraseWords() const { return maxWords_; }

    // Score a text. Terms in 'overrides' (if given) take precedence.
    LexiconScore score(const std::wstring& text, const Lexicon* overrides = nullptr) const;

private:
    std::unordered_map<std::wstring, double> terms_;
    std::size_t maxWords_ = 1;
};

// "Positive" / "Negative" / "Neutral" using |compound| >= threshold.
std::wstring labelFromScore(double compound, double threshold = 0.05);

// ---- Multinomial Naive Bayes ------------------------------------------------

class NaiveBayes {
public:
    struct Options {
        double alpha = 1.0;        // Laplace / Lidstone smoothing
        bool bigrams = true;       // add word-pair features
        bool markNegation = true;  // prefix NOT_ to words after a negator
    };

    // Throws std::invalid_argument on bad input (size mismatch, < 2 classes, ...).
    void train(const std::vector<std::wstring>& texts,
               const std::vector<std::wstring>& labels,
               const Options& opt);
    void train(const std::vector<std::wstring>& texts,
               const std::vector<std::wstring>& labels) { train(texts, labels, Options{}); }

    std::vector<double> predictProba(const std::wstring& text) const;  // order = classes()
    std::wstring predict(const std::wstring& text) const;

    const std::vector<std::wstring>& classes() const { return classes_; }
    int classIndex(const std::wstring& label) const;                  // -1 if unknown

    // Most indicative features of a class: log P(f|class) - log P(f|other classes).
    std::vector<std::pair<std::wstring, double>> topFeatures(const std::wstring& label,
                                                             std::size_t n) const;

    std::vector<std::wstring> features(const std::wstring& text) const;

    std::size_t vocabularySize() const { return vocab_.size(); }
    std::size_t documents() const { return nDocs_; }
    std::size_t documents(std::size_t classIdx) const { return docCount_.at(classIdx); }
    const Options& options() const { return opt_; }

    // ---- Persistence: UTF-8, tab-separated, human-readable (see .cpp for layout).
    void save(std::ostream& os, const std::wstring& name, bool numericLabels) const;
    // Throws std::runtime_error with the offending line number on a malformed file.
    static std::shared_ptr<NaiveBayes> load(std::istream& is, std::wstring& name,
                                            bool& numericLabels);

private:
    double logLikelihood(std::size_t c, double count) const;

    Options opt_;
    std::vector<std::wstring> classes_;
    std::vector<std::size_t> docCount_;
    std::vector<std::unordered_map<std::wstring, double>> counts_;
    std::vector<double> total_;
    std::unordered_set<std::wstring> vocab_;
    std::size_t nDocs_ = 0;
};

// ---- Model registry (handle pattern for Excel) -------------------------------
// NTU_NB_TRAIN stores a model under a name and returns "name::version". Cells that
// call NTU_NB_PREDICT reference that handle, so retraining bumps the version and
// Excel recalculates every dependent cell automatically.

struct ModelEntry {
    std::shared_ptr<const NaiveBayes> model;
    bool numericLabels = false;   // labels were numbers in Excel -> return numbers
    unsigned version = 0;
    std::wstring name;
    // Set when the model came from a file (lets NTU_NB_LOAD skip unchanged files).
    std::wstring sourcePath;
    std::uintmax_t sourceSize = 0;
    long long sourceTime = 0;
};

class ModelRegistry {
public:
    static ModelRegistry& instance();
    std::wstring put(const std::wstring& name, std::shared_ptr<const NaiveBayes> model,
                     bool numericLabels);
    bool get(const std::wstring& handleOrName, ModelEntry& out) const;
    void clear();

    // Save the model behind 'handle' to 'path' (written via a temp file, then renamed).
    // Returns the absolute path written. Throws on failure.
    std::wstring saveToFile(const std::wstring& handle, const std::wstring& path) const;

    // Load 'path' into the registry under 'name' (file stem if empty) and return its
    // handle. If that name already holds this file and the file is unchanged on disk,
    // the existing handle is returned, so dependent cells don't need recomputing.
    std::wstring loadFromFile(const std::wstring& path, const std::wstring& name);

private:
    mutable std::mutex mu_;
    std::map<std::wstring, ModelEntry> models_;   // key = lower-cased name
};

}  // namespace sentiment
}  // namespace ntu
