/*
 * gordonModel.cpp
 *
 * Dividend discount (Gordon growth) models for equity valuation, exposed as
 * Excel worksheet functions through the NTUFinLab XLL.
 *
 * Registration with Excel is done in NTUFinLab.c (g_rgWorksheetFuncs table)
 * and the functions must also be listed under EXPORTS in NTUFinLab.def.
 * This file only contains the maths and the exported C functions.
 *
 * Conventions
 *   D0   dividend just paid (time 0). The first dividend valued is D1 = D0 * (1 + g1).
 *   g1   growth rate in stage 1 (0.10 = 10%)
 *   g2   growth rate in stage 2, forever after stage 1; must be below r
 *   r    required return / discount rate (cost of equity)
 *   N    length of stage 1 in years (rounded to a whole number, 0 to 1000)
 *
 * Two-stage value:
 *
 *             N    D0 (1+g1)^t      P_N                    D0 (1+g1)^N (1+g2)
 *   V0  =  sum  -------------  +  ---------,   where P_N = --------------------
 *           t=1    (1+r)^t        (1+r)^N                       r - g2
 *
 * Bad inputs (r <= g2, growth or discount rate <= -100%, negative dividend,
 * N outside 0..1000) return NaN, which Excel shows as #NUM!.
 */

#include <windows.h>
#include <math.h>
#include "xlcall.h"
#include "framewrk.h"

 /* ------------------------------------------------------------------ */
 /* Helpers                                                            */
 /* ------------------------------------------------------------------ */

 /* NaN made at run time (Excel displays it as #NUM!). Avoids the NAN macro,
  * which can raise warning C4756 and break a /WX build. */
static double NumError(void)
{
    volatile double zero = 0.0;
    return zero / zero;
}

/* Present value of the stage-1 dividends D1..DN, and the terminal value P_N.
 * Returns 0 on bad input. */
static int TwoStage(double D0, double g1, double g2, double r, double N,
    double* pvStage1, double* terminal, double* pvTerminal)
{
    if (D0 < 0.0 || g1 <= -1.0 || g2 <= -1.0 || r <= -1.0 || r <= g2)
        return 0;

    const double nRounded = floor(N + 0.5);
    if (nRounded < 0.0 || nRounded > 1000.0)
        return 0;
    const int n = (int)nRounded;

    double dividend = D0;   /* D_t, starting from D0 */
    double discount = 1.0;  /* 1 / (1+r)^t */
    double pv = 0.0;
    for (int t = 1; t <= n; ++t)
    {
        dividend *= (1.0 + g1);
        discount /= (1.0 + r);
        pv += dividend * discount;
    }

    /* After the loop, dividend = D_N and discount = 1 / (1+r)^N. */
    *pvStage1 = pv;
    *terminal = dividend * (1.0 + g2) / (r - g2);
    *pvTerminal = *terminal * discount;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Exported worksheet functions                                       */
/* ------------------------------------------------------------------ */

extern "C" {

    /* =GordonGrowth(D0, Growth, Rate)  -- type string "BBBB"
     * Single-stage Gordon model: V0 = D0 (1+g) / (r - g). */
    __declspec(dllexport) double WINAPI GordonGrowth(double D0, double g, double r)
    {
        if (D0 < 0.0 || g <= -1.0 || r <= g)
            return NumError();
        return D0 * (1.0 + g) / (r - g);
    }

    /* =GordonTwoStage(D0, Growth1, Growth2, Rate, Years1)  -- type string "BBBBBB"
     * Two-stage dividend discount model: value per share today. */
    __declspec(dllexport) double WINAPI GordonTwoStage(double D0, double g1, double g2,
        double r, double N)
    {
        double pv1, tv, pvTv;
        if (!TwoStage(D0, g1, g2, r, N, &pv1, &tv, &pvTv))
            return NumError();
        return pv1 + pvTv;
    }

    /* =GordonTwoStageDetail(D0, Growth1, Growth2, Rate, Years1, Part)  -- type string "BBBBBBB"
     * The pieces of the two-stage value:
     *   Part 1 = PV of stage-1 dividends
     *   Part 2 = PV of the terminal value
     *   Part 3 = terminal value P_N at the end of stage 1 (not discounted)
     *   Part 4 = total value (same as GordonTwoStage)
     *   Part 5 = share of value from the terminal value (Part 2 / Part 4) */
    __declspec(dllexport) double WINAPI GordonTwoStageDetail(double D0, double g1, double g2,
        double r, double N, double Part)
    {
        double pv1, tv, pvTv;
        if (!TwoStage(D0, g1, g2, r, N, &pv1, &tv, &pvTv))
            return NumError();

        switch ((int)floor(Part + 0.5))
        {
        case 1: return pv1;
        case 2: return pvTv;
        case 3: return tv;
        case 4: return pv1 + pvTv;
        case 5: return (pv1 + pvTv) > 0.0 ? pvTv / (pv1 + pvTv) : NumError();
        default: return NumError();
        }
    }
}