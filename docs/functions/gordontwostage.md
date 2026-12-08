---
title: GordonTwoStage
---

# GordonTwoStage

Value per share from a two-stage dividend discount model: one growth rate for a number of years, then a lower growth rate forever.

## Syntax

```
=GordonTwoStage(D0, Growth1, Growth2, Rate, Years1)
```

| Argument | Description |
|---|---|
| `D0` | Dividend just paid (at time 0). |
| `Growth1` | Dividend growth rate during stage 1, as a decimal. Can be above Rate. |
| `Growth2` | Dividend growth rate forever after stage 1, as a decimal. Must be below Rate. |
| `Rate` | Required return (cost of equity) as a decimal. |
| `Years1` | Length of stage 1 in years, rounded to a whole number from 0 to 1000. |

## Returns

Value per share today.

## Method

```
D_t  = D0 (1 + g1)^t                       for t = 1 … N
P_N  = D_N (1 + g2) / (r − g2)             terminal value at the end of stage 1

V0   = Σ D_t / (1 + r)^t  +  P_N / (1 + r)^N
       t=1…N
```

## Example

D0 = $2, 10% growth for 5 years, then 4% forever, required return 12%:

| Formula | Result |
|---|---|
| `=GordonTwoStage(2,10%,4%,12%,5)` | **33.2369** |

Made up of 9.4769 from the stage-1 dividends and 23.7600 from the terminal value. See [GordonTwoStageDetail](gordontwostagedetail.md).

Check: with equal growth rates the model collapses to single-stage Gordon, so
`=GordonTwoStage(2,4%,4%,12%,5)` = `=GordonGrowth(2,4%,12%)` = **26.00**.

## Notes

- Returns #NUM! if Rate is not above the perpetual growth rate, if any rate is −100% or below, or if the dividend is negative.
- Years1 = 0 gives the single-stage value with Growth2.

## See also

[GordonTwoStageDetail](gordontwostagedetail.md) · [GordonGrowth](gordongrowth.md)

[All functions](../index.md) · [Conventions](../conventions.md)
