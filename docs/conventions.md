---
title: Conventions
---

# Conventions

These rules apply to all NTUFinLab functions unless a function's page says otherwise.

## Rates and percentages

- Enter rates, volatilities and growth rates as **decimals**: 0.05 or 5% for 5%.
  Typing `5` means 500%.
- **Option and yield-curve functions** use **continuously compounded** rates.
  To convert an annually compounded rate R: `=LN(1+R)`. To convert back: `=EXP(r)-1`.
- **Dividend discount functions** (GordonGrowth, GordonTwoStage) use **annually compounded** rates,
  as in standard equity valuation.

## Time and dates

- Option functions take time to expiry in **years**: 0.5 for six months, 30/365 for 30 days.
- Yield-curve functions accept either a **year fraction** or an **Excel date**.
  Any value above 1000 is treated as a date. Year fractions are measured from the curve's
  valuation date on an **ACT/365F** basis: (date − today) / 365.

## Greeks units

The Greeks are returned in raw units. Scale them yourself:

| Function | Returned per | For the usual market quote |
|---|---|---|
| [BSDelta](functions/bsdelta.md) | 1.00 change in spot | as is |
| [BSGamma](functions/bsgamma.md) | 1.00 change in spot | as is |
| [BSVega](functions/bsvega.md) | 1.00 change in volatility | divide by 100 for per vol point |
| [BSTheta](functions/bstheta.md) | year | divide by 365 for per day |
| [BSRho](functions/bsrho.md) | 1.00 change in rate | divide by 100 for per 1% |

## When something is wrong

Different groups of functions signal bad inputs in different ways:

| Functions | Bad input gives |
|---|---|
| BlackScholes, the BS Greeks, BSImpliedVol, BinomialCRR | **0**. Check your inputs if you see an unexpected zero. |
| NTU.Curve | Text starting with **#Error:** explaining the problem |
| NTU.CurveDF, CurveZero, CurveFwd, PV, BSCurve | **#REF!** for a missing or invalid curve; **#NUM!** or **#VALUE!** for other inputs |
| GordonGrowth, GordonTwoStage, GordonTwoStageDetail | **#NUM!** |
| NTU_SENTIMENT, NTU_SENTIMENT_LABEL, NTU_SENTIMENT_DETAIL | **#VALUE!** for a bad threshold or custom word list; an error in a text cell is passed through |
| NTU_NB_TRAIN, NTU_NB_SAVE, NTU_NB_LOAD | Text starting with **Error:** explaining the problem |
| NTU_NB_PREDICT, PROBA, TOPWORDS, INFO | **#N/A** for a missing or invalid model; **#VALUE!** or **#NUM!** for other inputs |
| NTU_ADABOOST_TRAIN, NTU_DTREE_TRAIN, NTU_LOGIT_TRAIN, NTU_KMEANS, NTU_KMEANS_CENTERS, NTU_DBSCAN | Text starting with **Error:** explaining the problem |
| NTU_ML_PREDICT, NTU_ML_PROBA, NTU_ML_INFO, NTU_LOGIT_COEF, NTU_DTREE_RULES | **#N/A** for a missing or invalid model; **#VALUE!** or **Error:** text for other inputs |

## Curve handles

[NTU.Curve](functions/ntu-curve.md) returns a handle such as `YC:00000001` rather than a number.
Other curve functions take the cell holding the handle as their `curve` argument.
Handles last only while Excel is open: after reopening a workbook, press **Ctrl+Alt+F9**
to rebuild every curve.

## Model handles

[NTU_NB_TRAIN](functions/ntu-nb-train.md) and [NTU_NB_LOAD](functions/ntu-nb-load.md) return a handle such as
`headlines::1`: the model name, then a version that goes up each time the model changes. Other NTU_NB
functions take the cell holding the handle as their `model` argument. Trained models last only while Excel
is open; save them with [NTU_NB_SAVE](functions/ntu-nb-save.md) and load them with NTU_NB_LOAD, which
reloads by itself when the workbook is reopened.

The machine learning _TRAIN functions return the same kind of handle. Those models cannot be saved to a
file: after reopening a workbook, press **Ctrl+Alt+F9** to retrain them.

## Text and ranges

Sentiment functions accept a single cell or a range of text. A range returns results of the same shape,
which spill in Excel 365. Text is matched case-insensitively; Naive Bayes labels are matched exactly.

[All functions](index.md)
