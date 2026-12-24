---
title: NTU_DTREE_RULES
---

# NTU_DTREE_RULES

The splits of a decision tree, as indented text.

## Syntax

```
=NTU_DTREE_RULES(model, [feature_names])
```

| Argument | Description |
|---|---|
| `model` | The cell holding the handle. |
| `feature_names` | Optional. Range with one name per feature, such as the header row. Default x1, x2, … |

## Returns

One row per node. Leaves show the predicted label, its share and the number of training rows.

## Method

```
all rows
    Coverage <= 3.5  ->  1 (100% of 5 rows)
    Coverage > 3.5  ->  0 (100% of 5 rows)
```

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

F1 holds the model: `=NTU_DTREE_TRAIN("tree", B2:C11, D2:D11, 2, 1)`

| Formula | Result |
|---|---|
| `=NTU_DTREE_RULES(F1, B1:C1)` | **the three lines above** |

## Notes

- A monospaced or left-aligned column shows the indentation best.
- **#N/A**: missing or invalid model.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_DTREE_TRAIN](ntu-dtree-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md)

[All functions](../index.md) · [Conventions](../conventions.md)
