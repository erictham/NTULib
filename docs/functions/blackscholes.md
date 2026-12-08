---
title: BlackScholes
---

# BlackScholes

Price of a European call or put under Black-Scholes, with no dividends.

## Syntax

```
=BlackScholes(Spot, Strike, Years, Rate, Vol, IsCall)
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

The option price, in the same currency units as Spot and Strike.

## Method

```
d1 = [ ln(S/K) + (r + σ²/2) T ] / (σ √T)
d2 = d1 − σ √T

Call = S N(d1) − K e^(−rT) N(d2)
Put  = K e^(−rT) N(−d2) − S N(−d1)
```

## Example

With Spot 42, Strike 40, Years 0.5, Rate 10%, Vol 20% in B1:B5:

| | A | B |
|---|---|---|
| 1 | Spot | 42 |
| 2 | Strike | 40 |
| 3 | Years | 0.5 |
| 4 | Rate | 10% |
| 5 | Vol | 20% |

| Formula | Result |
|---|---|
| `=BlackScholes(B1,B2,B3,B4,B5,1)` | **4.7594** (call) |
| `=BlackScholes(B1,B2,B3,B4,B5,0)` | **0.8086** (put) |

Check with put-call parity: 4.7594 − 0.8086 = 42 − 40e^(−0.05) = 3.9508.

## Notes

- At or past expiry (Years ≤ 0) it returns the payoff: max(S − K, 0) for a call, max(K − S, 0) for a put.
- Returns 0 if Spot, Strike, Years or Vol is not positive. A 0 here means an input needs checking, not that the value is zero.
- No dividends. For a dividend-paying stock, use Spot minus the present value of dividends as an approximation.

## See also

[BSDelta](bsdelta.md) · [BSImpliedVol](bsimpliedvol.md) · [BinomialCRR](binomialcrr.md) · [NTU.BSCurve](ntu-bscurve.md)

[All functions](../index.md) · [Conventions](../conventions.md)
