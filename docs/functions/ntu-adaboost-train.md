---
title: NTU_ADABOOST_TRAIN
---

# NTU_ADABOOST_TRAIN

Trains an AdaBoost classifier, which combines many one-split decision trees (stumps), and returns a handle.

## Syntax

```
=NTU_ADABOOST_TRAIN(name, features, labels, [rounds], [min_leaf])
```

| Argument | Description |
|---|---|
| `name` | Name for the model, as text, e.g. "credit". Not case-sensitive. |
| `features` | Range of numbers: one row per observation, one column per feature. TRUE/FALSE count as 1/0. |
| `labels` | One column of labels, one per row: text, numbers or TRUE/FALSE. 2 to 50 distinct labels. |
| `rounds` | Optional. Number of boosting rounds. Default 50. Training stops early if a stump classifies every row correctly or progress stalls. |
| `min_leaf` | Optional. Fewest rows on either side of a split. Default 1. |

## Returns

A handle such as `ada::1`: the name, then a version that increases each time the model is retrained.

## Method

Each round fits a stump to weighted data, then raises the weight of the rows it got wrong so the next
stump concentrates on them. The prediction is a weighted vote of the stumps:

```
r = weighted share right − weighted share wrong
vote of the stump = ½ ln[(1 + r) / (1 − r)]
```

With more than two labels, one such model is trained per label against all the others.

## Example

The examples use ten invented firms:

| | A | B | C | D |
|---|---|---|---|---|
| 1 | **Firm** | **Leverage** | **Coverage** | **Distress** |
| 2 | 1 | 0.20 | 9 | 0 |
| 3 | 2 | 0.30 | 7 | 0 |
| 4 | 3 | 0.35 | 8 | 0 |
| 5 | 4 | 0.40 | 5 | 0 |
| 6 | 5 | 0.45 | 3 | 1 |
| 7 | 6 | 0.55 | 4 | 0 |
| 8 | 7 | 0.60 | 2 | 1 |
| 9 | 8 | 0.70 | 2.5 | 1 |
| 10 | 9 | 0.75 | 1 | 1 |
| 11 | 10 | 0.85 | 0.5 | 1 |

| Formula | Result |
|---|---|
| `=NTU_ADABOOST_TRAIN("ada", B2:C11, D2:D11)` | **ada::1** |

## Notes

- Rows with a missing label or a missing or non-numeric feature are left out. [NTU_ML_INFO](ntu-ml-info.md) reports how many.
- Problems are returned as text starting with `Error:`.
- Training accuracy flatters a model. Keep some rows aside and test on those.
- Models are lost when Excel closes. Press **Ctrl+Alt+F9** after reopening a workbook to retrain.
- [NTU_ML_PROBA](ntu-ml-proba.md) returns the share of the vote, which ranks rows well but is not a calibrated probability.

## See also

[NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
