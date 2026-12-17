// sentiment_core.cpp  -  see sentiment_core.hpp
#include "sentiment_core.hpp"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <istream>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace ntu {
namespace sentiment {

// =============================================================================
// Tokenisation
// =============================================================================

std::wstring toLower(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) {
        if (c == 0x2019 || c == 0x2018) c = L'\'';   // curly apostrophes
        out.push_back(static_cast<wchar_t>(std::towlower(static_cast<std::wint_t>(c))));
    }
    return out;
}

static bool isAlnum(wchar_t c) { return std::iswalnum(static_cast<std::wint_t>(c)) != 0; }
static bool isDigit(wchar_t c) { return std::iswdigit(static_cast<std::wint_t>(c)) != 0; }

std::vector<Token> tokenize(const std::wstring& raw) {
    const std::wstring s = toLower(raw);
    std::vector<Token> out;
    std::wstring cur;

    auto flush = [&]() {
        std::size_t b = 0, e = cur.size();
        while (b < e && (cur[b] == L'\'' || cur[b] == L'-')) ++b;
        while (e > b && (cur[e - 1] == L'\'' || cur[e - 1] == L'-')) --e;
        if (e > b) out.push_back({cur.substr(b, e - b), false});
        cur.clear();
    };

    for (std::size_t i = 0; i < s.size(); ++i) {
        const wchar_t c = s[i];
        const bool nextAlnum = (i + 1 < s.size()) && isAlnum(s[i + 1]);

        if (isAlnum(c) || c == L'\'') {
            cur.push_back(c);
        } else if (!cur.empty() && nextAlnum &&
                   (c == L'-' ||                                            // write-down
                    ((c == L'.' || c == L',') && isDigit(cur.back()) && isDigit(s[i + 1])))) {  // 3.5, 1,000
            cur.push_back(c);
        } else {
            flush();
            if (c == L'.' || c == L',' || c == L';' || c == L':' || c == L'!' || c == L'?')
                out.push_back({std::wstring(1, c), true});
        }
    }
    flush();
    return out;
}

bool isNegator(const std::wstring& w) {
    static const std::unordered_set<std::wstring> kNeg = {
        L"not", L"no", L"never", L"none", L"nobody", L"nothing", L"neither", L"nor",
        L"nowhere", L"cannot", L"without", L"lack", L"lacks", L"lacked", L"lacking",
        L"dont", L"doesnt", L"didnt", L"isnt", L"wasnt", L"arent", L"werent", L"wont",
        L"wouldnt", L"couldnt", L"shouldnt", L"cant", L"hasnt", L"havent", L"hadnt"};
    if (kNeg.count(w)) return true;
    return w.size() > 3 && w.compare(w.size() - 3, 3, L"n't") == 0;
}

static bool isBooster(const std::wstring& w) {
    static const std::unordered_set<std::wstring> k = {
        L"very", L"extremely", L"highly", L"strongly", L"sharply", L"significantly",
        L"substantially", L"massively", L"hugely", L"remarkably", L"exceptionally",
        L"incredibly", L"really", L"deeply", L"particularly", L"considerably",
        L"dramatically", L"most", L"so", L"too", L"much"};
    return k.count(w) > 0;
}

static bool isDampener(const std::wstring& w) {
    static const std::unordered_set<std::wstring> k = {
        L"slightly", L"somewhat", L"marginally", L"modestly", L"mildly", L"partially",
        L"barely", L"hardly", L"fairly", L"relatively", L"little", L"less"};
    return k.count(w) > 0;
}

static bool isContrast(const std::wstring& w) {
    return w == L"but" || w == L"however" || w == L"although" || w == L"though" ||
           w == L"yet";
}

// =============================================================================
// Lexicon
// =============================================================================

namespace {
const double kBoost = 0.293;       // VADER's booster increment
const double kNegate = -0.74;      // VADER's negation scalar
const double kExclaim = 0.292;     // per '!' (max 4)
const double kNormAlpha = 15.0;    // compound = x / sqrt(x^2 + alpha)

std::wstring normaliseTerm(const std::wstring& term, std::size_t& words) {
    std::wstring out;
    words = 0;
    for (const Token& t : tokenize(term)) {
        if (t.boundary) continue;
        if (words++) out.push_back(L' ');
        out += t.text;
    }
    return out;
}
}  // namespace

