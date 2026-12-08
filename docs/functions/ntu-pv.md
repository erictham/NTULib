---
title: NTU.PV
---

# NTU.PV

Present value of a set of cash flows, discounted off a curve.

## Syntax

```
=NTU.PV(curve, cf_times, cf_amounts)
```

| Argument | Description |
|---|---|
| `curve` | Curve handle returned by [NTU.Curve](ntu-curve.md), e.g. a cell containing `YC:00000001`. |
| `cf_times` | Cash flow times: year fractions or Excel dates. |
| `cf_amounts` | Cash flow amounts, same number of cells as cf_times. |

## Returns

The present value: the sum of amount × DF(time).

## Method

```
PV = Σ amount_i × DF(t_i)        over cash flows with t_i ≥ 0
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

A 2-year bond with a 4% coupon paid semi-annually, per 100 face value:

| | D | E |
|---|---|---|
| 1 | **Years** | **Cash flow** |
| 2 | 0.5 | 2 |
| 3 | 1 | 2 |
| 4 | 1.5 | 2 |
| 5 | 2 | 102 |

| Formula | Result |
|---|---|
| `=NTU.PV(B8,D2:D5,E2:E5)` | **101.6998** |

## Notes

- Cash flows before today (t < 0) are ignored. A cash flow today (t = 0) is included at full value.
- Blank cells are skipped. Returns #VALUE! if a range contains text, or if the two ranges have different numbers of values.
- Named NTU.PV because Excel already has a built-in PV function.
- Returns #REF! if the handle is not a curve. This happens when the cell is empty, holds an error, or the curve no longer exists after Excel was restarted. Press Ctrl+Alt+F9 to rebuild all curves.

## See also

[NTU.CurveDF](ntu-curvedf.md) · [NTU.Curve](ntu-curve.md)

[All functions](../index.md) · [Conventions](../conventions.md)
