---
title: NTU_KMEANS_CENTERS
---

# NTU_KMEANS_CENTERS

k-means clustering: the size and centre of each cluster.

## Syntax

```
=NTU_KMEANS_CENTERS(data, k, [standardize], [starts], [seed])
```

| Argument | Description |
|---|---|
| `data` | Range of numbers: one row per observation, one column per feature. TRUE/FALSE count as 1/0. |
| `k` | Number of clusters. |
| `standardize` | Optional. TRUE rescales each column to mean 0 and standard deviation 1 first. Default FALSE. Use TRUE when columns are in different units, or the column with the largest numbers dominates the distances. |
| `starts` | Optional. Number of random starts; the one with the smallest within-cluster sum of squares is kept. Default 10. |
| `seed` | Optional. Random seed. Default 1. The same seed gives the same clusters every time. |

## Returns

A table with a header row: cluster, rows, then the mean of each column. Centres are in the units of your data, even with `standardize` = TRUE.

## Method

As for [NTU_KMEANS](ntu-kmeans.md).

## Example

The examples use ten invented firms:

| | A | B | C | D |
|---|---|---|---|---|
| 1 | **Firm** | **Leverage** | **Coverage** | **Distress** |
| 2 | 1 | 0.20 | 9 | 0 |
| 3 | 2 | 0.30 | 7 | 0 |
| 4 | 3 | 0.35 | 8 | 0 |
| 5 | 4 | 0.40 | 5 | 0 |
| 6 | 5 | 0.45 | 3 | 1 |
| 7 | 6 | 0.55 | 4 | 0 |
| 8 | 7 | 0.60 | 2 | 1 |
| 9 | 8 | 0.70 | 2.5 | 1 |
| 10 | 9 | 0.75 | 1 | 1 |
| 11 | 10 | 0.85 | 0.5 | 1 |

| Formula | Result |
|---|---|
| `=NTU_KMEANS_CENTERS(B2:C11, 2, TRUE)` | **cluster 1: 4 rows, 0.3125, 7.25; cluster 2: 6 rows, 0.65, 2.1667** |

## Notes

- Blank rows give blank results; rows with a missing or non-numeric value give **#VALUE!** and are left out of the clustering.
- Clusters are numbered in the order they first appear in the data. The numbers carry no ranking.

## See also

[NTU_KMEANS](ntu-kmeans.md) · [NTU_DBSCAN](ntu-dbscan.md)

[All functions](../index.md) · [Conventions](../conventions.md)