void Lexicon::set(const std::wstring& term, double valence) {
    std::size_t words = 0;
    std::wstring key = normaliseTerm(term, words);
    if (key.empty()) return;
    terms_[key] = valence;
    maxWords_ = std::max(maxWords_, words);
}

bool Lexicon::find(const std::wstring& key, double& valence) const {
    auto it = terms_.find(key);
    if (it == terms_.end()) return false;
    valence = it->second;
    return true;
}

LexiconScore Lexicon::score(const std::wstring& text, const Lexicon* ov) const {
    const std::vector<Token> toks = tokenize(text);
    const std::size_t maxW = std::max(maxWords_, ov ? ov->maxWords_ : std::size_t(1));

    struct Hit { std::size_t pos; double v; };
    std::vector<Hit> hits;
    std::size_t contrastPos = toks.size();   // position of last "but"/"however"
    int exclaims = 0;

    for (std::size_t i = 0; i < toks.size();) {
        if (toks[i].boundary) {
            if (toks[i].text == L"!") ++exclaims;
            ++i;
            continue;
        }
        if (isContrast(toks[i].text)) contrastPos = i;

        // Longest phrase match starting at i (overrides first).
        double v = 0.0;
        std::size_t matched = 0;
        for (std::size_t n = maxW; n >= 1 && !matched; --n) {
            if (i + n > toks.size()) continue;
            std::wstring phrase;
            bool ok = true;
            for (std::size_t k = 0; k < n; ++k) {
                if (toks[i + k].boundary) { ok = false; break; }
                if (k) phrase.push_back(L' ');
                phrase += toks[i + k].text;
            }
            if (!ok) continue;
            if ((ov && ov->find(phrase, v)) || find(phrase, v)) matched = n;
        }
        if (!matched) { ++i; continue; }
        if (v == 0.0) { i += matched; continue; }   // explicitly neutralised

        // Modifiers in up to 3 preceding words of the same clause.
        double adj = v;
        bool negated = false;
        const double sign = v > 0 ? 1.0 : -1.0;
        std::size_t j = i;
        for (int dist = 1; dist <= 3 && j > 0; ++dist) {
            --j;
            if (toks[j].boundary) break;
            const std::wstring& w = toks[j].text;
            const double decay = 1.0 - 0.05 * (dist - 1);
            if (isBooster(w))       adj += sign * kBoost * decay;
            else if (isDampener(w)) adj -= sign * kBoost * decay;
            else if (isNegator(w))  negated = true;
        }
        if (adj * v < 0) adj = 0.0;        // dampener must not flip the sign
        if (negated) adj *= kNegate;

        hits.push_back({i, adj});
        i += matched;
    }

    LexiconScore r;
    r.hits = static_cast<int>(hits.size());
    if (hits.empty()) return r;

    // Contrast shift: clause after "but" dominates.
    double sum = 0.0, pos = 0.0, neg = 0.0;
    for (Hit& h : hits) {
        if (contrastPos < toks.size())
            h.v *= (h.pos < contrastPos) ? 0.5 : 1.5;
        sum += h.v;
        if (h.v > 0) pos += h.v; else neg -= h.v;
    }
    if (sum != 0.0 && exclaims > 0)
        sum += (sum > 0 ? 1.0 : -1.0) * kExclaim * std::min(exclaims, 4);

    r.compound = sum / std::sqrt(sum * sum + kNormAlpha);
    const double mass = pos + neg;
    if (mass > 0) { r.positive = pos / mass; r.negative = neg / mass; }
    return r;
}

std::wstring labelFromScore(double c, double threshold) {
    if (c >= threshold) return L"Positive";
    if (c <= -threshold) return L"Negative";
    return L"Neutral";
}

