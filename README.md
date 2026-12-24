# NTUFinLab Excel Add-in

NTUFinLab is an Excel add-in (XLL) written in C and C++ with the Microsoft Excel
XLL SDK. It adds worksheet functions for option pricing, option Greeks, yield curves, equity
valuation, text sentiment and machine learning, for teaching derivatives and financial modelling at Nanyang Business School, NTU.

**Function documentation:** https://erictham.github.io/NTULib/
(source in [`docs/`](docs/))

## Functions

| Group | Functions |
|---|---|
| Option pricing | `BlackScholes`, `BSImpliedVol`, `BinomialCRR` (European and American, CRR tree) |
| Option Greeks | `BSDelta`, `BSGamma`, `BSVega`, `BSTheta`, `BSRho` |
| Yield curves | `NTU.Curve`, `NTU.CurveDF`, `NTU.CurveZero`, `NTU.CurveFwd`, `NTU.PV`, `NTU.BSCurve` |
| Equity valuation | `GordonGrowth`, `GordonTwoStage`, `GordonTwoStageDetail` |
| Text sentiment | `NTU_SENTIMENT`, `NTU_SENTIMENT_LABEL`, `NTU_SENTIMENT_DETAIL` (word list); `NTU_NB_TRAIN`, `NTU_NB_PREDICT`, `NTU_NB_PROBA`, `NTU_NB_TOPWORDS`, `NTU_NB_INFO`, `NTU_NB_SAVE`, `NTU_NB_LOAD` (Naive Bayes) |
| Machine learning | `NTU_ADABOOST_TRAIN`, `NTU_DTREE_TRAIN`, `NTU_LOGIT_TRAIN`, `NTU_ML_PREDICT`, `NTU_ML_PROBA`, `NTU_ML_INFO`, `NTU_LOGIT_COEF`, `NTU_DTREE_RULES` (classifiers); `NTU_KMEANS`, `NTU_KMEANS_CENTERS`, `NTU_DBSCAN` (clustering) |

Example:

```
=BlackScholes(42, 40, 0.5, 10%, 20%, 1)        -> 4.7594
=BinomialCRR(50, 50, 5/12, 10%, 40%, 5, 0, 1)  -> 4.4885   (American put)
=GordonTwoStage(2, 10%, 4%, 12%, 5)            -> 33.2369
=NTU_SENTIMENT("Results were very strong.")    -> 0.5563
```

See the [documentation](docs/index.md) for every function's arguments, method, worked examples
and error behaviour, and the [conventions](docs/conventions.md) for how rates, times and dates are entered.

## Installing the add-in (users)

1. Get `NTULIB.xll` built for your Excel: 64-bit for 64-bit Excel (most installations), 32-bit
   for 32-bit Excel. Check under **File → Account → About Excel**.
2. If you downloaded it, right-click the file → **Properties** → tick **Unblock** → **OK**.
3. In Excel: **File → Options → Add-ins → Manage: Excel Add-ins → Go… → Browse…**, select the
   `.xll` and make sure it is ticked.

Windows only. XLL add-ins do not run on Excel for Mac or Excel on the web.

## Repository layout

```
NTULIB/
├── docs/                    GitHub Pages documentation site
│   ├── index.md
│   ├── conventions.md
│   └── functions/           one page per function
├── NTULIB.C                 add-in entry points and the worksheet function table
├── NTULIB.H
├── NTULIB.DEF               exported functions (used by 32-bit builds)
├── NTULIB.RC                resources
├── vanillaPrice.cpp         Black-Scholes, Greeks, implied volatility, CRR binomial tree
├── YieldCurve.cpp / .H      yield curve object and the NTU.Curve* functions
├── ObjectStore.H            handle-based object store (YC:00000001 handles)
├── gordonModel.cpp          Gordon growth / dividend discount models
├── sentiment_core.cpp / .hpp   text sentiment: word-list scorer, Naive Bayes, model files (pure C++17)
├── xll_sentiment.cpp        NTU_SENTIMENT* and NTU_NB_* worksheet functions and their registration
├── ntu_sentiment_xll.h      C declarations of ntu_sentiment_register / ntu_sentiment_shutdown
├── ml_core.cpp / .hpp       machine learning on mlpack: classifiers, k-means, DBSCAN (no Excel code)
├── xll_ml.cpp               machine learning worksheet functions and their registration
├── ntu_ml_xll.h             C declarations of ntu_ml_register / ntu_ml_shutdown
├── third_party/             header-only libraries used by ml_core.cpp, with their licences:
│                            mlpack 4.8.0, Armadillo 15.8.1, ensmallen 3.10.0, cereal 1.3.2
├── MAKEFILE                 nmake build
└── NTULIB.vcxproj           Visual Studio project
```

