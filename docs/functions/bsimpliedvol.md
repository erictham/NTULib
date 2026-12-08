---
title: BSImpliedVol
---

# BSImpliedVol

Implied volatility: the volatility that makes the Black-Scholes price equal a given option price.

## Syntax

```
=BSImpliedVol(Price, Spot, Strike, Years, Rate, IsCall)
```

| Argument | Description |
|---|---|
| `Price` | Observed option price. |
| `Spot` | Current price of the underlying, S > 0. |
| `Strike` | Strike price, K > 0. |
| `Years` | Time to expiry in years, e.g. 0.5 for six months. |
| `Rate` | Continuously compounded risk-free rate as a decimal, e.g. 0.05 for 5%. |
| `IsCall` | 1 for a call, 0 for a put. |

## Returns

Implied volatility as a decimal, e.g. 0.2265 for 22.65%.

## Method

```
Solves  BlackScholes(Spot, Strike, Years, Rate, σ, IsCall) = Price  for σ.

Newton's method using vega, falling back to bisection whenever a step
would leave the bracket [0.0001%, 500%]. Stops when the price matches
to within 1e-10.
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%:

| Formula | Result |
|---|---|
| `=BSImpliedVol(4.7594,42,40,0.5,0.1,1)` | **0.2000** (recovers the 20% used above) |
| `=BSImpliedVol(5.00,42,40,0.5,0.1,1)` | **0.2265** |

A call trading at $5.00 implies a volatility of about 22.65%.

## Notes

- Returns 0 if Price is outside the no-arbitrage range, i.e. below the discounted intrinsic value (max(S − Ke^(−rT), 0) for a call) or at or above Spot for a call (Ke^(−rT) for a put), or if any input is not positive.
- Format the cell as a percentage to read it directly as a volatility.

## See also

[BlackScholes](blackscholes.md) · [BSVega](bsvega.md)

[All functions](../index.md) · [Conventions](../conventions.md)