// Built-in list. Valences are my own rough judgements on a -4..+4 scale, aimed at
// financial news and filings; extend or override it from Excel as needed.
const Lexicon& Lexicon::builtIn() {
    static const Lexicon lex = [] {
        struct E { const wchar_t* t; double v; };
        static const E entries[] = {
            // ---- positive: finance ----
            {L"gain", 2.0}, {L"gains", 2.0}, {L"gained", 2.0}, {L"growth", 1.8},
            {L"grow", 1.6}, {L"grew", 1.6}, {L"growing", 1.6}, {L"profit", 0.9},
            {L"profits", 0.9}, {L"profitable", 2.1}, {L"profitability", 1.6},
            {L"surge", 2.0}, {L"surged", 2.0}, {L"surges", 2.0}, {L"soar", 2.4},
            {L"soared", 2.4}, {L"soars", 2.4}, {L"rally", 1.9}, {L"rallied", 1.9},
            {L"rebound", 1.6}, {L"rebounded", 1.6}, {L"recovery", 1.5}, {L"recover", 1.4},
            {L"recovered", 1.4}, {L"upgrade", 2.0}, {L"upgraded", 2.0}, {L"upgrades", 2.0},
            {L"outperform", 2.2}, {L"outperformed", 2.2}, {L"outperformance", 2.0},
            {L"exceed", 1.8}, {L"exceeded", 2.0}, {L"exceeds", 1.8}, {L"robust", 2.0},
            {L"resilient", 1.8}, {L"resilience", 1.7}, {L"improve", 1.9}, {L"improved", 1.9},
            {L"improvement", 1.9}, {L"improving", 1.8}, {L"optimistic", 2.3},
            {L"optimism", 2.2}, {L"confident", 2.1}, {L"confidence", 1.8},
            {L"bullish", 2.4}, {L"upbeat", 2.2}, {L"boost", 1.8}, {L"boosted", 1.8},
            {L"boosts", 1.8}, {L"expand", 1.4}, {L"expansion", 1.4}, {L"expanded", 1.4},
            {L"opportunity", 1.6}, {L"opportunities", 1.6}, {L"benefit", 1.8},
            {L"benefits", 1.8}, {L"beneficial", 1.9}, {L"favorable", 2.0},
            {L"favourable", 2.0}, {L"attractive", 1.9}, {L"solid", 1.7}, {L"healthy", 1.8},
            {L"stable", 1.2}, {L"stability", 1.2}, {L"innovative", 1.8}, {L"efficient", 1.6},
            {L"upside", 1.6}, {L"rise", 1.4}, {L"rises", 1.4}, {L"rose", 1.4},
            {L"rising", 1.3}, {L"breakthrough", 2.3}, {L"record-high", 1.8},
            {L"beat expectations", 2.4}, {L"beat estimates", 2.4}, {L"beat forecasts", 2.4},
            {L"beats expectations", 2.4}, {L"beats estimates", 2.4},
            {L"raised guidance", 2.3}, {L"raises guidance", 2.3}, {L"raise guidance", 2.3},
            {L"all-time high", 2.0},
            // ---- positive: general ----
            {L"good", 1.9}, {L"great", 3.1}, {L"excellent", 3.2}, {L"strong", 2.3},
            {L"stronger", 2.3}, {L"strongest", 2.6}, {L"positive", 2.2}, {L"success", 2.6},
            {L"successful", 2.5}, {L"win", 2.4}, {L"won", 2.2}, {L"wins", 2.4},
            {L"impressive", 2.5}, {L"happy", 2.7}, {L"love", 3.2}, {L"wonderful", 2.7},
            {L"amazing", 2.8}, {L"best", 3.2}, {L"better", 1.9}, {L"nice", 1.8},
            {L"fantastic", 2.6}, {L"pleased", 2.2}, {L"encouraging", 2.0},
            // ---- negative: finance ----
            {L"loss", -2.0}, {L"losses", -2.0}, {L"lose", -1.9}, {L"lost", -1.8},
            {L"decline", -1.6}, {L"declined", -1.6}, {L"declines", -1.6},
            {L"declining", -1.6}, {L"drop", -1.5}, {L"dropped", -1.5}, {L"drops", -1.5},
            {L"fall", -1.5}, {L"fell", -1.6}, {L"falls", -1.5}, {L"falling", -1.5},
            {L"plunge", -2.6}, {L"plunged", -2.6}, {L"plunges", -2.6}, {L"plummet", -2.8},
            {L"plummeted", -2.8}, {L"slump", -2.3}, {L"slumped", -2.3}, {L"tumble", -2.2},
            {L"tumbled", -2.2}, {L"crash", -3.0}, {L"crashed", -3.0}, {L"downgrade", -2.0},
            {L"downgraded", -2.0}, {L"downgrades", -2.0}, {L"underperform", -2.0},
            {L"underperformed", -2.0}, {L"missed", -1.6}, {L"missed expectations", -2.4},
            {L"missed estimates", -2.4}, {L"misses estimates", -2.4},
            {L"cut guidance", -2.4}, {L"cuts guidance", -2.4}, {L"lowered guidance", -2.4},
            {L"lowers guidance", -2.4}, {L"risk", -1.1}, {L"risks", -1.1}, {L"risky", -1.6},
            {L"uncertainty", -1.4}, {L"uncertain", -1.3}, {L"volatile", -1.2},
            {L"volatility", -1.0}, {L"concern", -1.4}, {L"concerns", -1.4},
            {L"concerned", -1.4}, {L"worry", -1.7}, {L"worries", -1.7}, {L"worried", -1.8},
            {L"fear", -2.1}, {L"fears", -2.1}, {L"bearish", -2.4}, {L"pessimistic", -2.3},
            {L"default", -2.3}, {L"defaulted", -2.6}, {L"bankruptcy", -3.2},
            {L"bankrupt", -3.2}, {L"insolvency", -3.0}, {L"insolvent", -3.0},
            {L"fraud", -3.3}, {L"scandal", -2.9}, {L"lawsuit", -1.9}, {L"litigation", -1.6},
            {L"penalty", -1.8}, {L"fined", -1.9}, {L"layoffs", -2.2}, {L"layoff", -2.2},
            {L"impairment", -1.9}, {L"writedown", -2.0}, {L"write-down", -2.0},
            {L"recession", -2.6}, {L"slowdown", -1.8}, {L"downturn", -2.1},
            {L"deficit", -1.4}, {L"shortfall", -1.9}, {L"delay", -1.2}, {L"delayed", -1.3},
            {L"headwind", -1.6}, {L"headwinds", -1.6}, {L"downside", -1.5},
            {L"selloff", -2.0}, {L"sell-off", -2.0}, {L"greenwashing", -2.2},
            {L"violation", -2.2}, {L"breach", -2.2}, {L"probe", -1.3},
            {L"investigation", -1.4}, {L"warning", -1.5}, {L"warns", -1.5},
            {L"warned", -1.5}, {L"profit warning", -2.6}, {L"crisis", -2.9},
            {L"threat", -2.0}, {L"struggle", -1.8}, {L"struggling", -1.9},
            // ---- negative: general ----
            {L"bad", -2.5}, {L"poor", -2.1}, {L"weak", -2.0}, {L"weaker", -2.0},
            {L"weakness", -2.0}, {L"negative", -2.2}, {L"disappointing", -2.2},
            {L"disappointed", -2.1}, {L"disappointment", -2.2}, {L"failure", -2.6},
            {L"fail", -2.4}, {L"failed", -2.4}, {L"fails", -2.4}, {L"problem", -1.7},
            {L"problems", -1.7}, {L"terrible", -3.1}, {L"awful", -3.0}, {L"worst", -3.1},
            {L"worse", -2.3}, {L"hate", -2.7}, {L"sad", -2.1}, {L"angry", -2.3},
            {L"horrible", -2.5},
        };
        Lexicon l;
        for (const E& e : entries) l.set(e.t, e.v);
        return l;
    }();
    return lex;
}