## Building

### Prerequisites

- **Visual Studio 2026** (Community is fine) with the **Desktop development with C++** workload.
- The **Microsoft Excel XLL SDK** (Excel 2013 or later). It is not included in this repository.

The MAKEFILE expects the SDK two folders above the project (`SDKDIR = ..\..`), with this layout:

```
<SDK root>/
├── include/            xlcall.h
├── src/
├── samples/frmwrk/     framewrk.h
├── lib/                Frmwrk32.lib, XLCALL32.LIB   (32-bit)
│   └── x64/            Frmwrk32.lib, XLCALL32.LIB   (64-bit)
└── <folder>/NTULIB/    this repository
```

If your SDK is somewhere else, change `SDKDIR` in the MAKEFILE.

### Build in Visual Studio

Open `NTULIB.vcxproj`, choose the configuration (Debug/Release) and platform (x64 for 64-bit
Excel), then **Build → Rebuild**.

### Build from the command line

Open **x64 Native Tools Command Prompt for VS** (or the x86 one for 32-bit Excel), go to the
repository folder and run:

```
nmake /f MAKEFILE                 Debug build
nmake /f MAKEFILE TYPE=RELEASE    Release build
nmake /f MAKEFILE clean           remove build output
```

The add-in is written to `x64\DEBUG\NTULIB.xll` (64-bit) or `DEBUG\NTULIB.xll` (32-bit), with
`RELEASE` in place of `DEBUG` for release builds.

The build treats warnings as errors (`/WX`), so a new warning stops the build. `ml_core.cpp` is the
exception: it has its own rule in the MAKEFILE because it includes mlpack. It takes much longer to compile
than the other files, but is only recompiled when it changes.

## Adding a worksheet function

1. **Write the function** in a `.cpp` file, following the existing pattern:
   ```cpp
   extern "C" __declspec(dllexport) double WINAPI MyFunc(double a, double b) { ... }
   ```
   For a new file, add its `.obj` to `NTULIB_OBJ` in the MAKEFILE and add the file to the project.
2. **Register it** by adding a row to `g_rgWorksheetFuncs` in `NTULIB.C`. The table sizes itself,
   so nothing else needs changing there:
   ```c
   { L"MyFunc", L"BBB", L"MyFunc", L"a,b", L"1", L"NTUFinLab Add-In", L"",
     L"https://YOUR-GITHUB-NAME.github.io/YOUR-REPO/functions/myfunc.html!0",
     L"What it does.", L"Help for a", L"Help for b" },
   ```
   The type string starts with the return type, then one letter per argument
   (`B` = double, `J` = int, `Q` = Excel value or range).
3. **Export it** by adding the name under `EXPORTS` in `NTULIB.DEF`. 32-bit builds need this.
4. **Document it** by adding `docs/functions/myfunc.md` and a row in `docs/index.md`.

Do not register functions as thread-safe (`$` in the type string): the object store and return
buffers are shared. The sentiment functions are the exception, and so are the machine learning functions: they keep their own mutex-protected
model registry and thread-local return buffers, so they are registered with `$`. They are registered
from their own tables in `xll_sentiment.cpp` and `xll_ml.cpp` by `ntu_sentiment_register` and
`ntu_ml_register`, called from `xlAutoOpen`,
and are compiled as C++17 (`/std:c++17`).

## Documentation site

The `docs/` folder is published with GitHub Pages
(**Settings → Pages → Deploy from a branch → main → /docs**). Pages are plain Markdown and the
site rebuilds on every push. Each function's `help_topic` in `NTULIB.C` links to its page, so
**Help on this function** in Excel's Insert Function dialog opens the documentation.

## Disclaimer

For teaching and learning. The functions are not intended for trading, investment or risk
decisions, and come with no warranty.
