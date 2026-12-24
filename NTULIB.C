///***************************************************************************
// File:        NTULIB.C
//
// Purpose:     Template for creating XLLs for Microsoft Excel.
//
//              This file contains sample code you can use as 
//              a template for writing your own Microsoft Excel XLLs. 
//              An XLL is a DLL that stands alone, that is, you
//              can open it by choosing the Open command from the
//              File menu. This code demonstrates many of the features 
//              of the Microsoft Excel C API.
//              
//              NTULIB.XLL registers the worksheet functions listed in
//              g_rgWorksheetFuncs (option pricing, yield curves and
//              dividend discount models). It adds no menus, toolbars
//              or commands.
//              
//              NTULIB.XLL can also be added with the
//              Add-in Manager.
//              
//              This file uses the framework library
//              (FRMWRK32.LIB).
// 
// Platform:    Microsoft Windows
//
// Functions:		
//              RegisterWorksheetFunc
//              RemoveLegacyMenuAndToolbar
//              DllMain
//              xlAutoOpen
//              xlAutoClose
//              lpwstricmp
//              xlAutoRegister12
//              xlAutoAdd
//              xlAutoRemove
//              xlAddInManagerInfo12
//              Func1, FuncSum, FuncFib (SDK samples, not registered)
//
///***************************************************************************

//
// Includes
//
#include <windows.h>
#include <xlcall.h>
#include <framewrk.h>
#include <NTULIB.h>

/* Defined in YieldCurve.cpp: clears all stored curve objects */
void NTU_ClearObjects(void);

/* Defined in xll_sentiment.cpp: sentiment worksheet functions
   (NTU_SENTIMENT..., NTU_NB_TRAIN / PREDICT / PROBA / TOPWORDS / INFO / SAVE / LOAD) */
int  __stdcall ntu_sentiment_register(LPXLOPER12 xDLL);   /* returns # functions registered */
void __stdcall ntu_sentiment_shutdown(void);              /* frees trained models */

/* Defined in xll_ml.cpp: machine learning worksheet functions
   (NTU_ADABOOST_TRAIN, NTU_DTREE_TRAIN, NTU_LOGIT_TRAIN, NTU_ML_..., NTU_KMEANS, NTU_DBSCAN) */
int  __stdcall ntu_ml_register(LPXLOPER12 xDLL);          /* returns # functions registered */
void __stdcall ntu_ml_shutdown(void);                     /* frees trained models */

//
// Global Variables
//
// g_hInst holds the instance handle passed in by DllMain, for later use
// (e.g. loading resources).
//
HANDLE g_hInst = NULL;

//
// Syntax of the Register Command:
//      REGISTER(module_text, procedure, type_text, function_text, 
//               argument_text, macro_type, category, shortcut_text,
//               help_topic, function_help, argument_help1, argument_help2,...)
//
//
// g_rgWorksheetFuncs is a table of all the worksheet functions exported by
// this module. They are all registered in xlAutoOpen when you open the XLL.
//
// Each row holds arguments 2 onwards of the REGISTER function, in order:
//
//   [0] procedure        [1] type_text      [2] function_text
//   [3] argument_text    [4] macro_type     [5] category
//   [6] shortcut_text    [7] help_topic     [8] function_help
//   [9] onwards          one help string per argument
//
// Rows can have different lengths. Cells left off the end of a row are NULL
// and are not passed to Excel, so a 2-argument function needs 11 strings and
// an 8-argument function needs 17.
//
// To add a function, add a row. The number of rows is worked out by the
// compiler (g_rgWorksheetFuncsRows). Raise g_rgWorksheetFuncsMaxCols only if
// a function has more than g_rgWorksheetFuncsMaxCols - 9 arguments.
//
#define g_rgWorksheetFuncsMaxCols 30	// 9 fixed entries + up to 21 argument help strings