// =============================================================================
// Naive Bayes
// =============================================================================

std::vector<std::wstring> NaiveBayes::features(const std::wstring& text) const {
    std::vector<std::wstring> f;
    bool negate = false;
    std::wstring prev;
    for (const Token& t : tokenize(text)) {
        if (t.boundary) { negate = false; prev.clear(); continue; }
        std::wstring w = t.text;
        if (isNegator(w)) {
            negate = opt_.markNegation;
        } else if (negate) {
            w = L"NOT_" + w;
        }
        f.push_back(w);
        if (opt_.bigrams && !prev.empty()) f.push_back(prev + L"__" + t.text);
        prev = t.text;
    }
    return f;
}

void NaiveBayes::train(const std::vector<std::wstring>& texts,
                       const std::vector<std::wstring>& labels, const Options& opt) {
    if (texts.size() != labels.size())
        throw std::invalid_argument("texts and labels must have the same length");
    if (texts.empty()) throw std::invalid_argument("no training data");
    if (!(opt.alpha > 0)) throw std::invalid_argument("alpha must be > 0");

    opt_ = opt;
    std::map<std::wstring, std::size_t> idx;     // sorted -> deterministic class order
    for (const auto& l : labels) idx.emplace(l, 0);
    if (idx.size() < 2) throw std::invalid_argument("need at least 2 distinct labels");

    classes_.clear();
    for (auto& kv : idx) { kv.second = classes_.size(); classes_.push_back(kv.first); }

    const std::size_t K = classes_.size();
    docCount_.assign(K, 0);
    counts_.assign(K, {});
    total_.assign(K, 0.0);
    vocab_.clear();
    nDocs_ = texts.size();

    for (std::size_t d = 0; d < texts.size(); ++d) {
        const std::size_t c = idx[labels[d]];
        ++docCount_[c];
        for (const auto& f : features(texts[d])) {
            counts_[c][f] += 1.0;
            total_[c] += 1.0;
            vocab_.insert(f);
        }
    }
}

