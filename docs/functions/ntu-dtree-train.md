---
title: NTU_DTREE_TRAIN
---

# NTU_DTREE_TRAIN

Trains a decision tree classifier and returns a handle.

## Syntax

```
=NTU_DTREE_TRAIN(name, features, labels, [max_depth], [min_leaf], [min_gain])
```

| Argument | Description |
|---|---|
| `name` | Name for the model, as text, e.g. "credit". Not case-sensitive. |
| `features` | Range of numbers: one row per observation, one column per feature. TRUE/FALSE count as 1/0. |
| `labels` | One column of labels, one per row: text, numbers or TRUE/FALSE. 2 to 50 distinct labels. |
| `max_depth` | Optional. Most splits between the root and a leaf. Default 5; 1 gives a single split; 0 means no limit. |
| `min_leaf` | Optional. Fewest rows in a leaf. Default 5. |
| `min_gain` | Optional. Smallest Gini gain that justifies a split. Default 1E-7. |

## Returns

A handle such as `tree::1`: the name, then a version that increases each time the model is retrained.

## Method

At each node the tree picks the feature and threshold that most reduce Gini impurity:

```
Gini = 1 − Σ (share of label k)²
gain = Gini(node) − weighted average Gini of the two halves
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

| Formula | Result |
|---|---|
| `=NTU_DTREE_TRAIN("tree", B2:C11, D2:D11, 2, 1)` | **tree::1** |

## Notes

- Rows with a missing label or a missing or non-numeric feature are left out. [NTU_ML_INFO](ntu-ml-info.md) reports how many.
- Problems are returned as text starting with `Error:`.
- Training accuracy flatters a model. Keep some rows aside and test on those.
- Models are lost when Excel closes. Press **Ctrl+Alt+F9** after reopening a workbook to retrain.
- With fewer than 2 × `min_leaf` rows the tree cannot split, so lower `min_leaf` for small tables.

## See also

[NTU_ADABOOST_TRAIN](ntu-adaboost-train.md) · [NTU_LOGIT_TRAIN](ntu-logit-train.md) · [NTU_ML_PREDICT](ntu-ml-predict.md) · [NTU_ML_PROBA](ntu-ml-proba.md) · [NTU_ML_INFO](ntu-ml-info.md) · [NTU_LOGIT_COEF](ntu-logit-coef.md) · [NTU_DTREE_RULES](ntu-dtree-rules.md)

[All functions](../index.md) · [Conventions](../conventions.md)
