---
title: NTU_NB_TOPWORDS
---

# NTU_NB_TOPWORDS

The words (and word pairs) that point most strongly to a label, with their strength.

## Syntax

```
=NTU_NB_TOPWORDS(model, class, [n])
```

| Argument | Description |
|---|---|
| `model` | Model handle returned by [NTU_NB_TRAIN](ntu-nb-train.md) or [NTU_NB_LOAD](ntu-nb-load.md), e.g. a cell containing `headlines::1`. |
| `class` | The label to explain, e.g. "Positive". |
| `n` | Optional. Number of features to return, ≥ 1. Default 10. |

## Returns

A range of `n` rows and 2 columns, strongest first: the feature, then its log-odds. Word pairs
are shown joined by `__` (e.g. `analysts__upgrade`); words after a negator start with `NOT_`.

## Method

```
log-odds(feature) = ln P(feature | class) − ln P(feature | all other classes)
```

using the same smoothing as [NTU_NB_TRAIN](ntu-nb-train.md). Positive values favour the class;
a log-odds of 0.69 means the feature is about twice as likely in that class (e^0.69 ≈ 2).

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

For this page the model is trained on single words only, which gives a more readable list:
`=NTU_NB_TRAIN("headlines", A2:A13, B2:B13, 1, FALSE)`.

`=NTU_NB_TOPWORDS(B15, "Positive", 5)`:

| | |
|---|---|
| beat | 0.6820 |
| dividend | 0.6820 |
| estimates | 0.6820 |
| improved | 0.6820 |
| increased | 0.6820 |

`=NTU_NB_TOPWORDS(B15, "Negative", 5)`:

| | |
|---|---|
| NOT_quarter | 0.7043 |
| NOT_strong | 0.7043 |
| NOT_this | 0.7043 |
| concerns | 0.7043 |
| costs | 0.7043 |

With twelve headlines, every distinctive word appears exactly once, so they tie and are listed
A to Z. With a realistic training set of hundreds of texts the values separate and the list
becomes informative. Note `NOT_quarter` and `NOT_this`: negation marking runs to the end of the
clause, so it also tags words that are not really negated.

## Notes

- Ties are listed in alphabetical order. Fewer than `n` rows are returned if the model has fewer features.
- Returns #VALUE! if `class` is not one of the model's labels, and #NUM! if `n` is less than 1.
- Returns #N/A if `model` is not a current model handle: the cell is empty or holds an error, or the model no longer exists after Excel was restarted. Save models with [NTU_NB_SAVE](ntu-nb-save.md) and bring them back with [NTU_NB_LOAD](ntu-nb-load.md), or press Ctrl+Alt+F9 to retrain.

## See also

[NTU_NB_INFO](ntu-nb-info.md) · [NTU_NB_PROBA](ntu-nb-proba.md) · [NTU_NB_TRAIN](ntu-nb-train.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
