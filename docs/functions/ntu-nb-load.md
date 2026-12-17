---
title: NTU_NB_LOAD
---

# NTU_NB_LOAD

Loads a model saved by [NTU_NB_SAVE](ntu-nb-save.md) and returns a handle for the other NTU_NB
functions.

## Syntax

```
=NTU_NB_LOAD(path, [name])
```

| Argument | Description |
|---|---|
| `path` | Full path of a file written by [NTU_NB_SAVE](ntu-nb-save.md). |
| `name` | Optional. Name for the loaded model. Default: the file name without its extension. |

## Returns

A handle such as `headlines_model::1`, used exactly like a handle from
[NTU_NB_TRAIN](ntu-nb-train.md).

## Method

NTU_NB_LOAD recalculates every time Excel calculates, so models come back by themselves when you
reopen a workbook. The file is only read again if it has changed on disk. Otherwise the same
handle is returned and nothing is reloaded. When the file changes, for example after
NTU_NB_SAVE writes a retrained model, the version in the handle goes up and the formulas using it
recalculate.

## Example

A workbook that uses a saved model, with no training data:

| | A | B |
|---|---|---|
| 1 | Model | `=NTU_NB_LOAD("C:\Models\headlines_model.ntunb")` |
| 3 | **Headline** | **Prediction** |
| 4 | Analysts upgrade the stock after strong earnings | `=NTU_NB_PREDICT($B$1, A4)` |
| 5 | Shares slump as demand falls | `=NTU_NB_PREDICT($B$1, A5)` |

B1 shows **headlines_model::1**; B4 and B5 show **Positive** and **Negative**, the same results as
the model that was saved.

| Formula | Result |
|---|---|
| `=NTU_NB_LOAD("C:\Models\headlines_model.ntunb", "news")` | **news::1** |
| `=NTU_NB_LOAD("C:\Models\missing.ntunb")` | **Error: file not found** |

## Notes

- Give the loaded model a different name from any model trained in the same workbook. If a workbook trains `headlines` and also loads `headlines.ntunb` without a `name`, both are called `headlines` and replace each other.
- A damaged or edited file gives an error naming the line, e.g. `Error: model file line 12: bad number 'abc'`.
- Because it recalculates every time, formulas that use a loaded model also recalculate on every calculation. Prediction is fast, so this is not noticeable for a few thousand rows.

## See also

[NTU_NB_SAVE](ntu-nb-save.md) · [NTU_NB_PREDICT](ntu-nb-predict.md) · [NTU_NB_INFO](ntu-nb-info.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