static LPWSTR g_rgWorksheetFuncs[][g_rgWorksheetFuncsMaxCols] =
{
    { L"BlackScholes", L"BBBBBBBB", L"BlackScholes", L"Spot,Strike,Years,Rate,Vol,IsCall,DivYield", L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/blackscholes.html!0",
      L"European option price (Black-Scholes-Merton, with optional continuous dividend yield).",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility", L"1 for call, 0 for put", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BSDelta",      L"BBBBBBBB", L"BSDelta",      L"Spot,Strike,Years,Rate,Vol,IsCall,DivYield", L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/bsdelta.html!0",
      L"Black-Scholes delta.",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility", L"1 for call, 0 for put", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BSGamma",      L"BBBBBBB", L"BSGamma",      L"Spot,Strike,Years,Rate,Vol,DivYield",        L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/bsgamma.html!0",
      L"Black-Scholes gamma.",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BSVega",       L"BBBBBBB", L"BSVega",       L"Spot,Strike,Years,Rate,Vol,DivYield",        L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/bsvega.html!0",
      L"Black-Scholes vega per unit change in vol.",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BSTheta",      L"BBBBBBBB", L"BSTheta",      L"Spot,Strike,Years,Rate,Vol,IsCall,DivYield", L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/bstheta.html!0",
      L"Black-Scholes theta per year.",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility", L"1 for call, 0 for put", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BSRho",        L"BBBBBBBB", L"BSRho",        L"Spot,Strike,Years,Rate,Vol,IsCall,DivYield", L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/bsrho.html!0",
      L"Black-Scholes rho per unit change in rate.",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility", L"1 for call, 0 for put", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BSImpliedVol", L"BBBBBBBB", L"BSImpliedVol", L"Price,Spot,Strike,Years,Rate,IsCall,DivYield", L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/bsimpliedvol.html!0",
      L"Implied volatility from a Black-Scholes option price.",
      L"Observed option price", L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"1 for call, 0 for put", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"BinomialCRR",  L"BBBBBBBBBB", L"BinomialCRR", L"Spot,Strike,Years,Rate,Vol,Steps,IsCall,IsAmerican,DivYield", L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/binomialcrr.html!0",
      L"CRR binomial price of a European or American option.",
      L"Spot price", L"Strike price", L"Time to expiry in years", L"Continuous risk-free rate", L"Volatility",
      L"Number of tree steps", L"1 for call, 0 for put", L"1 for American, 0 for European", L"Continuous dividend yield, e.g. 0.02 for 2% (optional, default 0)" },
    { L"Curve",     L"QBQQQ",   L"NTU.Curve",     L"today,ccy,times,dfs",            L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/ntu-curve.html!0",
      L"Builds a yield curve object from times and discount factors; returns a handle.",
      L"Valuation date", L"Currency code, e.g. \"SGD\"", L"Pillar times (year fractions) or dates", L"Discount factors" },
    { L"CurveDF",   L"QQQ",     L"NTU.CurveDF",   L"curve,t_or_dates",               L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/ntu-curvedf.html!0",
      L"Discount factor(s) from a curve handle.",
      L"Curve handle from NTU.Curve", L"Year fraction(s) or date(s)" },
    { L"CurveZero", L"QQQ",     L"NTU.CurveZero", L"curve,t_or_dates",               L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/ntu-curvezero.html!0",
      L"Continuously compounded zero rate(s) from a curve handle.",
      L"Curve handle from NTU.Curve", L"Year fraction(s) or date(s)" },
    { L"CurveFwd",  L"QQBB",    L"NTU.CurveFwd",  L"curve,t1,t2",                    L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/ntu-curvefwd.html!0",
      L"Continuously compounded forward rate between t1 and t2.",
      L"Curve handle from NTU.Curve", L"Start (year fraction or date)", L"End (year fraction or date)" },
    { L"CurvePV",        L"QQQQ",    L"NTU.PV",        L"curve,cf_times,cf_amounts",      L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/ntu-pv.html!0",
      L"Present value of cash flows discounted off a curve.",
      L"Curve handle from NTU.Curve", L"Cash flow times or dates", L"Cash flow amounts" },
    { L"BSCurve",   L"QBBBBJQ", L"NTU.BSCurve",   L"S,K,T,sigma,isCall,curve",       L"1", L"NTULib Add-In", L"", L"https://erictham.github.io/NTULib/functions/ntu-bscurve.html!0",
      L"Black-Scholes price discounting off a yield curve.",
      L"Spot price", L"Strike price", L"Expiry (year fraction or date)", L"Volatility", L"1 for call, 0 for put", L"Curve handle from NTU.Curve" },
    { L"GordonGrowth", L"BBBB", L"GordonGrowth", L"D0,Growth,Rate", L"1", L"NTUFinLab Add-In", L"", L"https://erictham.github.io/NTULib/functions/gordongrowth.html!0",
      L"Single-stage Gordon growth value per share.",
      L"Dividend just paid", L"Perpetual growth rate", L"Required return (must exceed growth)" },
    { L"GordonTwoStage", L"BBBBBB", L"GordonTwoStage", L"D0,Growth1,Growth2,Rate,Years1", L"1", L"NTUFinLab Add-In", L"", L"https://erictham.github.io/NTULib/functions/gordontwostage.html!0",
      L"Two-stage dividend discount model value per share.",
      L"Dividend just paid", L"Stage 1 growth rate", L"Stage 2 (perpetual) growth rate",
      L"Required return (must exceed stage 2 growth)", L"Length of stage 1 in years" },
    { L"GordonTwoStageDetail", L"BBBBBBB", L"GordonTwoStageDetail", L"D0,Growth1,Growth2,Rate,Years1,Part", L"1", L"NTUFinLab Add-In", L"", L"https://erictham.github.io/NTULib/functions/gordontwostagedetail.html!0",
      L"Pieces of the two-stage value: 1 PV stage 1, 2 PV terminal, 3 terminal value, 4 total, 5 terminal share.",
      L"Dividend just paid", L"Stage 1 growth rate", L"Stage 2 (perpetual) growth rate",
      L"Required return (must exceed stage 2 growth)", L"Length of stage 1 in years", L"1 to 5" },
};

