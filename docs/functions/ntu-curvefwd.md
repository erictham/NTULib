---
title: NTU.CurveFwd
---

# NTU.CurveFwd

Continuously compounded forward rate between two times.

## Syntax

```
=NTU.CurveFwd(curve, t1, t2)
```

| Argument | Description |
|---|---|
| `curve` | Curve handle returned by [NTU.Curve](ntu-curve.md), e.g. a cell containing `YC:00000001`. |
| `t1` | Start of the forward period: year fraction or Excel date. |
| `t2` | End of the forward period: year fraction or Excel date. Must be after t1. |

## Returns

The forward rate as a decimal, continuously compounded.

## Method

```
f(t1, t2) = [ ln DF(t1) − ln DF(t2) ] / (t2 − t1)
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
| `=NTU.CurveFwd(B8,1,2)` | **3.1416%** (1y into 1y) |
| `=NTU.CurveFwd(B8,2,5)` | **2.9649%** (2y into 3y) |

Check: 1-year zero 3.0459% × 1 + forward 3.1416% × 1 = 2 × 3.0938% (the 2-year zero).

## Notes

- Returns #NUM! if t2 is not after t1.
- Returns #REF! if the handle is not a curve. This happens when the cell is empty, holds an error, or the curve no longer exists after Excel was restarted. Press Ctrl+Alt+F9 to rebuild all curves.

## See also

[NTU.CurveZero](ntu-curvezero.md) · [NTU.CurveDF](ntu-curvedf.md)

[All functions](../index.md) · [Conventions](../conventions.md)
