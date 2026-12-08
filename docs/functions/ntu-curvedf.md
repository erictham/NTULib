---
title: NTU.CurveDF
---

# NTU.CurveDF

Discount factor(s) from a curve.

## Syntax

```
=NTU.CurveDF(curve, t_or_dates)
```

| Argument | Description |
|---|---|
| `curve` | Curve handle returned by [NTU.Curve](ntu-curve.md), e.g. a cell containing `YC:00000001`. |
| `t_or_dates` | Time as a year fraction (e.g. 1.5) or an Excel date. Can be a single cell or a range: a range returns a range of the same shape. |

## Returns

Discount factor(s). Given a range, the results spill into a range of the same shape.

## Method

```
DF(t) = exp( interpolated ln DF at t )      and DF(t) = 1 for t ≤ 0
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

| Formula | Result |
|---|---|
| `=NTU.CurveDF(B8,1)` | **0.9700** (a pillar) |
| `=NTU.CurveDF(B8,1.5)` | **0.95488** (between pillars) |
| `=NTU.CurveDF(B8,DATE(2027,12,8))` | **0.9700** (a date one year out) |
| `=NTU.CurveDF(B8,7)` | **0.81049** (extrapolated past 5 years) |
| `=NTU.CurveDF(B8,{0.75;3})` | **0.97747; 0.91254** (spills) |

## Notes

- Cells in a range that are not numbers return #N/A in the matching position.
- Returns #REF! if the handle is not a curve. This happens when the cell is empty, holds an error, or the curve no longer exists after Excel was restarted. Press Ctrl+Alt+F9 to rebuild all curves.

## See also

[NTU.Curve](ntu-curve.md) · [NTU.CurveZero](ntu-curvezero.md) · [NTU.PV](ntu-pv.md)

[All functions](../index.md) · [Conventions](../conventions.md)