#define g_rgWorksheetFuncsRows ((int)(sizeof(g_rgWorksheetFuncs) / sizeof(g_rgWorksheetFuncs[0])))

///***************************************************************************
// RegisterWorksheetFunc()
//
// Purpose:
//
//      Registers row iRow of g_rgWorksheetFuncs with Excel, passing only the
//      strings that are filled in, so rows can be any length.
//
// Parameters:
//
//      LPXLOPER12 pxDLL    Name of this XLL (from xlGetName)
//      int iRow            Row of g_rgWorksheetFuncs to register
//      LPXLOPER12 pxRegId  Receives the register ID, or NULL if not needed
//
// Returns:
//
//      int                 Return code from Excel12v (xlretSuccess on success)
//
// Comments:
//
//      Excel12f takes a fixed argument list, so it cannot pass a different
//      number of arguments for each row. Excel12v takes an array instead.
//      Excel12f frees the memory used by TempStr12 after each call; Excel12v
//      does not, so FreeAllTempMemory is called here instead.
///***************************************************************************

static int RegisterWorksheetFunc(LPXLOPER12 pxDLL, int iRow, LPXLOPER12 pxRegId)
{
    LPXLOPER12 rgpx[1 + g_rgWorksheetFuncsMaxCols];
    int nCols = 0;
    int j, rc;

    while (nCols < g_rgWorksheetFuncsMaxCols && g_rgWorksheetFuncs[iRow][nCols] != NULL)
        nCols++;

    rgpx[0] = pxDLL;
    for (j = 0; j < nCols; j++)
        rgpx[1 + j] = TempStr12(g_rgWorksheetFuncs[iRow][j]);

    rc = Excel12v(xlfRegister, pxRegId, 1 + nCols, rgpx);

    FreeAllTempMemory();
    return rc;
}


///***************************************************************************
// RemoveLegacyMenuAndToolbar()
//
// Purpose:
//
//      Earlier builds added an "NTULIB" menu and a "Test" toolbar, which
//      Excel shows on the Add-ins ribbon tab. This XLL no longer creates
//      them; this removes any that are still there (Excel saves custom
//      toolbars between sessions, so an old one can survive a rebuild).
///***************************************************************************

