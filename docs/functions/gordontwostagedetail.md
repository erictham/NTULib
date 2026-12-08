---
title: GordonTwoStageDetail
---

# GordonTwoStageDetail

The components of the two-stage dividend discount value: PV of stage-1 dividends, terminal value, and their shares.

## Syntax

```
=GordonTwoStageDetail(D0, Growth1, Growth2, Rate, Years1, Part)
```

| Argument | Description |
|---|---|
| `D0` | Dividend just paid (at time 0). |
| `Growth1` | Dividend growth rate during stage 1. |
| `Growth2` | Dividend growth rate forever after stage 1. Must be below Rate. |
| `Rate` | Required return (cost of equity). |
| `Years1` | Length of stage 1 in years (0 to 1000). |
| `Part` | Which component to return: 1 to 5, see below. |

## Returns

| Part | Returns |
|---|---|
| 1 | Present value of the stage-1 dividends |
| 2 | Present value of the terminal value |
| 3 | Terminal value P_N at the end of stage 1 (not discounted) |
| 4 | Total value, the same as GordonTwoStage |
| 5 | Share of the total value that comes from the terminal value (Part 2 ÷ Part 4) |

## Example

D0 = $2, 10% growth for 5 years, then 4% forever, required return 12%:

| Formula | Result |
|---|---|
| `=GordonTwoStageDetail(2,10%,4%,12%,5,1)` | **9.4769** |
| `=GordonTwoStageDetail(2,10%,4%,12%,5,2)` | **23.7600** |
| `=GordonTwoStageDetail(2,10%,4%,12%,5,3)` | **41.8733** |
| `=GordonTwoStageDetail(2,10%,4%,12%,5,4)` | **33.2369** |
| `=GordonTwoStageDetail(2,10%,4%,12%,5,5)` | **71.5%** |

Over 70% of the value sits in the terminal value, so the estimate depends heavily on the long-run growth assumption.

## Notes

- Returns #NUM! if Rate is not above the perpetual growth rate, if any rate is −100% or below, or if the dividend is negative.
- Returns #NUM! if Part is not 1 to 5.

## See also

[GordonTwoStage](gordontwostage.md) · [GordonGrowth](gordongrowth.md)

[All functions](../index.md) · [Conventions](../conventions.md)
