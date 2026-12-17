---
title: NTU_SENTIMENT_DETAIL
---

# NTU_SENTIMENT_DETAIL

The pieces behind a sentiment score: the score itself, how much of the sentiment was positive and
negative, and how many scored words were found.

## Syntax

```
=NTU_SENTIMENT_DETAIL(text, [custom_lexicon])
```

| Argument | Description |
|---|---|
| `text` | Text to analyse. A single cell, or a range of texts. |
| `custom_lexicon` | Optional. Two-column range: word or phrase \| valence, as in [NTU_SENTIMENT](ntu-sentiment.md). |

## Returns

One row of four values per text, spilling to the right (and down for a range):

| Column | Value |
|---|---|
| 1 | Compound score, −1 to +1: the same as [NTU_SENTIMENT](ntu-sentiment.md) |
| 2 | Positive share: positive scores ÷ total size of all scores, 0 to 1 |
| 3 | Negative share: negative scores ÷ total size of all scores, 0 to 1 |
| 4 | Number of scored words and phrases found |

A range of texts in several columns is read row by row and returns one row per text.

## Method

```
pos = Σ adjusted valences > 0          neg = Σ |adjusted valences < 0|
positive share = pos / (pos + neg)     negative share = neg / (pos + neg)
```

Both shares are 0 when no scored words were found.

## Example

```
=NTU_SENTIMENT_DETAIL("Margins were slightly weaker, but cash flow improved sharply!")
```

| Compound | Positive share | Negative share | Hits |
|---|---|---|---|
| **0.5087** | **0.7695** | **0.2305** | **2** |

How it is built:

| Word | Valence | Adjustment | Adjusted |
|---|---|---|---|
| weaker | −2.0 | "slightly" before it: −2.0 + 0.293 = −1.707; before "but": × 0.5 | −0.8535 |
| improved | +1.9 | after "but": × 1.5 ("sharply" comes after, so it has no effect) | +2.8500 |

Sum = 1.9965, plus 0.292 for the "!" = 2.2885. Score = 2.2885 / √(2.2885² + 15) = 0.5087.
Positive share = 2.85 / (2.85 + 0.8535) = 0.7695.

A text with mixed sentiment can have a near-zero score but high positive *and* negative shares,
while a neutral text has a zero score and zero hits. Column 4 tells the two apart.

## See also

[NTU_SENTIMENT](ntu-sentiment.md) · [NTU_SENTIMENT_LABEL](ntu-sentiment-label.md) · [Built-in word list](../sentiment-lexicon.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
