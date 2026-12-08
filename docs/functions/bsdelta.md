---
title: BSDelta
---

# BSDelta

Black-Scholes delta: change in option price per 1.00 change in the spot price.

## Syntax

```
=BSDelta(Spot, Strike, Years, Rate, Vol, IsCall)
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

Delta, between 0 and 1 for a call and between −1 and 0 for a put.

## Method

```
d1 = [ ln(S/K) + (r + σ²/2) T ] / (σ √T)
d2 = d1 − σ √T

Call delta = N(d1)
Put delta  = N(d1) − 1
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%, Vol 20%:

| Formula | Result |
|---|---|
| `=BSDelta(42,40,0.5,0.1,0.2,1)` | **0.7791** |
| `=BSDelta(42,40,0.5,0.1,0.2,0)` | **−0.2209** |

A call delta of 0.78 means the call gains about $0.78 for a $1 rise in the stock, and that about 0.78 shares hedge one call.

## Notes

- Returns 0 if Spot, Strike, Years or Vol is not positive. A 0 here means an input needs checking, not that the value is zero. This includes Years = 0.

## See also

[BSGamma](bsgamma.md) · [BlackScholes](blackscholes.md)

[All functions](../index.md) · [Conventions](../conventions.md)
