---
title: BSGamma
---

# BSGamma

Black-Scholes gamma: change in delta per 1.00 change in the spot price. The same for calls and puts.

## Syntax

```
=BSGamma(Spot, Strike, Years, Rate, Vol)
```

| Argument | Description |
|---|---|
| `Spot` | Current price of the underlying, S > 0. |
| `Strike` | Strike price, K > 0. |
| `Years` | Time to expiry in years, e.g. 0.5 for six months. |
| `Rate` | Continuously compounded risk-free rate as a decimal, e.g. 0.05 for 5%. |
| `Vol` | Annual volatility as a decimal, e.g. 0.2 for 20%. Must be > 0. |

## Returns

Gamma, always ≥ 0.

## Method

```
d1 = [ ln(S/K) + (r + σ²/2) T ] / (σ √T)
d2 = d1 − σ √T

Gamma = N'(d1) / (S σ √T)        where N'(x) = e^(−x²/2) / √(2π)
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%, Vol 20%:

| Formula | Result |
|---|---|
| `=BSGamma(42,40,0.5,0.1,0.2)` | **0.04996** |

If the stock rises by $1, the delta rises by about 0.05, from 0.779 to about 0.829.

## Notes

- There is no IsCall argument, because call and put gamma are equal.
- Returns 0 if Spot, Strike, Years or Vol is not positive. A 0 here means an input needs checking, not that the value is zero.

## See also

[BSDelta](bsdelta.md) · [BSVega](bsvega.md)

[All functions](../index.md) · [Conventions](../conventions.md)