static void RemoveLegacyMenuAndToolbar(void)
{
    XLOPER12 xRes;

    Excel12f(xlfGetBar, &xRes, 3, TempInt12(10), TempStr12(L"NTULIB"), TempInt12(0));
    if (xRes.xltype != xltypeErr)
    {
        Excel12f(xlfDeleteMenu, 0, 2, TempNum12(10), TempStr12(L"NTULIB"));
        Excel12f(xlFree, 0, 1, (LPXLOPER12)&xRes);
    }

    Excel12f(xlfGetToolbar, &xRes, 2, TempInt12(7), TempStr12(L"Test"));
    if (xRes.xltype != xltypeErr)
    {
        Excel12f(xlfDeleteToolbar, 0, 1, TempStr12(L"Test"));
        Excel12f(xlFree, 0, 1, (LPXLOPER12)&xRes);
    }
}


///***************************************************************************
// DllMain()
//
// Purpose:
//
//      Windows calls DllMain, for both initialization and termination.
//		It also makes calls on both a per-process and per-thread basis,
//		so several initialization calls can be made if a process is multithreaded.
//
//      This function is called when the DLL is first loaded, with a dwReason
//      of DLL_PROCESS_ATTACH.
//
// Parameters:
//
//      HANDLE hDLL         Module handle.
//      DWORD dwReason,     Reason for call
//      LPVOID lpReserved   Reserved
//
// Returns: 
//      The function returns TRUE (1) to indicate success. If, during
//      per-process initialization, the function returns zero, 
//      the system cancels the process.
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

BOOL APIENTRY DllMain(HANDLE hDLL,
    DWORD dwReason,
    LPVOID lpReserved)
{
    switch (dwReason)
    {
    case DLL_PROCESS_ATTACH:

        // The instance handle passed into DllMain is saved
        // in the global variable g_hInst for later use.

        g_hInst = hDLL;
        break;
    case DLL_PROCESS_DETACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    default:
        break;
    }
    return TRUE;
}


///***************************************************************************
// xlAutoOpen()
//
// Purpose: 
//      Microsoft Excel call this function when the DLL is loaded.
//
//      Microsoft Excel uses xlAutoOpen to load XLL files.
//      When you open an XLL file, the only action
//      Microsoft Excel takes is to call the xlAutoOpen function.
//
//      More specifically, xlAutoOpen is called:
//
//       - when you open this XLL file from the File menu,
//       - when this XLL is in the XLSTART directory, and is
//         automatically opened when Microsoft Excel starts,
//       - when Microsoft Excel opens this XLL for any other reason, or
//       - when a macro calls REGISTER(), with only one argument, which is the
//         name of this XLL.
//
//      xlAutoOpen is also called by the Add-in Manager when you add this XLL 
//      as an add-in. The Add-in Manager first calls xlAutoAdd, then calls
//      REGISTER("EXAMPLE.XLL"), which in turn calls xlAutoOpen.
//
//      xlAutoOpen should:
//
//       - register all the functions you want to make available while this
//         XLL is open,
//
//       - perform any other initialization you need, and
//
//       - return 1 if successful, or return 0 if your XLL cannot be opened.
//
// Parameters:
//
// Returns: 
//
//      int         1 on success, 0 on failure
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) int WINAPI xlAutoOpen(void)
{
    static XLOPER12 xDLL;	// name of this DLL //
    int i;					// loop index //

    //
    // The name of the XLL is obtained by calling xlGetName. It is the first
    // argument to the REGISTER function. Each row of g_rgWorksheetFuncs is
    // then registered with xlfRegister.
    //

    Excel12f(xlGetName, &xDLL, 0);

    for (i = 0; i < g_rgWorksheetFuncsRows; i++)
        RegisterWorksheetFunc(&xDLL, i, NULL);

    // Register the sentiment functions (must come before xlFree below) //
    ntu_sentiment_register(&xDLL);

    // Register the machine learning functions (also before xlFree) //
    ntu_ml_register(&xDLL);

    // Remove the menu and toolbar that earlier builds added
    RemoveLegacyMenuAndToolbar();

    // Free the XLL filename //
    Excel12f(xlFree, 0, 1, (LPXLOPER12)&xDLL);

    return 1;
}


