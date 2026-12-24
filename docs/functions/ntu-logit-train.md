---
title: NTU_LOGIT_TRAIN
---

# NTU_LOGIT_TRAIN

Trains a two-class logistic regression and returns a handle.

## Syntax

```
=NTU_LOGIT_TRAIN(name, features, labels, [lambda])
```

| Argument | Description |
|---|---|
| `name` | Name for the model, as text, e.g. "credit". Not case-sensitive. |
| `features` | Range of numbers: one row per observation, one column per feature. TRUE/FALSE count as 1/0. |
| `labels` | One column of labels, one per row: text, numbers or TRUE/FALSE. Exactly 2 distinct labels. |
| `lambda` | Optional. L2 (ridge) penalty, ≥ 0. Default 0, which is ordinary maximum likelihood. |

## Returns

A handle such as `logit::1`: the name, then a version that increases each time the model is retrained.

## Method

```
P(second label) = 1 / (1 + exp(−(b0 + b1·x1 + b2·x2 + …)))
minimise  −log-likelihood + ½·λ·Σ bj²      (intercept not penalised; bj on standardised features)
```

The second label is the larger number, TRUE, or the later one alphabetically. With 0/1 labels the model
is for 1. Features are standardised while fitting and the coefficients converted back to your units.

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
| `=NTU_LOGIT_TRAIN("logit", B2:C11, D2:D11, 1)` | **logit::1** |

## Notes

- Rows with a missing label or a missing or non-numeric feature are left out. [NTU_ML_INFO](ntu-ml-info.md) reports how many.
- Problems are returned as text starting with `Error:`.
- Training accuracy flatters a model. Keep some rows aside and test on those.
- Models are lost when Excel closes. Press **Ctrl+Alt+F9** after reopening a workbook to retrain.
- If the features separate the two labels perfectly, as Coverage does here, the unpenalised coefficients grow without limit. Set `lambda` above 0.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
