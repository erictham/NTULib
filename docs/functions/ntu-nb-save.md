---
title: NTU_NB_SAVE
---

# NTU_NB_SAVE

Saves a trained model to a file, so it can be loaded again after Excel is closed, in another
workbook, or on another computer.

## Syntax

```
=NTU_NB_SAVE(model, path)
```

| Argument | Description |
|---|---|
| `model` | Model handle returned by [NTU_NB_TRAIN](ntu-nb-train.md), e.g. a cell containing `headlines::1`. |
| `path` | Full path of the file to write, e.g. "C:\Models\headlines.ntunb". The folder must exist. An existing file is replaced. |

## Returns

A confirmation such as `Saved headlines::1 to C:\Models\headlines.ntunb`, or text starting with
`Error:`.

## Method

Because the formula refers to the model's handle, it runs again whenever the model is retrained,
so the file always holds the latest version. It writes to a temporary file first and then
replaces the old one, so a failed save never leaves a half-written model.

The file is plain UTF-8 text with tab-separated values. It holds the settings, each label with its
document count, then every feature with its count per label. You can open it in Notepad or Excel:

```
NTUFINLAB-NB    1
name            headlines
alpha           1
bigrams         1
negation        1
numeric_labels  0
classes         2
Negative        6
Positive        6
features        110
NOT_quarter     1    0
NOT_strong      1    0
...
```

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

| Formula | Result |
|---|---|
| `=NTU_NB_SAVE(B15, "C:\Models\headlines_model.ntunb")` | **Saved headlines::1 to C:\Models\headlines_model.ntunb** |
| `=NTU_NB_SAVE(B15, "C:\NoSuchFolder\x.ntunb")` | **Error: cannot open file for writing (check the folder exists)** |

To save next to the workbook (Excel 365, once the workbook has been saved):

```
=NTU_NB_SAVE(B15, TEXTBEFORE(CELL("filename",A1),"[") & "headlines_model.ntunb")
```

## Notes

- Use a full path. A relative path is resolved against Excel's current folder, which changes as you open files.
- `.ntunb` is a suggested extension; any name works.
- Returns #N/A if `model` is empty or an error, and `Error: unknown model` if the handle is no longer current.
- `Error: cannot replace target file` usually means the file is open in another program.

## See also

[NTU_NB_LOAD](ntu-nb-load.md) · [NTU_NB_TRAIN](ntu-nb-train.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
