---
title: NTU_ML_PREDICT
---

# NTU_ML_PREDICT

Predicted label for each row, from a trained model.

## Syntax

```
=NTU_ML_PREDICT(model, features)
```

| Argument | Description |
|---|---|
| `model` | The cell holding the handle. |
| `features` | Rows to classify: one row per observation, one column per feature. TRUE/FALSE count as 1/0. Same columns, in the same order, as in training. |

## Returns

One label per row, of the same kind (text, number or TRUE/FALSE) as the training labels. A range spills.

## Method

The label with the highest [NTU_ML_PROBA](ntu-ml-proba.md).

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

F1 holds the model: `=NTU_LOGIT_TRAIN("logit", B2:C11, D2:D11, 1)`

| Formula | Result |
|---|---|
| `=NTU_ML_PREDICT(F1, B2:C2)` | **0** |
| `=NTU_ML_PREDICT(F1, B11:C11)` | **1** |

## Notes

- Works with models from [NTU_ADABOOST_TRAIN](ntu-adaboost-train.md), [NTU_DTREE_TRAIN](ntu-dtree-train.md) or [NTU_LOGIT_TRAIN](ntu-logit-train.md).
- **#N/A**: missing or invalid model. **#VALUE!**: wrong number of columns, or a missing or non-numeric feature in that row. Blank rows stay blank.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
