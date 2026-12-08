---
title: BSRho
---

# BSRho

Black-Scholes rho: change in option price per 1.00 (100 percentage points) change in the interest rate.

## Syntax

```
=BSRho(Spot, Strike, Years, Rate, Vol, IsCall)
```

| Argument | Description |
|---|---|
| `Spot` | Current price of the underlying, S > 0. |
| `Strike` | Strike price, K > 0. |
| `Years` | Time to expiry in years, e.g. 0.5 for six months. |
| `Rate` | Continuously compounded risk-free rate as a decimal, e.g. 0.05 for 5%. |
| `Vol` | Annual volatility as a decimal, e.g. 0.2 for 20%. Must be > 0. |
| `IsCall` | 1 for a call, 0 for a put. |

## Returns

Rho per 1.00 change in the rate. **Divide by 100** for the change per 1% move.

## Method

```
d1 = [ ln(S/K) + (r + σ²/2) T ] / (σ √T)
d2 = d1 − σ √T

Call rho = K T e^(−rT) N(d2)
Put rho  = − K T e^(−rT) N(−d2)
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%, Vol 20%:

| Formula | Result |
|---|---|
| `=BSRho(42,40,0.5,0.1,0.2,1)` | **13.9820** |
| `=BSRho(42,40,0.5,0.1,0.2,1)/100` | **0.1398** per 1% |
| `=BSRho(42,40,0.5,0.1,0.2,0)` | **−5.0425** |

If the rate rises from 10% to 11%, the call is worth about $0.14 more.

## Notes

- Returns 0 if Spot, Strike, Years or Vol is not positive. A 0 here means an input needs checking, not that the value is zero.

## See also

[BSTheta](bstheta.md) · [BlackScholes](blackscholes.md)

[All functions](../index.md) · [Conventions](../conventions.md)
