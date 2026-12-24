---
title: NTU_DBSCAN
---

# NTU_DBSCAN

DBSCAN clustering: groups rows that are densely packed and marks isolated rows as noise.

## Syntax

```
=NTU_DBSCAN(data, eps, [min_points], [standardize])
```

| Argument | Description |
|---|---|
| `data` | Range of numbers: one row per observation, one column per feature. TRUE/FALSE count as 1/0. |
| `eps` | Neighbourhood radius, > 0, in the units of the data, or in standard deviations if `standardize` is TRUE. |
| `min_points` | Optional. Rows within `eps`, counting the row itself, that make it a core point. Default 5. |
| `standardize` | Optional. TRUE rescales each column to mean 0 and standard deviation 1 first. Default FALSE. Use TRUE when columns are in different units, or the column with the largest numbers dominates the distances. |

## Returns

One number per row: the cluster, or **0** for noise. A range spills.

## Method

A core point has at least `min_points` rows within `eps`. Core points within `eps` of each other share a
cluster, and rows within `eps` of a core point join it. Everything else is noise. You do not choose the
number of clusters.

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
| `=NTU_DBSCAN(B2:C11, 0.6, 3, TRUE)` | **1 for firms 7–10, 0 (noise) for the rest** |

## Notes

- Blank rows give blank results; rows with a missing or non-numeric value give **#VALUE!** and are left out of the clustering.
- Clusters are numbered in the order they first appear in the data. The numbers carry no ranking.
- Noise is 0 here; scikit-learn uses −1.

## See also

[NTU_KMEANS](ntu-kmeans.md) · [NTU_KMEANS_CENTERS](ntu-kmeans-centers.md)

[All functions](../index.md) · [Conventions](../conventions.md)