double NaiveBayes::logLikelihood(std::size_t c, double count) const {
    const double V = static_cast<double>(vocab_.size());
    return std::log((count + opt_.alpha) / (total_[c] + opt_.alpha * V));
}

std::vector<double> NaiveBayes::predictProba(const std::wstring& text) const {
    const std::size_t K = classes_.size();
    if (K == 0) throw std::logic_error("model not trained");

    std::vector<double> lp(K);
    for (std::size_t c = 0; c < K; ++c)
        lp[c] = std::log(static_cast<double>(docCount_[c]) / static_cast<double>(nDocs_));

    for (const auto& f : features(text)) {
        if (!vocab_.count(f)) continue;            // unseen features carry no evidence
        for (std::size_t c = 0; c < K; ++c) {
            auto it = counts_[c].find(f);
            lp[c] += logLikelihood(c, it == counts_[c].end() ? 0.0 : it->second);
        }
    }
    const double mx = *std::max_element(lp.begin(), lp.end());
    double z = 0.0;
    for (double& v : lp) { v = std::exp(v - mx); z += v; }
    for (double& v : lp) v /= z;
    return lp;
}

std::wstring NaiveBayes::predict(const std::wstring& text) const {
    const auto p = predictProba(text);
    return classes_[static_cast<std::size_t>(std::max_element(p.begin(), p.end()) - p.begin())];
}

int NaiveBayes::classIndex(const std::wstring& label) const {
    for (std::size_t i = 0; i < classes_.size(); ++i)
        if (classes_[i] == label) return static_cast<int>(i);
    return -1;
}

std::vector<std::pair<std::wstring, double>> NaiveBayes::topFeatures(const std::wstring& label,
                                                                     std::size_t n) const {
    const int ci = classIndex(label);
    if (ci < 0) throw std::invalid_argument("unknown class");
    const std::size_t c = static_cast<std::size_t>(ci);
    const double V = static_cast<double>(vocab_.size());

    double restTotal = 0.0;
    for (std::size_t k = 0; k < classes_.size(); ++k) if (k != c) restTotal += total_[k];

    std::vector<std::pair<std::wstring, double>> out;
    out.reserve(vocab_.size());
    for (const auto& f : vocab_) {
        double inC = 0.0, rest = 0.0;
        for (std::size_t k = 0; k < classes_.size(); ++k) {
            auto it = counts_[k].find(f);
            const double cnt = it == counts_[k].end() ? 0.0 : it->second;
            (k == c ? inC : rest) += cnt;
        }
        const double pc = (inC + opt_.alpha) / (total_[c] + opt_.alpha * V);
        const double pr = (rest + opt_.alpha) / (restTotal + opt_.alpha * V);
        out.emplace_back(f, std::log(pc / pr));
    }
    n = std::min(n, out.size());
    std::partial_sort(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(n), out.end(),
                      [](const auto& a, const auto& b) {
                          return a.second != b.second ? a.second > b.second : a.first < b.first;
                      });
    out.resize(n);
    return out;
}

// =============================================================================
// UTF-8 conversion (no deprecated <codecvt>)
// =============================================================================

