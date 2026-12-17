---
title: Text sentiment
---

# Text sentiment

NTUFinLab can score the sentiment of text, such as news headlines, earnings-call sentences or
analyst comments, directly in Excel. The functions are under **NTUFinLab Text** in
**Formulas → Insert Function**.

There are two approaches. Both work on a single cell or a whole range.

| | Word-list scorer | Naive Bayes classifier |
|---|---|---|
| Functions | [NTU_SENTIMENT](functions/ntu-sentiment.md), [NTU_SENTIMENT_LABEL](functions/ntu-sentiment-label.md), [NTU_SENTIMENT_DETAIL](functions/ntu-sentiment-detail.md) | [NTU_NB_TRAIN](functions/ntu-nb-train.md), [NTU_NB_PREDICT](functions/ntu-nb-predict.md), [NTU_NB_PROBA](functions/ntu-nb-proba.md), [NTU_NB_TOPWORDS](functions/ntu-nb-topwords.md), [NTU_NB_INFO](functions/ntu-nb-info.md), [NTU_NB_SAVE](functions/ntu-nb-save.md), [NTU_NB_LOAD](functions/ntu-nb-load.md) |
| Needs training data | No | Yes: texts with labels you supply |
| Output | A score from −1 to +1, or Positive / Negative / Neutral | Your own labels (e.g. Positive/Negative, 1/−1, Buy/Hold/Sell) with probabilities |
| How it decides | A built-in [list of scored words](sentiment-lexicon.md), adjusted for negation and emphasis | Word frequencies learned from your examples |
| Good for | A quick first look; transparent, rule-based scoring | Text in your own domain, or labels other than positive/negative |

## Word-list scorer

Each word in the text that appears in the [built-in word list](sentiment-lexicon.md) contributes
its score, a *valence* between about −3.3 and +3.2. The scores are adjusted for context and
combined into one number between −1 and +1:

| Rule | Example | Effect |
|---|---|---|
| Negation | "**not** strong" | A negator (not, no, never, without, isn't, doesn't, …) in the 3 words before a scored word flips and shrinks its score: × −0.74 |
| Intensifiers | "**very** strong" | very, sharply, significantly, … in the 3 words before add 0.293 to the size of the score |
| Dampeners | "**slightly** weaker" | slightly, somewhat, marginally, … subtract 0.293 from the size of the score |
| Contrast | "weaker, **but** improved" | Scores before *but / however / although / though / yet* count half; scores after count 1.5 times |
| Exclamation marks | "improved!" | Each ! (up to 4) adds 0.292 in the direction of the total |
| Phrases | "beat estimates", "cut guidance" | Multi-word entries are matched before single words |

Modifiers only look *backwards* and stop at punctuation, so in "improved sharply" the word
"sharply" has no effect.

The list is general-purpose with a finance slant, and it is short (226 entries). For serious
work, extend or replace entries with the `custom_lexicon` argument: a two-column range of
word or phrase | valence. A valence of 0 switches off a built-in word. For example, "risk" is
mildly negative in news but neutral in a risk-management report.

## Naive Bayes classifier

[NTU_NB_TRAIN](functions/ntu-nb-train.md) learns from examples you label yourself. It counts how
often each word, and each pair of adjacent words, appears in texts of each label. To classify new
text it combines those frequencies to find the most likely label.

A typical layout:

| | A | B | C |
|---|---|---|---|
| 1 | **Headline** | **Label** | |
| 2 | Revenue beat estimates and margins improved | Positive | |
| … | … | … | |
| 13 | Earnings were not strong this quarter | Negative | |
| 15 | Model | `=NTU_NB_TRAIN("headlines", A2:A13, B2:B13)` | → `headlines::1` |
| 17 | **New headline** | **Prediction** | **P(Positive)** |
| 18 | Analysts upgrade the stock after strong earnings | `=NTU_NB_PREDICT($B$15, A18)` | `=NTU_NB_PROBA($B$15, A18, "Positive")` |

Then use [NTU_NB_TOPWORDS](functions/ntu-nb-topwords.md) to see which words drive each label,
and [NTU_NB_SAVE](functions/ntu-nb-save.md) / [NTU_NB_LOAD](functions/ntu-nb-load.md) to keep a
model for later.

A dozen examples is enough to try the functions. For results you would trust, use hundreds of
labelled texts per class, and test the model on texts it was not trained on.

## Model handles

NTU_NB_TRAIN and NTU_NB_LOAD return a **handle** such as `headlines::1`: the model's name, then a
version number. The other NTU_NB functions take the cell holding the handle as their `model`
argument.

- Retraining increases the version (`headlines::2`), so every formula that uses the model
  recalculates by itself.
- Trained models live only while Excel is open. To keep one, save it with
  [NTU_NB_SAVE](functions/ntu-nb-save.md). Load it with [NTU_NB_LOAD](functions/ntu-nb-load.md),
  which reloads automatically when you reopen the workbook.
- Model names are not case-sensitive. Two formulas that train or load under the same name replace
  each other's model, so give each model its own name.

## Text handling

- Text is lower-cased and split into words. Apostrophes and hyphens inside words are kept
  ("doesn't", "write-down"), as are decimal points and thousands separators in numbers
  ("3.5", "1,200").
- `. , ; : ! ?` end a clause: negation and intensifiers do not reach past them.
- Numbers in cells are treated as text. Empty cells in a range give an empty result in the same
  position.
- Words are split on spaces and punctuation, which suits English and other space-separated
  languages. Chinese and Japanese text are not split into words, so neither approach works
  well on them.

## Limitations

- Rule-based and bag-of-words methods do not understand sentences. Sarcasm, comparisons
  ("less bad than feared") and reported speech are often scored wrongly.
- The Naive Bayes classifier only knows its labels. It has no "Neutral" unless you train one,
  so text unlike anything it has seen comes out near 50/50 rather than neutral.
- For teaching and research exploration. Not intended for trading or investment decisions.

## References

- Hutto, C. J. and Gilbert, E. (2014). VADER: A parsimonious rule-based model for sentiment
  analysis of social media text. *Proceedings of ICWSM*. The word-list rules and constants
  follow this paper.
- Das, S. and Chen, M. (2007). Yahoo! for Amazon: Sentiment extraction from small talk on the web.
  *Management Science* 53(9). Source of the negation-marking idea used in Naive Bayes.
- Loughran, T. and McDonald, B. (2011). When is a liability not a liability? Textual analysis,
  dictionaries, and 10-Ks. *Journal of Finance* 66(1). Why general word lists mislead on financial
  text, and a finance-specific dictionary you can supply through `custom_lexicon`.

[All functions](index.md) · [Conventions](conventions.md)