///***************************************************************************
// xlAutoClose()
//
// Purpose: Microsoft Excel call this function when the DLL is unloaded.
//
//      xlAutoClose is called by Microsoft Excel:
//
//       - when you quit Microsoft Excel, or 
//       - when a macro sheet calls UNREGISTER(), giving a string argument
//         which is the name of this XLL.
//
//      xlAutoClose is called by the Add-in Manager when you remove this XLL from
//      the list of loaded add-ins. The Add-in Manager first calls xlAutoRemove,
//      then calls UNREGISTER("NTULIB.XLL"), which in turn calls xlAutoClose.
// 
//      xlAutoClose should:
// 
//       - Remove any menus or menu items that were added in xlAutoOpen,
// 
//       - do any necessary global cleanup, and
// 
//       - delete any names that were added (names of exported functions, and 
//         so on). Remember that registering functions may cause names to 
//         be created.
// 
//      xlAutoClose does NOT have to unregister the functions that were registered
//      in xlAutoOpen. This is done automatically by Microsoft Excel after
//      xlAutoClose returns.
// 
//      xlAutoClose should return 1.
//
// Parameters:
//
// Returns: 
//
//      int         1
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) int WINAPI xlAutoClose(void)
{
    int i;

    //
    // Delete the names added by registering the functions.
    //
    // Due to a bug in Excel the following code to delete the defined names
    // does not work.  There is no way to delete these
    // names once they are Registered
    // The code is left in, in hopes that it will be
    // fixed in a future version.
    //

    for (i = 0; i < g_rgWorksheetFuncsRows; i++)
        Excel12f(xlfSetName, 0, 1, TempStr12(g_rgWorksheetFuncs[i][2]));

    // Remove any leftover menu or toolbar
    RemoveLegacyMenuAndToolbar();

    NTU_ClearObjects();   /* free all curve objects */
    ntu_sentiment_shutdown();   /* free trained sentiment models */
    ntu_ml_shutdown();          /* free trained machine learning models */
    return 1;
}


///***************************************************************************
// lpwstricmp()
//
// Purpose: 
//
//      Compares a pascal string and a null-terminated C-string to see
//      if they are equal.  Method is case insensitive
//
// Parameters:
//
//      LPWSTR s    First string (null-terminated)
//      LPWSTR t    Second string (byte counted)
//
// Returns: 
//
//      int         0 if they are equal
//                  Nonzero otherwise
//
// Comments:
//
//      Unlike the usual string functions, lpwstricmp
//      doesn't care about collating sequence.
//
// History:  Date       Author        Reason
///***************************************************************************

int lpwstricmp(LPWSTR s, LPWSTR t)
{
    int i;

    if (wcslen(s) != *t)
        return 1;

    for (i = 1; i <= s[0]; i++)
    {
        if (towlower(s[i - 1]) != towlower(t[i]))
            return 1;
    }
    return 0;
}


