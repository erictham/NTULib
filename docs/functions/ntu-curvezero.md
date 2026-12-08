---
title: NTU.CurveZero
---

# NTU.CurveZero

Continuously compounded zero rate(s) from a curve.

## Syntax

```
=NTU.CurveZero(curve, t_or_dates)
```

| Argument | Description |
|---|---|
| `curve` | Curve handle returned by [NTU.Curve](ntu-curve.md), e.g. a cell containing `YC:00000001`. |
| `t_or_dates` | Time as a year fraction (e.g. 1.5) or an Excel date. Can be a single cell or a range: a range returns a range of the same shape. |

## Returns

Zero rate(s) as decimals, continuously compounded. Given a range, the results spill.

## Method

```
z(t) = − ln DF(t) / t
For t ≤ 0 it returns the rate of the first segment, − ln DF(t1) / t1.

To convert to annual compounding:  e^z − 1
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
| `=NTU.CurveZero(B8,1)` | **3.0459%** |
| `=NTU.CurveZero(B8,2)` | **3.0938%** |
| `=NTU.CurveZero(B8,5)` | **3.0165%** |
| `=EXP(NTU.CurveZero(B8,1))-1` | **3.0928%** (annually compounded) |

## Notes

- Cells in a range that are not numbers return #N/A in the matching position.
- Returns #REF! if the handle is not a curve. This happens when the cell is empty, holds an error, or the curve no longer exists after Excel was restarted. Press Ctrl+Alt+F9 to rebuild all curves.

## See also

[NTU.CurveDF](ntu-curvedf.md) · [NTU.CurveFwd](ntu-curvefwd.md)

[All functions](../index.md) · [Conventions](../conventions.md)