std::string toUtf8(const std::wstring& w) {
    std::string out;
    out.reserve(w.size());
    for (std::size_t i = 0; i < w.size(); ++i) {
        std::uint32_t cp = static_cast<std::uint32_t>(w[i]);
        if constexpr (sizeof(wchar_t) == 2) {               // UTF-16 surrogate pair
            if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < w.size()) {
                const std::uint32_t lo = static_cast<std::uint32_t>(w[i + 1]);
                if (lo >= 0xDC00 && lo <= 0xDFFF) {
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    ++i;
                }
            }
        }
        if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;      // lone surrogate
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

std::wstring fromUtf8(const std::string& s) {
    std::wstring out;
    out.reserve(s.size());
    auto emit = [&](std::uint32_t cp) {
        if constexpr (sizeof(wchar_t) == 2) {
            if (cp >= 0x10000) {
                cp -= 0x10000;
                out.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
                out.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
                return;
            }
        }
        out.push_back(static_cast<wchar_t>(cp));
    };
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        int len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
        if (len == 0 || i + static_cast<std::size_t>(len) > s.size()) { emit(0xFFFD); ++i; continue; }
        std::uint32_t cp = len == 1 ? c : len == 2 ? (c & 0x1F) : len == 3 ? (c & 0x0F) : (c & 0x07);
        bool ok = true;
        for (int k = 1; k < len; ++k) {
            const unsigned char cc = static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]);
            if ((cc & 0xC0) != 0x80) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (!ok || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) { emit(0xFFFD); ++i; continue; }
        emit(cp);
        i += static_cast<std::size_t>(len);
    }
    return out;
}

// =============================================================================
// Model file format  (UTF-8, one record per line, fields separated by TAB)
//
//   NTUFINLAB-NB    1                <- magic, format version
//   name            headlines
//   alpha           1
//   bigrams         1
//   negation        1
//   numeric_labels  1
//   classes         2
//   -1              4                <- label, document count   (K lines)
//   1               4
//   features        56
//   analysts        1   1            <- feature, count per class (V lines, sorted)
//   ...
//
// Tabs, newlines and backslashes inside fields are escaped as \t \n \r \\.
// Numbers are written and read in the "C" locale, so files move between PCs with
// different regional settings.
// =============================================================================

namespace {

const char* const kMagic = "NTUFINLAB-NB";
const int kFormatVersion = 1;

std::string escapeField(const std::wstring& w) {
    std::string out;
    for (char c : toUtf8(w)) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\t': out += "\\t"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            default: out.push_back(c);
        }
    }
    return out;
}

std::wstring unescapeField(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            const char n = s[++i];
            out.push_back(n == 't' ? '\t' : n == 'n' ? '\n' : n == 'r' ? '\r' : n);
        } else {
            out.push_back(s[i]);
        }
    }
    return fromUtf8(out);
}

std::string fmtDouble(double d) {
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os.precision(17);
    os << d;
    return os.str();
}

class LineReader {
public:
    explicit LineReader(std::istream& is) : is_(is) {}

    std::vector<std::string> next() {
        std::string line;
        if (!std::getline(is_, line)) fail("unexpected end of file");
        ++lineNo_;
        if (lineNo_ == 1 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);                                   // tolerate a UTF-8 BOM
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> fields;
        std::size_t start = 0;
        for (;;) {
            const std::size_t tab = line.find('\t', start);
            fields.push_back(line.substr(start, tab == std::string::npos ? std::string::npos
                                                                         : tab - start));
            if (tab == std::string::npos) break;
            start = tab + 1;
        }
        return fields;
    }

    std::vector<std::string> expect(const char* key, std::size_t nFields) {
        auto f = next();
        if (f.size() != nFields || f[0] != key)
            fail(std::string("expected '") + key + "' with " + std::to_string(nFields - 1) +
                 " value(s)");
        return f;
    }

    double number(const std::string& s) {
        std::istringstream in(s);
        in.imbue(std::locale::classic());
        double d;
        if (!(in >> d) || !(in >> std::ws).eof() || !std::isfinite(d)) fail("bad number '" + s + "'");
        return d;
    }