///***************************************************************************
// xlAutoRegister12()
//
// Purpose:
//
//      This function is called by Microsoft Excel if a macro sheet tries to
//      register a function without specifying the type_text argument. If that
//      happens, Microsoft Excel calls xlAutoRegister12, passing the name of the
//      function that the user tried to register. xlAutoRegister12 should use the
//      normal REGISTER function to register the function, only this time it must
//      specify the type_text argument. If xlAutoRegister12 does not recognize the
//      function name, it should return a #VALUE! error. Otherwise, it should
//      return whatever REGISTER returned.
//
// Parameters:
//
//      LPXLOPER12 pxName   xltypeStr containing the
//                          name of the function
//                          to be registered. This is not
//                          case sensitive.
//
// Returns: 
//
//      LPXLOPER12          xltypeNum containing the result
//                          of registering the function,
//                          or xltypeErr containing #VALUE!
//                          if the function could not be
//                          registered.
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) LPXLOPER12 WINAPI xlAutoRegister12(LPXLOPER12 pxName)
{
    static XLOPER12 xDLL, xRegId;
    int i;

    //
    // This block initializes xRegId to a #VALUE! error first. This is done in
    // case a function is not found to register. Next, the code loops through 
    // the functions in g_rgFuncs[] and uses lpwstricmp to determine if the 
    // current row in g_rgFuncs[] represents the function that needs to be 
    // registered. When it finds the proper row, the function is registered 
    // and the register ID is returned to Microsoft Excel. If no matching 
    // function is found, an xRegId is returned containing a #VALUE! error.
    //

    xRegId.xltype = xltypeErr;
    xRegId.val.err = xlerrValue;

    Excel12f(xlGetName, &xDLL, 0);

    for (i = 0; i < g_rgWorksheetFuncsRows; i++)
    {
        if (!lpwstricmp(g_rgWorksheetFuncs[i][0], pxName->val.str))
        {
            RegisterWorksheetFunc(&xDLL, i, &xRegId);
            /// Free oper returned by xl //
            Excel12f(xlFree, 0, 1, (LPXLOPER12)&xDLL);
            return(LPXLOPER12)&xRegId;
        }
    }

    Excel12f(xlFree, 0, 1, (LPXLOPER12)&xDLL);
    return(LPXLOPER12)&xRegId;
}

///***************************************************************************
// xlAutoAdd()
//
// Purpose:
//
//      This function is called by the Add-in Manager only. When you add a
//      DLL to the list of active add-ins, the Add-in Manager calls xlAutoAdd()
//      and then opens the XLL, which in turn calls xlAutoOpen.
//
// Parameters:
//
// Returns: 
//
//      int         1
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) int WINAPI xlAutoAdd(void)
{
    XCHAR szBuf[255];

    wsprintfW((LPWSTR)szBuf, L"Thank you for adding NTULIB.XLL\n "
        L"built on %hs at %hs", __DATE__, __TIME__);

    // Display a dialog box indicating that the XLL was successfully added //
    Excel12f(xlcAlert, 0, 2, TempStr12(szBuf), TempInt12(2));
    return 1;
}

///***************************************************************************
// xlAutoRemove()
//
// Purpose:
//
//      This function is called by the Add-in Manager only. When you remove
//      an XLL from the list of active add-ins, the Add-in Manager calls
//      xlAutoRemove() and then UNREGISTER("NTULIB.XLL").
//   
//      You can use this function to perform any special tasks that need to be
//      performed when you remove the XLL from the Add-in Manager's list
//      of active add-ins. For example, you may want to delete an
//      initialization file when the XLL is removed from the list.
//
// Parameters:
//
// Returns: 
//
//      int         1
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) int WINAPI xlAutoRemove(void)
{
    // Show a dialog box indicating that the XLL was successfully removed //
    Excel12f(xlcAlert, 0, 2, TempStr12(L"Thank you for removing NTULIB.XLL!"),
        TempInt12(2));
    return 1;
}

///***************************************************************************
// xlAddInManagerInfo12()
//
// Purpose:
//
//      This function is called by the Add-in Manager to find the long name
//      of the add-in. If xAction = 1, this function should return a string
//      containing the long name of this XLL, which the Add-in Manager will use
//      to describe this XLL. If xAction = 2 or 3, this function should return
//      #VALUE!.
//
// Parameters:
//
//      LPXLOPER12 xAction  What information you want. One of:
//                            1 = the long name of the
//                                add-in
//                            2 = reserved
//                            3 = reserved
//
// Returns: 
//
//      LPXLOPER12          The long name or #VALUE!.
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) LPXLOPER12 WINAPI xlAddInManagerInfo12(LPXLOPER12 xAction)
{
    static XLOPER12 xInfo, xIntAction;

    //
    // This code coerces the passed-in value to an integer. This is how the
    // code determines what is being requested. If it receives a 1, 
    // it returns a string representing the long name. If it receives 
    // anything else, it returns a #VALUE! error.
    //

    Excel12f(xlCoerce, &xIntAction, 2, xAction, TempInt12(xltypeInt));

    if (xIntAction.val.w == 1)
    {
        xInfo.xltype = xltypeStr;
        xInfo.val.str = L"\015NTULib Add-In";
    }
    else
    {
        xInfo.xltype = xltypeErr;
        xInfo.val.err = xlerrValue;
    }

    //Word of caution - returning static XLOPERs/XLOPER12s is not thread safe
    //for UDFs declared as thread safe, use alternate memory allocation mechanisms
    return(LPXLOPER12)&xInfo;
}

