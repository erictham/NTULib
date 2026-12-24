---
title: NTU_ML_PROBA
---

# NTU_ML_PROBA

Probability of one label, or of every label, for each row.

## Syntax

```
=NTU_ML_PROBA(model, features, [class])
```

| Argument | Description |
|---|---|
| `model` | The cell holding the handle. |
| `features` | Range of numbers: one row per observation, one column per feature. TRUE/FALSE count as 1/0. |
| `class` | Optional. The label whose probability you want. If omitted, one column per label, in the order shown by NTU_ML_INFO. |

## Returns

Numbers between 0 and 1. Across all labels they sum to 1 for each row.

## Method

| Model | Probability |
|---|---|
| Logistic regression | From the fitted equation |
| Decision tree | Share of training rows with that label in the leaf the row falls into |
| AdaBoost | Share of the weighted vote of the stumps; not a calibrated probability |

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
| `=NTU_ML_PROBA(F1, B2:C2, 1)` | **0.0466** |
| `=NTU_ML_PROBA(F1, B3:C3, 1)` | **0.1298** |
| `=NTU_ML_PROBA(F1, B3:C3)` | **0.8702, 0.1298** |

## Notes

- **#N/A**: missing or invalid model. **#VALUE!**: unknown label, wrong number of columns, or a missing or non-numeric feature in that row.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
