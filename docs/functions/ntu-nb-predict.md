---
title: NTU_NB_PREDICT
---

# NTU_NB_PREDICT

The most likely label for a text, from a trained Naive Bayes model.

## Syntax

```
=NTU_NB_PREDICT(model, text)
```

| Argument | Description |
|---|---|
| `model` | Model handle returned by [NTU_NB_TRAIN](ntu-nb-train.md) or [NTU_NB_LOAD](ntu-nb-load.md), e.g. a cell containing `headlines::1`. |
| `text` | Text to classify. A single cell, or a range: a range returns a range of the same shape. |

## Returns

The label with the highest probability (see [NTU_NB_PROBA](ntu-nb-proba.md)), as text, or as a
number if the model was trained on numeric labels.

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
| `=NTU_NB_PREDICT($B$15, D2)` | **Positive** |
| `=NTU_NB_PREDICT($B$15, D3)` | **Negative** |
| `=NTU_NB_PREDICT($B$15, D4)` | **Negative** ("were" and "not" appear only in negative training text; the unseen `NOT_robust` is ignored) |
| `=NTU_NB_PREDICT($B$15, D5)` | **Positive** (a neutral sentence still gets one of the two labels) |
| `=NTU_NB_PREDICT($B$15, D2:D5)` | **Positive; Negative; Negative; Positive** (spills) |

Trained on 1 and −1 instead of Positive and Negative, the same formulas return **1, −1, −1, 1** as numbers.

## Notes

- The model can only return labels it was trained on. A sentence like D5 that resembles neither label still gets one; check [NTU_NB_PROBA](ntu-nb-proba.md), which is close to 0.5 for such cases (0.5946 here), or train a Neutral label.
- A text with no known words gets the label that was most common in training, with probabilities equal to the training shares. If labels are equally common, the first in sorted order wins (Negative in this example, at 0.5).
- Returns #N/A if `model` is not a current model handle: the cell is empty or holds an error, or the model no longer exists after Excel was restarted. Save models with [NTU_NB_SAVE](ntu-nb-save.md) and bring them back with [NTU_NB_LOAD](ntu-nb-load.md), or press Ctrl+Alt+F9 to retrain.

## See also

[NTU_NB_PROBA](ntu-nb-proba.md) · [NTU_NB_TRAIN](ntu-nb-train.md) · [NTU_SENTIMENT_LABEL](ntu-sentiment-label.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