///***************************************************************************
// Func1()
//
// Purpose:
//
//      This is a typical user-defined function provided by an XLL.
//
// Parameters:
//
//      LPXLOPER12 x    (Ignored)
//
// Returns: 
//
//      LPXLOPER12      Always the string "Func1"
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) LPXLOPER12 WINAPI Func1(LPXLOPER12 x)
{
    static XLOPER12 xResult;

    //
    // This function demonstrates returning a string value. The return
    // type is set to a string and filled with the name of the function.
    //

    xResult.xltype = xltypeStr;
    xResult.val.str = L"\005Func1";

    //Word of caution - returning static XLOPERs/XLOPER12s is not thread safe
    //for UDFs declared as thread safe, use alternate memory allocation mechanisms
    return(LPXLOPER12)&xResult;
}

///***************************************************************************
// FuncSum()
//
// Purpose:
//
//      This is a typical user-defined function provided by an XLL. This
//      function takes 1-29 arguments and computes their sum. Each argument
//      can be a single number, a range, or an array.
//
// Parameters:
//
//      LPXLOPER12 ...  1 to 29 arguments
//                      (can be references or values)
//
// Returns: 
//
//      LPXLOPER12      The sum of the arguments
//                      or #VALUE! if there are
//                      non-numerics in the supplied
//                      argument list or in an cell in a
//                      range or element in an array
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) LPXLOPER12 WINAPI FuncSum(
    LPXLOPER12 px1, LPXLOPER12 px2, LPXLOPER12 px3, LPXLOPER12 px4,
    LPXLOPER12 px5, LPXLOPER12 px6, LPXLOPER12 px7, LPXLOPER12 px8,
    LPXLOPER12 px9, LPXLOPER12 px10, LPXLOPER12 px11, LPXLOPER12 px12,
    LPXLOPER12 px13, LPXLOPER12 px14, LPXLOPER12 px15, LPXLOPER12 px16,
    LPXLOPER12 px17, LPXLOPER12 px18, LPXLOPER12 px19, LPXLOPER12 px20,
    LPXLOPER12 px21, LPXLOPER12 px22, LPXLOPER12 px23, LPXLOPER12 px24,
    LPXLOPER12 px25, LPXLOPER12 px26, LPXLOPER12 px27, LPXLOPER12 px28,
    LPXLOPER12 px29)
{
    static XLOPER12 xResult;// Return value 
    double d = 0;				// Accumulate result 
    int iArg;				// The argument being processed 
    LPXLOPER12 FAR* ppxArg;	// Pointer to the argument being processed 
    XLOPER12 xMulti;		// Argument coerced to xltypeMulti 
    __int64 i;					// Row and column counters for arrays 
    LPXLOPER12 px;			// Pointer into array 
    int error = -1;			// -1 if no error; error code otherwise 

    //
    // This block accumulates the arguments passed in. Because FuncSum is a
    // Pascal function, the arguments will be evaluated right to left. For
    // each argument, this code checks the type of the argument and then does
    // things necessary to accumulate that argument type. Unless the caller
    // actually specified all 29 arguments, there will be some missing
    // arguments. The first case handles this. The second case handles
    // arguments that are numbers. This case just adds the number to the
    // accumulator. The third case handles references or arrays. It coerces
    // references to an array. It then loops through the array, switching on
    // XLOPER12 types and adding each number to the accumulator. The fourth
    // case handles being passed an error. If this happens, the error is
    // stored in error. The fifth and default case handles being passed
    // something odd, in which case an error is set. Finally, a check is made
    // to see if error was ever set. If so, an error of the same type is
    // returned; if not, the accumulator value is returned.
    //

    for (iArg = 0; iArg < 29; iArg++)
    {
        ppxArg = &px1 + iArg;

        switch ((*ppxArg)->xltype)
        {

        case xltypeMissing:
            break;

        case xltypeNum:
            d += (*ppxArg)->val.num;
            break;

        case xltypeRef:
        case xltypeSRef:
        case xltypeMulti:
            if (xlretUncalced == Excel12f(xlCoerce, &xMulti, 2,
                (LPXLOPER12)*ppxArg, TempInt12(xltypeMulti)))
            {
                //
                // That coerce might have failed due to an 
                // uncalced cell, in which case, we need to 
                // return immediately. Microsoft Excel will
                // call us again in a moment after that cell
                // has been calced.
                //
                return 0;
            }

            for (i = 0;
                i < (xMulti.val.array.rows * xMulti.val.array.columns);
                i++)
            {

                // obtain a pointer to the current item //
                px = xMulti.val.array.lparray + i;

                // switch on XLOPER12 type //
                switch (px->xltype)
                {

                    // if a num accumulate it //
                case xltypeNum:
                    d += px->val.num;
                    break;

                    // if an error store in error //
                case xltypeErr:
                    error = px->val.err;
                    break;

                    // if missing do nothing //
                case xltypeNil:
                    break;

                    // if anything else set error //
                default:
                    error = xlerrValue;
                    break;
                }
            }

            // free the returned array //
            Excel12f(xlFree, 0, 1, (LPXLOPER12)&xMulti);
            break;

        case xltypeErr:
            error = (*ppxArg)->val.err;
            break;

        default:
            error = xlerrValue;
            break;
        }

    }

    if (error != -1)
    {
        xResult.xltype = xltypeErr;
        xResult.val.err = error;
    }
    else
    {
        xResult.xltype = xltypeNum;
        xResult.val.num = d;
    }

    //Word of caution - returning static XLOPERs/XLOPER12s is not thread safe
    //for UDFs declared as thread safe, use alternate memory allocation mechanisms
    return(LPXLOPER12)&xResult;
}


