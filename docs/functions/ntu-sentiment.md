---
title: NTU_SENTIMENT
---

# NTU_SENTIMENT

Sentiment score of a text from −1 (most negative) to +1 (most positive), using the built-in
word list with negation, intensifiers and "but" taken into account.

## Syntax

```
=NTU_SENTIMENT(text, [custom_lexicon])
```

| Argument | Description |
|---|---|
| `text` | Text to score. A single cell, or a range: a range returns a range of the same shape. |
| `custom_lexicon` | Optional. Two-column range: word or phrase \| valence. Overrides the [built-in list](../sentiment-lexicon.md) entry by entry and adds new ones. A valence of 0 switches a word off. Rows whose second column is not a number, such as a header row, are skipped. |

## Returns

The compound score, between −1 and +1. 0 means no scored words were found, or their scores
cancelled out.

## Method

```
For each scored word or phrase w with valence v(w):
    + 0.293 to |v| for each intensifier in the 3 words before (− for a dampener),
      shrinking 5% per word of distance
    × −0.74 if a negator is in the 3 words before
    × 0.5 if before "but / however / although / though / yet", × 1.5 if after

x = Σ adjusted valences  (+ 0.292 per "!", up to 4, in the direction of x)

score = x / √(x² + 15)
```

See [How the scorer works](../sentiment.md#word-list-scorer) for the full rules.

## Example

| Formula | Result |
|---|---|
| `=NTU_SENTIMENT("Results were strong.")` | **0.5106** |
| `=NTU_SENTIMENT("Results were very strong.")` | **0.5563** |
| `=NTU_SENTIMENT("Profit was not strong this quarter.")` | **−0.2028** |
| `=NTU_SENTIMENT("Revenue beat estimates and margins improved.")` | **0.7430** |
| `=NTU_SENTIMENT("Shares plunged after the firm missed expectations.")` | **−0.7906** |
| `=NTU_SENTIMENT("The company does not expect a recession.")` | **0.4449** |
| `=NTU_SENTIMENT("The board will meet on Tuesday.")` | **0** (no scored words) |

Check the first one by hand: "strong" has valence 2.3, so 2.3 / √(2.3² + 15) = 0.5106.

**With a custom word list.** With this range in E1:F4:

| | E | F |
|---|---|---|
| 1 | **Term** | **Valence** |
| 2 | risk | 0 |
| 3 | green bond | 1.5 |
| 4 | meet | 0 |

| Formula | Result |
|---|---|
| `=NTU_SENTIMENT("Credit risk was unchanged.")` | **−0.2732** |
| `=NTU_SENTIMENT("Credit risk was unchanged.", E1:F4)` | **0** ("risk" switched off) |
| `=NTU_SENTIMENT("The fund issued a green bond.", E1:F4)` | **0.3612** (new phrase) |

**On a range.** `=NTU_SENTIMENT(A2:A100)` spills one score per headline.

## Notes

- Modifiers only look backwards and stop at punctuation: in "improved sharply", "sharply" has no effect.
- Phrases are matched before single words, so "missed expectations" scores −2.4 rather than −1.6 for "missed" alone.
- A cell holding an error returns the same error in that position. Other cells, numbers included, are scored as text.
- Returns #VALUE! if `custom_lexicon` has fewer than two columns.

## See also

[NTU_SENTIMENT_LABEL](ntu-sentiment-label.md) · [NTU_SENTIMENT_DETAIL](ntu-sentiment-detail.md) · [Built-in word list](../sentiment-lexicon.md) · [NTU_NB_TRAIN](ntu-nb-train.md)

[All functions](../index.md) · [Text sentiment](../sentiment.md) · [Conventions](../conventions.md)