    std::size_t count(const std::string& s) {
        const double d = number(s);
        if (d < 0 || d != std::floor(d) || d > 1e12) fail("bad count '" + s + "'");
        return static_cast<std::size_t>(d);
    }

    [[noreturn]] void fail(const std::string& msg) const {
        throw std::runtime_error("model file line " + std::to_string(lineNo_) + ": " + msg);
    }

private:
    std::istream& is_;
    int lineNo_ = 0;
};

}  // namespace

void NaiveBayes::save(std::ostream& os, const std::wstring& name, bool numericLabels) const {
    if (classes_.empty()) throw std::logic_error("model not trained");
    const std::size_t K = classes_.size();

    os << kMagic << '\t' << kFormatVersion << '\n'
       << "name\t" << escapeField(name) << '\n'
       << "alpha\t" << fmtDouble(opt_.alpha) << '\n'
       << "bigrams\t" << (opt_.bigrams ? 1 : 0) << '\n'
       << "negation\t" << (opt_.markNegation ? 1 : 0) << '\n'
       << "numeric_labels\t" << (numericLabels ? 1 : 0) << '\n'
       << "classes\t" << K << '\n';
    for (std::size_t c = 0; c < K; ++c)
        os << escapeField(classes_[c]) << '\t' << docCount_[c] << '\n';

    std::vector<const std::wstring*> feats;                 // sorted -> stable, diffable
    feats.reserve(vocab_.size());
    for (const auto& f : vocab_) feats.push_back(&f);
    std::sort(feats.begin(), feats.end(),
              [](const std::wstring* a, const std::wstring* b) { return *a < *b; });

    os << "features\t" << feats.size() << '\n';
    for (const std::wstring* f : feats) {
        os << escapeField(*f);
        for (std::size_t c = 0; c < K; ++c) {
            auto it = counts_[c].find(*f);
            os << '\t' << fmtDouble(it == counts_[c].end() ? 0.0 : it->second);
        }
        os << '\n';
    }
    if (!os) throw std::runtime_error("write failed");
}

std::shared_ptr<NaiveBayes> NaiveBayes::load(std::istream& is, std::wstring& name,
                                             bool& numericLabels) {
    LineReader r(is);
    auto head = r.next();
    if (head.size() != 2 || head[0] != kMagic) r.fail("not an NTUFinLab Naive Bayes model");
    if (r.number(head[1]) != kFormatVersion) r.fail("unsupported format version " + head[1]);

    auto m = std::make_shared<NaiveBayes>();
    name = unescapeField(r.expect("name", 2)[1]);
    m->opt_.alpha = r.number(r.expect("alpha", 2)[1]);
    if (!(m->opt_.alpha > 0)) r.fail("alpha must be > 0");
    m->opt_.bigrams = r.count(r.expect("bigrams", 2)[1]) != 0;
    m->opt_.markNegation = r.count(r.expect("negation", 2)[1]) != 0;
    numericLabels = r.count(r.expect("numeric_labels", 2)[1]) != 0;

    const std::size_t K = r.count(r.expect("classes", 2)[1]);
    if (K < 2) r.fail("need at least 2 classes");
    m->nDocs_ = 0;
    for (std::size_t c = 0; c < K; ++c) {
        auto f = r.next();
        if (f.size() != 2) r.fail("expected: label <TAB> document count");
        m->classes_.push_back(unescapeField(f[0]));
        m->docCount_.push_back(r.count(f[1]));
        m->nDocs_ += m->docCount_.back();
    }
    for (std::size_t c = 0; c < K; ++c)
        if (m->docCount_[c] == 0) r.fail("class with zero documents");
    {
        auto sorted = m->classes_;
        std::sort(sorted.begin(), sorted.end());
        if (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end())
            r.fail("duplicate class label");
    }

    const std::size_t V = r.count(r.expect("features", 2)[1]);
    m->counts_.assign(K, {});
    m->total_.assign(K, 0.0);
    for (std::size_t v = 0; v < V; ++v) {
        auto f = r.next();
        if (f.size() != K + 1) r.fail("expected: feature + one count per class");
        const std::wstring feat = unescapeField(f[0]);
        if (!m->vocab_.insert(feat).second) r.fail("duplicate feature");
        for (std::size_t c = 0; c < K; ++c) {
            const double cnt = r.number(f[c + 1]);
            if (cnt < 0) r.fail("negative count");
            if (cnt > 0) { m->counts_[c][feat] = cnt; m->total_[c] += cnt; }
        }
    }
    return m;
}

