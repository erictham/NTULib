---
title: BinomialCRR
---

# BinomialCRR

Price of a European or American call or put on a Cox-Ross-Rubinstein binomial tree.

## Syntax

```
=BinomialCRR(Spot, Strike, Years, Rate, Vol, Steps, IsCall, IsAmerican)
```

| Argument | Description |
|---|---|
| `Spot` | Current price of the underlying, S > 0. |
| `Strike` | Strike price, K > 0. |
| `Years` | Time to expiry in years, e.g. 0.5 for six months. |
| `Rate` | Continuously compounded risk-free rate as a decimal, e.g. 0.05 for 5%. |
| `Vol` | Annual volatility as a decimal, e.g. 0.2 for 20%. Must be > 0. |
| `Steps` | Number of time steps in the tree, 1 to 100,000. Rounded to a whole number. |
| `IsCall` | 1 for a call, 0 for a put. |
| `IsAmerican` | 1 for American exercise (early exercise checked at every node), 0 for European. |

## Returns

The option price.

## Method

```
dt   = T / Steps
u    = e^(σ √dt),   d = 1 / u
p    = (e^(r dt) − d) / (u − d)          risk-neutral probability of an up move

At expiry:   value = payoff at each final node
Step back:   value = e^(−r dt) [ p × value_up + (1 − p) × value_down ]
American:    value = max(value, payoff from exercising now)
```

## Example

Five-step American put (the standard textbook example in Hull):

| Formula | Result |
|---|---|
| `=BinomialCRR(50,50,5/12,0.1,0.4,5,0,1)` | **4.4885** (American) |
| `=BinomialCRR(50,50,5/12,0.1,0.4,5,0,0)` | **4.3190** (European) |
| `=BinomialCRR(50,50,5/12,0.1,0.4,500,0,1)` | **4.2830** (500 steps) |

The difference between the first two, 0.17, is the value of being able to exercise early.

Convergence to Black-Scholes for a European option:

| Formula | Result |
|---|---|
| `=BinomialCRR(42,40,0.5,0.1,0.2,500,1,0)` | **4.7593** |
| `=BlackScholes(42,40,0.5,0.1,0.2,1)` | **4.7594** |

## Notes

- At or past expiry (Years ≤ 0) it returns the payoff.
- Returns 0 on bad inputs (Spot, Strike or Vol not positive, or Steps outside 1 to 100,000), or if the risk-neutral probability p falls outside (0, 1). If that happens, use more steps.
- Prices oscillate as Steps increases. Averaging two consecutive step counts (e.g. 500 and 501) gives a smoother answer.
- An American call on a non-dividend-paying stock is worth the same as the European call, because early exercise is never optimal.
- Thousands of steps are fast. For a sheet with many options, a few hundred steps is usually accurate to about a cent.

## See also

[BlackScholes](blackscholes.md)

[All functions](../index.md) · [Conventions](../conventions.md)
