---
title: NTUFinLab
---

# NTUFinLab Excel functions

NTUFinLab is an Excel add-in from Nanyang Business School with worksheet functions for
option pricing, option Greeks, yield curves and equity valuation. Type the function name
in a cell like any built-in Excel function, or find them under **NTUFinLab Add-In** in
**Formulas → Insert Function**.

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