// =============================================================================
// Registry
// =============================================================================

ModelRegistry& ModelRegistry::instance() {
    static ModelRegistry r;
    return r;
}

static std::wstring stripVersion(const std::wstring& h) {
    const auto p = h.rfind(L"::");
    return p == std::wstring::npos ? h : h.substr(0, p);
}

std::wstring ModelRegistry::put(const std::wstring& name, std::shared_ptr<const NaiveBayes> m,
                                bool numericLabels) {
    std::lock_guard<std::mutex> lock(mu_);
    ModelEntry& e = models_[toLower(name)];
    e.model = std::move(m);
    e.numericLabels = numericLabels;
    e.name = name;
    e.sourcePath.clear();          // trained in Excel, not loaded from a file
    e.sourceSize = 0;
    e.sourceTime = 0;
    ++e.version;
    return name + L"::" + std::to_wstring(e.version);
}

bool ModelRegistry::get(const std::wstring& handle, ModelEntry& out) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = models_.find(toLower(stripVersion(handle)));
    if (it == models_.end() || !it->second.model) return false;
    out = it->second;
    return true;
}

void ModelRegistry::clear() {
    std::lock_guard<std::mutex> lock(mu_);
    models_.clear();
}

namespace fs = std::filesystem;

static std::mutex& fileMutex() {      // serialises file I/O across calc threads
    static std::mutex m;
    return m;
}

static void fileStamp(const fs::path& p, std::uintmax_t& size, long long& time) {
    size = fs::file_size(p);
    time = static_cast<long long>(fs::last_write_time(p).time_since_epoch().count());
}

std::wstring ModelRegistry::saveToFile(const std::wstring& handle, const std::wstring& path) const {
    ModelEntry e;
    if (!get(handle, e)) throw std::runtime_error("unknown model");
    if (path.empty()) throw std::invalid_argument("path is empty");

    const fs::path target = fs::absolute(fs::path(path));
    fs::path tmp = target;
    tmp += L".tmp";

    std::lock_guard<std::mutex> lock(fileMutex());
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("cannot open file for writing (check the folder exists)");
        e.model->save(out, e.name, e.numericLabels);
        out.close();
        if (!out) throw std::runtime_error("write failed");
    }
    std::error_code ec;
    fs::rename(tmp, target, ec);          // replaces an existing file
    if (ec) {
        fs::remove(tmp, ec);
        throw std::runtime_error("cannot replace target file (is it open elsewhere?)");
    }
    return target.wstring();
}

std::wstring ModelRegistry::loadFromFile(const std::wstring& path, const std::wstring& nameIn) {
    if (path.empty()) throw std::invalid_argument("path is empty");
    const fs::path p = fs::absolute(fs::path(path));
    if (!fs::exists(p)) throw std::runtime_error("file not found");
    const std::wstring name = nameIn.empty() ? p.stem().wstring() : nameIn;
    const std::wstring key = toLower(name);

    std::lock_guard<std::mutex> ioLock(fileMutex());
    std::uintmax_t size = 0;
    long long time = 0;
    fileStamp(p, size, time);
    {
        std::lock_guard<std::mutex> lock(mu_);
        auto it = models_.find(key);
        if (it != models_.end() && it->second.model && it->second.sourcePath == p.wstring() &&
            it->second.sourceSize == size && it->second.sourceTime == time)
            return it->second.name + L"::" + std::to_wstring(it->second.version);
    }

    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open file for reading");
    std::wstring storedName;
    bool numeric = false;
    std::shared_ptr<NaiveBayes> m = NaiveBayes::load(in, storedName, numeric);

    std::lock_guard<std::mutex> lock(mu_);
    ModelEntry& e = models_[key];
    e.model = std::move(m);
    e.numericLabels = numeric;
    e.name = name;
    e.sourcePath = p.wstring();
    e.sourceSize = size;
    e.sourceTime = time;
    ++e.version;
    return name + L"::" + std::to_wstring(e.version);
}

}  // namespace sentiment
}  // namespace ntu
