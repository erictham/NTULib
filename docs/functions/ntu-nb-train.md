---
title: NTU_NB_TRAIN
---

# NTU_NB_TRAIN

Trains a Naive Bayes text classifier on labelled examples and returns a handle that the other
NTU_NB functions use.

## Syntax

```
=NTU_NB_TRAIN(name, texts, labels, [alpha], [use_bigrams])
```

| Argument | Description |
|---|---|
| `name` | Name for the model, as text, e.g. "headlines". Not case-sensitive. |
| `texts` | Range of training texts. |
| `labels` | Range of labels, the same size as `texts`. Any text or numbers: Positive/Negative, 1/−1, Buy/Hold/Sell. At least two different labels. |
| `alpha` | Optional. Smoothing strength, > 0. Default 1 (Laplace smoothing). Smaller values trust the training counts more. |
| `use_bigrams` | Optional. TRUE (default) also learns pairs of adjacent words, such as "cuts guidance". FALSE uses single words only. |

## Returns

A handle such as `headlines::1`: the name, then a version that increases each time the model is
retrained. Point the other NTU_NB functions at the cell holding it.

## Method

Each text is split into features: its words, plus adjacent word pairs if `use_bigrams` is TRUE.
Words after a negator (not, no, never, …), up to the next punctuation mark, get a `NOT_` prefix,
so "not strong" teaches the model `NOT_strong` rather than `strong`.

```
P(label)            = documents with that label / all documents
P(feature | label)  = (count of feature in that label + α) / (all features in that label + α·V)
                      where V is the number of distinct features

For a new text:  score(label) = ln P(label) + Σ ln P(feature | label)   over its known features
```

Features never seen in training are ignored.

## Example

The examples on this page use a model trained on twelve labelled headlines:

| | A | B |
|---|---|---|
| 1 | **Headline** | **Label** |
| 2 | Revenue beat estimates and margins improved | Positive |
| 3 | Shares rally after strong quarterly earnings | Positive |
| 4 | Analysts upgrade the stock on robust demand | Positive |
| 5 | Company raises guidance as sales grow | Positive |
| 6 | Record orders lift the profit outlook | Positive |
| 7 | Dividend increased after a solid year | Positive |
| 8 | Shares slump after a profit warning | Negative |
| 9 | Weak demand hits quarterly sales | Negative |
| 10 | Analysts downgrade the stock on falling margins | Negative |
| 11 | Company cuts guidance as costs rise | Negative |
| 12 | Losses widen and debt concerns grow | Negative |
| 13 | Earnings were not strong this quarter | Negative |
| 15 | Model | `=NTU_NB_TRAIN("headlines", A2:A13, B2:B13)` |

B15 shows the handle `headlines::1`.

`=NTU_NB_INFO(B15)` then reports 12 documents, 6 per label, and a vocabulary of 110 features.

| Formula | Result |
|---|---|
| `=NTU_NB_TRAIN("headlines", A2:A13, B2:B13)` | **headlines::1** |
| `=NTU_NB_TRAIN("headlines", A2:A13, B2:B13, 0.5, FALSE)` | **headlines::1** (single words only; 53 features) |
| `=NTU_NB_TRAIN("headlines", A2:A4, B2:B4)` | **Error: need at least 2 distinct labels** |

Editing any headline or label retrains the model and the handle becomes `headlines::2`.

## Notes

- Rows where the text or the label is empty are skipped, so you can point it at a column with spare rows.
- If every label is a number, [NTU_NB_PREDICT](ntu-nb-predict.md) returns numbers; otherwise it returns text.
- Labels are matched exactly: "Positive" and "positive" are two different labels.
- Problems are returned as text starting with `Error:`, e.g. `Error: texts and labels must be the same size` or `Error: alpha must be > 0`. Functions that use the handle then show #N/A.
- Models are not saved with the workbook. Use [NTU_NB_SAVE](ntu-nb-save.md) to keep one.
- Two formulas training under the same name replace each other's model.

## See also

[NTU_NB_PREDICT](ntu-nb-predict.md) · [NTU_NB_PROBA](ntu-nb-proba.md) · [NTU_NB_TOPWORDS](ntu-nb-topwords.md) · [NTU_NB_INFO](ntu-nb-info.md) · [NTU_NB_SAVE](ntu-nb-save.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
