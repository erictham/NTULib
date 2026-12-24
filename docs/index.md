---
title: NTUFinLab
---

# NTUFinLab Excel functions

NTUFinLab is an Excel add-in from Nanyang Business School with worksheet functions for
option pricing, option Greeks, yield curves, equity valuation, text sentiment and machine learning. Type the function name
in a cell like any built-in Excel function, or find them under **NTUFinLab Add-In** (sentiment functions:
**NTUFinLab Text**; machine learning functions: **NTUFinLab ML**) in **Formulas → Insert Function**.

Before you start, read the [conventions](conventions.md) for how rates, times and dates are entered.

## Installing

1. Download `NTUFinLab.xll` for your version of Excel: the 64-bit file for 64-bit Excel
   (most installations) or the 32-bit file for 32-bit Excel. To check, go to
   **File → Account → About Excel**.
2. Right-click the downloaded file → **Properties**, tick **Unblock**, then **OK**.
   Excel blocks add-ins downloaded from the internet until you do this.
3. In Excel, go to **File → Options → Add-ins**. At the bottom, choose
   **Manage: Excel Add-ins → Go… → Browse…**, select the `.xll` file and click **OK**.
4. Make sure **NTUFinLab** is ticked. The functions are now available in every workbook.

NTUFinLab runs on Excel for Windows. It does not run on Excel for Mac or Excel on the web.

## Functions

### Option pricing

| Function | What it does |
|---|---|
| [BlackScholes](functions/blackscholes.md) | Price of a European call or put under Black-Scholes, with no dividends. |
| [BSImpliedVol](functions/bsimpliedvol.md) | Implied volatility: the volatility that makes the Black-Scholes price equal a given option price. |
| [BinomialCRR](functions/binomialcrr.md) | Price of a European or American call or put on a Cox-Ross-Rubinstein binomial tree. |

### Option Greeks

| Function | What it does |
|---|---|
| [BSDelta](functions/bsdelta.md) | Black-Scholes delta: change in option price per 1.00 change in the spot price. |
| [BSGamma](functions/bsgamma.md) | Black-Scholes gamma: change in delta per 1.00 change in the spot price. The same for calls and puts. |
| [BSVega](functions/bsvega.md) | Black-Scholes vega: change in option price per 1.00 (100 percentage points) change in volatility. The same for calls and puts. |
| [BSTheta](functions/bstheta.md) | Black-Scholes theta: change in option price per year as time passes, with everything else unchanged. |
| [BSRho](functions/bsrho.md) | Black-Scholes rho: change in option price per 1.00 (100 percentage points) change in the interest rate. |

### Yield curves

| Function | What it does |
|---|---|
| [NTU.Curve](functions/ntu-curve.md) | Builds a discount curve from discount factors and returns a handle that other curve functions use. |
| [NTU.CurveDF](functions/ntu-curvedf.md) | Discount factor(s) from a curve. |
| [NTU.CurveZero](functions/ntu-curvezero.md) | Continuously compounded zero rate(s) from a curve. |
| [NTU.CurveFwd](functions/ntu-curvefwd.md) | Continuously compounded forward rate between two times. |
| [NTU.PV](functions/ntu-pv.md) | Present value of a set of cash flows, discounted off a curve. |
| [NTU.BSCurve](functions/ntu-bscurve.md) | Black-Scholes price of a European call or put, discounting off a yield curve instead of a flat rate. |

### Equity valuation

| Function | What it does |
|---|---|
| [GordonGrowth](functions/gordongrowth.md) | Value per share from the single-stage Gordon growth (constant-growth dividend discount) model. |
| [GordonTwoStage](functions/gordontwostage.md) | Value per share from a two-stage dividend discount model: one growth rate for a number of years, then a lower growth rate forever. |
| [GordonTwoStageDetail](functions/gordontwostagedetail.md) | The components of the two-stage dividend discount value: PV of stage-1 dividends, terminal value, and their shares. |

### Text sentiment

Start with the [Text sentiment guide](sentiment.md), which explains the two approaches and when to use each.

| Function | What it does |
|---|---|
| [NTU_SENTIMENT](functions/ntu-sentiment.md) | Sentiment score of a text from −1 to +1, from a built-in word list with negation and emphasis rules. |
| [NTU_SENTIMENT_LABEL](functions/ntu-sentiment-label.md) | Positive, Negative or Neutral for a text, from its NTU_SENTIMENT score. |
| [NTU_SENTIMENT_DETAIL](functions/ntu-sentiment-detail.md) | The score, positive and negative shares, and number of scored words for a text. |
| [NTU_NB_TRAIN](functions/ntu-nb-train.md) | Trains a Naive Bayes text classifier on labelled examples and returns a handle. |
| [NTU_NB_PREDICT](functions/ntu-nb-predict.md) | The most likely label for a text, from a trained model. |
| [NTU_NB_PROBA](functions/ntu-nb-proba.md) | Probability of one label, or of every label, for a text. |
| [NTU_NB_TOPWORDS](functions/ntu-nb-topwords.md) | The words that point most strongly to a label. |
| [NTU_NB_INFO](functions/ntu-nb-info.md) | Summary of a trained model: training size, settings and labels. |
| [NTU_NB_SAVE](functions/ntu-nb-save.md) | Saves a trained model to a file. |
| [NTU_NB_LOAD](functions/ntu-nb-load.md) | Loads a saved model and returns a handle. |

The scorer's vocabulary is listed on the [built-in word list](sentiment-lexicon.md) page.

### Machine learning

Data goes in with one observation per row and one feature per column.

| Function | What it does |
|---|---|
| [NTU_ADABOOST_TRAIN](functions/ntu-adaboost-train.md) | Trains an AdaBoost classifier, which combines many one-split decision trees (stumps), and returns a handle. |
| [NTU_DTREE_TRAIN](functions/ntu-dtree-train.md) | Trains a decision tree classifier and returns a handle. |
| [NTU_LOGIT_TRAIN](functions/ntu-logit-train.md) | Trains a two-class logistic regression and returns a handle. |
| [NTU_ML_PREDICT](functions/ntu-ml-predict.md) | Predicted label for each row, from a trained model. |
| [NTU_ML_PROBA](functions/ntu-ml-proba.md) | Probability of one label, or of every label, for each row. |
| [NTU_ML_INFO](functions/ntu-ml-info.md) | Summary of a trained model. |
| [NTU_LOGIT_COEF](functions/ntu-logit-coef.md) | Coefficients and odds ratios of a logistic regression. |
| [NTU_DTREE_RULES](functions/ntu-dtree-rules.md) | The splits of a decision tree, as indented text. |
| [NTU_KMEANS](functions/ntu-kmeans.md) | k-means clustering: the cluster of each row. |
| [NTU_KMEANS_CENTERS](functions/ntu-kmeans-centers.md) | k-means clustering: the size and centre of each cluster. |
| [NTU_DBSCAN](functions/ntu-dbscan.md) | DBSCAN clustering: groups rows that are densely packed and marks isolated rows as noise. |
