---
title: NTU_LOGIT_COEF
---

# NTU_LOGIT_COEF

Coefficients and odds ratios of a logistic regression.

## Syntax

```
=NTU_LOGIT_COEF(model, [feature_names])
```

| Argument | Description |
|---|---|
| `model` | The cell holding the handle. |
| `feature_names` | Optional. Range with one name per feature, such as the header row. Default x1, x2, … |

## Returns

A table with a header row: term, log-odds, odds ratio. The first term is the intercept.

## Method

A coefficient is the change in the log-odds of the second label for a one-unit rise in the feature.
The odds ratio is `EXP(coefficient)`: the factor by which the odds are multiplied.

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
| `=NTU_LOGIT_COEF(F1, B1:C1)` | **intercept −0.3794; Leverage 3.6668; Coverage −0.3748** |

## Notes

- Coefficients are in the units of your data.
- No standard errors are given.
- **#N/A**: missing or invalid model.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
