---
title: NTU_NB_INFO
---

# NTU_NB_INFO

Summary of a trained model: its handle, training size, settings and labels.

## Syntax

```
=NTU_NB_INFO(model)
```

| Argument | Description |
|---|---|
| `model` | Model handle returned by [NTU_NB_TRAIN](ntu-nb-train.md) or [NTU_NB_LOAD](ntu-nb-load.md), e.g. a cell containing `headlines::1`. |

## Returns

A two-column table, one row per item:

| Item | Value |
|---|---|
| model | The current handle |
| documents | Number of training texts used (blank rows are not counted) |
| vocabulary | Number of distinct features learned |
| alpha | Smoothing used |
| bigrams | TRUE if word pairs were used |
| docs in class … | One row per label, in the column order used by [NTU_NB_PROBA](ntu-nb-proba.md) |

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

`=NTU_NB_INFO(B15)`:

| | |
|---|---|
| model | headlines::1 |
| documents | 12 |
| vocabulary | 110 |
| alpha | 1 |
| bigrams | TRUE |
| docs in class Negative | 6 |
| docs in class Positive | 6 |

Trained with `alpha` 0.5 and `use_bigrams` FALSE, the vocabulary falls to 53 and bigrams shows FALSE.

## Notes

- Returns #N/A if `model` is not a current model handle: the cell is empty or holds an error, or the model no longer exists after Excel was restarted. Save models with [NTU_NB_SAVE](ntu-nb-save.md) and bring them back with [NTU_NB_LOAD](ntu-nb-load.md), or press Ctrl+Alt+F9 to retrain.

## See also

[NTU_NB_TRAIN](ntu-nb-train.md) · [NTU_NB_PROBA](ntu-nb-proba.md) · [NTU_NB_TOPWORDS](ntu-nb-topwords.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
