---
title: GordonGrowth
---

# GordonGrowth

Value per share from the single-stage Gordon growth (constant-growth dividend discount) model.

## Syntax

```
=GordonGrowth(D0, Growth, Rate)
```

| Argument | Description |
|---|---|
| `D0` | Dividend just paid (at time 0). The first dividend valued is D1 = D0 × (1 + Growth). |
| `Growth` | Constant dividend growth rate forever, as a decimal. |
| `Rate` | Required return (cost of equity) as a decimal. Must be above Growth. |

## Returns

Value per share today.

## Method

```
V0 = D0 (1 + g) / (r − g) = D1 / (r − g)
```

## Example

| Formula | Result |
|---|---|
| `=GordonGrowth(2,4%,12%)` | **26.00** |
| `=GordonGrowth(2,5%,10%)` | **42.00** |

A $2 dividend growing 4% a year, at a 12% required return, is worth 2.08 / 0.08 = $26.

## Notes

- Returns #NUM! if Rate is not above the perpetual growth rate, if any rate is −100% or below, or if the dividend is negative.
- The value is very sensitive to r − g. Raising growth from 4% to 5% at a 10% required return moves the value from $34.67 to $42.
- If you have next year's dividend D1 instead, pass D1 / (1 + Growth) as D0.

## See also

[GordonTwoStage](gordontwostage.md)

[All functions](../index.md) · [Conventions](../conventions.md)
