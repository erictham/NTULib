---
title: NTU.BSCurve
---

# NTU.BSCurve

Black-Scholes price of a European call or put, discounting off a yield curve instead of a flat rate.

## Syntax

```
=NTU.BSCurve(S, K, T, sigma, isCall, curve)
```

| Argument | Description |
|---|---|
| `S` | Spot price, > 0. |
| `K` | Strike, > 0. |
| `T` | Expiry: year fraction or Excel date. |
| `sigma` | Annual volatility as a decimal, > 0. |
| `isCall` | 1 for a call, 0 for a put. |
| `curve` | Curve handle returned by [NTU.Curve](ntu-curve.md), e.g. a cell containing `YC:00000001`. |

## Returns

The option price.

## Method

```
DF = DF(T) from the curve,   F = S / DF          (forward price, no dividends)
d1 = [ ln(F/K) + σ²T/2 ] / (σ √T),   d2 = d1 − σ √T

Call = DF [ F N(d1) − K N(d2) ]
Put  = DF [ K N(−d2) − F N(−d1) ]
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
| `=NTU.BSCurve(100,100,1,0.2,1,B8)` | **9.4366** (call) |
| `=NTU.BSCurve(100,100,1,0.2,0,B8)` | **6.4366** (put) |
| `=BlackScholes(100,100,1,NTU.CurveZero(B8,1),0.2,1)` | **9.4366** (same, using the 1-year zero rate) |

Put-call parity: 9.4366 − 6.4366 = 100 − 100 × 0.97 = 3.00.

## Notes

- Returns #NUM! if S, K, sigma or the time to expiry is not positive.
- With a curve, only the discount factor to expiry matters, so the result equals BlackScholes at the zero rate for that expiry.
- Returns #REF! if the handle is not a curve. This happens when the cell is empty, holds an error, or the curve no longer exists after Excel was restarted. Press Ctrl+Alt+F9 to rebuild all curves.

## See also

[BlackScholes](blackscholes.md) · [NTU.Curve](ntu-curve.md)

[All functions](../index.md) · [Conventions](../conventions.md)
