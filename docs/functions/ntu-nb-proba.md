---
title: NTU_NB_PROBA
---

# NTU_NB_PROBA

Probability of a label for a text, or the probability of every label.

## Syntax

```
=NTU_NB_PROBA(model, text, [class])
```

| Argument | Description |
|---|---|
| `model` | Model handle returned by [NTU_NB_TRAIN](ntu-nb-train.md) or [NTU_NB_LOAD](ntu-nb-load.md), e.g. a cell containing `headlines::1`. |
| `text` | Text to classify. A single cell, or a range. |
| `class` | Optional. The label whose probability you want, e.g. "Positive" or 1. Leave it out to get all labels. |

## Returns

- With `class`: one probability per text, in a range of the same shape as `text`.
- Without `class`: one row per text and one column per label, with labels in the order shown by
  [NTU_NB_INFO](ntu-nb-info.md): labels sorted as text, so Negative comes before Positive and −1 before 1. Each row sums to 1.

## Method

```
P(label | text) = exp(score(label)) / Σ exp(score(all labels))
```

where score is defined on the [NTU_NB_TRAIN](ntu-nb-train.md) page.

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

and four new headlines to classify in D2:D5:

| | D |
|---|---|
| 2 | Analysts upgrade the stock after strong earnings |
| 3 | Shares slump as demand falls |
| 4 | Margins were not robust |
| 5 | The board will meet on Tuesday |

| Formula | Result |
|---|---|
| `=NTU_NB_PROBA($B$15, D2, "Positive")` | **0.9845** |
| `=NTU_NB_PROBA($B$15, D3, "Positive")` | **0.1911** |
| `=NTU_NB_PROBA($B$15, D4, "Positive")` | **0.1067** |
| `=NTU_NB_PROBA($B$15, D5, "Positive")` | **0.5946** |

`=NTU_NB_PROBA($B$15, D2:D5)` spills a 4 × 2 table, Negative first, then Positive:

| Negative | Positive |
|---|---|
| 0.0155 | 0.9845 |
| 0.8089 | 0.1911 |
| 0.8933 | 0.1067 |
| 0.4054 | 0.5946 |

## Notes

- Naive Bayes probabilities tend to be overconfident: values near 0 or 1 are common even when the model is wrong. Use them to rank texts rather than as calibrated probabilities.
- Returns #VALUE! if `class` is not one of the model's labels. Labels are matched exactly, including case.
- Returns #N/A if `model` is not a current model handle: the cell is empty or holds an error, or the model no longer exists after Excel was restarted. Save models with [NTU_NB_SAVE](ntu-nb-save.md) and bring them back with [NTU_NB_LOAD](ntu-nb-load.md), or press Ctrl+Alt+F9 to retrain.

## See also

[NTU_NB_PREDICT](ntu-nb-predict.md) · [NTU_NB_INFO](ntu-nb-info.md) · [NTU_NB_TRAIN](ntu-nb-train.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
