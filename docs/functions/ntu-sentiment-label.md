---
title: NTU_SENTIMENT_LABEL
---

# NTU_SENTIMENT_LABEL

Positive, Negative or Neutral for a text, from its [NTU_SENTIMENT](ntu-sentiment.md) score.

## Syntax

```
=NTU_SENTIMENT_LABEL(text, [threshold], [custom_lexicon])
```

| Argument | Description |
|---|---|
| `text` | Text to classify. A single cell, or a range: a range returns a range of the same shape. |
| `threshold` | Optional. Half-width of the Neutral band. Default 0.05. |
| `custom_lexicon` | Optional. Two-column range: word or phrase \| valence, as in [NTU_SENTIMENT](ntu-sentiment.md). |

## Returns

The text `Positive`, `Negative` or `Neutral`.

## Method

```
score ≥ threshold     →  Positive
score ≤ −threshold    →  Negative
otherwise             →  Neutral
```

## Example

| Formula | Result |
|---|---|
| `=NTU_SENTIMENT_LABEL("Shares rallied on strong earnings")` | **Positive** (score 0.7351) |
| `=NTU_SENTIMENT_LABEL("Greenwashing concerns weigh on the fund.")` | **Negative** (score −0.6808) |
| `=NTU_SENTIMENT_LABEL("The board will meet on Tuesday.")` | **Neutral** (score 0) |
| `=NTU_SENTIMENT_LABEL("Profit was not strong this quarter.")` | **Negative** (score −0.2028) |
| `=NTU_SENTIMENT_LABEL("Profit was not strong this quarter.", 0.25)` | **Neutral** (wider band) |

To count the positive headlines in a column: `=SUM(--(NTU_SENTIMENT_LABEL(A2:A100)="Positive"))`.

## Notes

- A wider threshold sends more mildly worded text to Neutral. 0.05 is the usual cut-off for VADER-style scores.
- Returns #VALUE! if `threshold` is not a number.

## See also

[NTU_SENTIMENT](ntu-sentiment.md) · [NTU_SENTIMENT_DETAIL](ntu-sentiment-detail.md) · [NTU_NB_PREDICT](ntu-nb-predict.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
