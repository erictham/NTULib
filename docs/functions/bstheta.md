---
title: BSTheta
---

# BSTheta

Black-Scholes theta: change in option price per year as time passes, with everything else unchanged.

## Syntax

```
=BSTheta(Spot, Strike, Years, Rate, Vol, IsCall)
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

Theta per year, usually negative. **Divide by 365** for theta per calendar day (or by 252 per trading day).

## Method

```
d1 = [ ln(S/K) + (r + σ²/2) T ] / (σ √T)
d2 = d1 − σ √T

Call theta = − S N'(d1) σ / (2√T) − r K e^(−rT) N(d2)
Put theta  = − S N'(d1) σ / (2√T) + r K e^(−rT) N(−d2)
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%, Vol 20%:

| Formula | Result |
|---|---|
| `=BSTheta(42,40,0.5,0.1,0.2,1)` | **−4.5591** per year |
| `=BSTheta(42,40,0.5,0.1,0.2,1)/365` | **−0.01249** per day |
| `=BSTheta(42,40,0.5,0.1,0.2,0)` | **−0.7542** per year |

The call loses about 1.2 cents of value a day from time decay.

## Notes

- Returns 0 if Spot, Strike, Years or Vol is not positive. A 0 here means an input needs checking, not that the value is zero.

## See also

[BSDelta](bsdelta.md) · [BSRho](bsrho.md)

[All functions](../index.md) · [Conventions](../conventions.md)