///***************************************************************************
// FuncFib()
//
// Purpose:
//
//      A sample function that computes the nth Fibonacci number.
//      Features a call to several wrapper functions.
//
// Parameters:
//
//      LPXLOPER12 n    int to compute to
//
// Returns: 
//
//      LPXLOPER12      nth Fibonacci number
//
// Comments:
//
// History:  Date       Author        Reason
///***************************************************************************

__declspec(dllexport) LPXLOPER12 WINAPI FuncFib(LPXLOPER12 n)
{
    static XLOPER12 xResult;
    XLOPER12 xlt;
    int val, max, error = -1;
    int fib[2] = { 1,1 };
    switch (n->xltype)
    {
    case xltypeNum:
        max = (int)n->val.num;
        if (max < 0)
            error = xlerrValue;
        for (val = 3; val <= max; val++)
        {
            fib[val % 2] += fib[(val + 1) % 2];
        }
        xResult.xltype = xltypeNum;
        xResult.val.num = fib[(val + 1) % 2];
        break;
    case xltypeSRef:
        error = Excel12f(xlCoerce, &xlt, 2, n, TempInt12(xltypeInt));
        if (!error)
        {
            error = -1;
            max = xlt.val.w;
            if (max < 0)
                error = xlerrValue;
            for (val = 3; val <= max; val++)
            {
                fib[val % 2] += fib[(val + 1) % 2];
            }
            xResult.xltype = xltypeNum;
            xResult.val.num = fib[(val + 1) % 2];
        }
        Excel12f(xlFree, 0, 1, &xlt);
        break;
    default:
        error = xlerrValue;
        break;
    }

    if (error != -1)
    {
        xResult.xltype = xltypeErr;
        xResult.val.err = error;
    }

    //Word of caution - returning static XLOPERs/XLOPER12s is not thread safe
    //for UDFs declared as thread safe, use alternate memory allocation mechanisms
    return(LPXLOPER12)&xResult;
}