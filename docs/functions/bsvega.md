---
title: BSVega
---

# BSVega

Black-Scholes vega: change in option price per 1.00 (100 percentage points) change in volatility. The same for calls and puts.

## Syntax

```
=BSVega(Spot, Strike, Years, Rate, Vol)
```

| Argument | Description |
|---|---|
| `Spot` | Current price of the underlying, S > 0. |
| `Strike` | Strike price, K > 0. |
| `Years` | Time to expiry in years, e.g. 0.5 for six months. |
| `Rate` | Continuously compounded risk-free rate as a decimal, e.g. 0.05 for 5%. |
| `Vol` | Annual volatility as a decimal, e.g. 0.2 for 20%. Must be > 0. |

## Returns

Vega per 1.00 change in volatility. **Divide by 100** for the change per 1 vol point (1%).

## Method

```
d1 = [ ln(S/K) + (r + σ²/2) T ] / (σ √T)
d2 = d1 − σ √T

Vega = S N'(d1) √T
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%, Vol 20%:

| Formula | Result |
|---|---|
| `=BSVega(42,40,0.5,0.1,0.2)` | **8.8134** |
| `=BSVega(42,40,0.5,0.1,0.2)/100` | **0.0881** per vol point |

If volatility rises from 20% to 21%, the option is worth about $0.088 more.

## Notes

- There is no IsCall argument, because call and put vega are equal.
- Returns 0 if Spot, Strike, Years or Vol is not positive. A 0 here means an input needs checking, not that the value is zero.

## See also

[BSImpliedVol](bsimpliedvol.md) · [BSGamma](bsgamma.md)

[All functions](../index.md) · [Conventions](../conventions.md)
