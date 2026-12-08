---
title: NTU.Curve
---

# NTU.Curve

Builds a discount curve from discount factors and returns a handle that other curve functions use.

## Syntax

```
=NTU.Curve(today, ccy, times, dfs)
```

| Argument | Description |
|---|---|
| `today` | Valuation date, as an Excel date. |
| `ccy` | Currency code as text, e.g. "SGD". Stored in upper case. |
| `times` | Pillar times: year fractions or Excel dates, strictly increasing and after today. |
| `dfs` | Discount factors for those times, all > 0. Same number of cells as times. |

## Returns

A handle such as `YC:00000001`. Point other curve functions at the cell holding it.

## Method

```
A point (t = 0, DF = 1) is added automatically.
Time:           ACT/365F year fraction from today
Interpolation:  linear in ln(DF), i.e. piecewise-flat continuous forward rates
Extrapolation:  beyond the last pillar, the last segment's forward rate is held flat
```

## Example

The examples on this page use a curve built on 8 December 2026 from four points:

| | A | B |
|---|---|---|
| 1 | Today | 08-Dec-2026 |
| 2 | **Years** | **DF** |
| 3 | 0.5 | 0.985 |
| 4 | 1 | 0.970 |
| 5 | 2 | 0.940 |
| 6 | 5 | 0.860 |
| 8 | Curve | `=NTU.Curve(B1,"SGD",A3:A6,B3:B6)` |

B8 shows a handle such as `YC:00000001`. Use `B8` as the `curve` argument in [NTU.CurveDF](ntu-curvedf.md),
[NTU.CurveZero](ntu-curvezero.md), [NTU.CurveFwd](ntu-curvefwd.md), [NTU.PV](ntu-pv.md) and [NTU.BSCurve](ntu-bscurve.md).

## Notes

- Any time input above 1000 is treated as an Excel date, anything else as a year fraction. So 46729 (8 Dec 2027) and 1 mean the same thing for a curve built on 8 Dec 2026.
- An explicit first point of (today, 1.0) or (0, 1.0) is accepted and ignored.
- Input problems are returned as text starting with `#Error:`, e.g. `#Error: times must be strictly increasing and after today` or `#Error: DFs must be positive`. Functions that use the handle then show #REF!.
- The handle changes every time the cell recalculates, so formulas that use it update too. Old curves are freed automatically.
- Handles are not saved with the workbook. After reopening a file, press Ctrl+Alt+F9 to rebuild the curves.

## See also

[NTU.CurveDF](ntu-curvedf.md) · [NTU.CurveZero](ntu-curvezero.md) · [NTU.CurveFwd](ntu-curvefwd.md) · [NTU.PV](ntu-pv.md) · [NTU.BSCurve](ntu-bscurve.md)

[All functions](../index.md) · [Conventions](../conventions.md)
