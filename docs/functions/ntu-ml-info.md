---
title: NTU_ML_INFO
---

# NTU_ML_INFO

Summary of a trained model.

## Syntax

```
=NTU_ML_INFO(model)
```

| Argument | Description |
|---|---|
| `model` | The cell holding the handle. |

## Returns

A two-column table: model, algorithm, rows used, rows skipped, features, training accuracy, the settings used, and the labels in order.

## Method

Training accuracy is the share of training rows the model classifies correctly.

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
| `=NTU_ML_INFO(F1)` | **10 rows used, 2 features, training accuracy 0.9** |

## Notes

- **#N/A**: missing or invalid model.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
