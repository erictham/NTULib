/*
 * vanillaPrice.c
 *
 * Black-Scholes(-Merton) pricing of European vanilla options with a
 * continuous dividend yield, exposed as Excel worksheet functions through
 * the NTULib XLL.
 *
 * Registration of these functions with Excel is done in NTULIB.c
 * (see the g_rgWorksheetFuncs table).  This file only contains the
 * maths and the exported C functions.
 *
 * Dividend yield
 *   Every function takes the continuously compounded dividend yield q as
 *   its LAST argument.  Excel passes 0 for an omitted number argument, so
 *   formulas written before q was added (no dividends) still give the same
 *   results.  q can also be used for:
 *     - an index:              q = index dividend yield
 *     - a currency (Garman-Kohlhagen): q = foreign risk-free rate
 *     - a futures option (Black-76):   q = r, with Spot = futures price
 */

#include <windows.h>
#include <math.h>
#include "xlcall.h"
#include "framewrk.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

 /* ------------------------------------------------------------------ */
 /* Helpers                                                            */
 /* ------------------------------------------------------------------ */

 /* Standard normal cumulative distribution function. */
static double NormCdf(double x)
{
    return 0.5 * erfc(-x / sqrt(2.0));
}

/* Standard normal probability density function. */
static double NormPdf(double x)
{
    return exp(-0.5 * x * x) / sqrt(2.0 * M_PI);
}

/* Validate inputs and compute d1 and d2 with dividend yield q.
 * Returns 0 on bad input. */
static int ComputeD1D2(double S, double K, double T, double r, double q, double sigma,
    double* d1, double* d2)
{
    if (S <= 0.0 || K <= 0.0 || sigma <= 0.0 || T <= 0.0)
        return 0;

    double sqrtT = sqrt(T);
    *d1 = (log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrtT);
    *d2 = *d1 - sigma * sqrtT;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Exported worksheet functions                                       */
/*                                                                    */
/* All take doubles and return a double, so the Excel type string is  */
/* "B" for the return value followed by one "B" per argument.         */
/* IsCall: 1 = call, 0 = put.                                         */
/* DivYield: continuous dividend yield q (decimal); optional, 0 if    */
/* omitted.                                                           */
/* ------------------------------------------------------------------ */

/* =BlackScholes(Spot, Strike, Years, Rate, Vol, IsCall, [DivYield])
 * -- type string "BBBBBBBB" */
extern "C" {
    __declspec(dllexport) double WINAPI BlackScholes(double S, double K, double T,
        double r, double sigma, double IsCall, double q)
    {
        double d1, d2;

        /* At or past expiry, return the payoff. */
        if (T <= 0.0 && S > 0.0 && K > 0.0)
            return IsCall != 0.0 ? max(S - K, 0.0) : max(K - S, 0.0);

        if (!ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2))
            return 0.0;

        const double dq = exp(-q * T);      /* dividend discount factor */
        const double df = exp(-r * T);      /* interest discount factor */

        if (IsCall != 0.0)
            return S * dq * NormCdf(d1) - K * df * NormCdf(d2);
        else
            return K * df * NormCdf(-d2) - S * dq * NormCdf(-d1);
    }

    /* =BSDelta(Spot, Strike, Years, Rate, Vol, IsCall, [DivYield])
     * -- type string "BBBBBBBB" */
    __declspec(dllexport) double WINAPI BSDelta(double S, double K, double T,
        double r, double sigma, double IsCall, double q)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2))
            return 0.0;
        const double dq = exp(-q * T);
        return IsCall != 0.0 ? dq * NormCdf(d1) : dq * (NormCdf(d1) - 1.0);
    }

    /* =BSGamma(Spot, Strike, Years, Rate, Vol, [DivYield])  -- type string "BBBBBBB" */
    __declspec(dllexport) double WINAPI BSGamma(double S, double K, double T,
        double r, double sigma, double q)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2))
            return 0.0;
        return exp(-q * T) * NormPdf(d1) / (S * sigma * sqrt(T));
    }

    /* =BSVega(Spot, Strike, Years, Rate, Vol, [DivYield])  -- type string "BBBBBBB"
     * Returned per 1.00 change in vol; divide by 100 for a 1% move. */
    __declspec(dllexport) double WINAPI BSVega(double S, double K, double T,
        double r, double sigma, double q)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2))
            return 0.0;
        return S * exp(-q * T) * NormPdf(d1) * sqrt(T);
    }

    /* =BSTheta(Spot, Strike, Years, Rate, Vol, IsCall, [DivYield])
     * -- type string "BBBBBBBB"
     * Returned per year; divide by 365 for a per-calendar-day theta. */
    __declspec(dllexport) double WINAPI BSTheta(double S, double K, double T,
        double r, double sigma, double IsCall, double q)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2))
            return 0.0;

        const double dq = exp(-q * T);
        const double df = exp(-r * T);
        double term1 = -S * dq * NormPdf(d1) * sigma / (2.0 * sqrt(T));
        if (IsCall != 0.0)
            return term1 - r * K * df * NormCdf(d2) + q * S * dq * NormCdf(d1);
        else
            return term1 + r * K * df * NormCdf(-d2) - q * S * dq * NormCdf(-d1);
    }

    /* =BSRho(Spot, Strike, Years, Rate, Vol, IsCall, [DivYield])
     * -- type string "BBBBBBBB"
     * Returned per 1.00 change in rate; divide by 100 for a 1% move.
     * (Sensitivity to r only; q is held fixed.) */
    __declspec(dllexport) double WINAPI BSRho(double S, double K, double T,
        double r, double sigma, double IsCall, double q)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2))
            return 0.0;

        if (IsCall != 0.0)
            return K * T * exp(-r * T) * NormCdf(d2);
        else
            return -K * T * exp(-r * T) * NormCdf(-d2);
    }

    /* =BSImpliedVol(Price, Spot, Strike, Years, Rate, IsCall, [DivYield])
     * -- type string "BBBBBBBB"
     * Returns the volatility that reproduces Price under Black-Scholes.
     * Returns 0 if the price is outside the no-arbitrage bounds or no solution is found. */
    __declspec(dllexport) double WINAPI BSImpliedVol(double price, double S, double K,
        double T, double r, double IsCall, double q)
    {
        if (price <= 0.0 || S <= 0.0 || K <= 0.0 || T <= 0.0)
            return 0.0;

        const double df = exp(-r * T);
        const double dq = exp(-q * T);
        const double Sq = S * dq;               /* spot net of dividends */
        const bool call = (IsCall != 0.0);

        /* No-arbitrage bounds: intrinsic (vol -> 0) and the vol -> infinity limit */
        const double lower = call ? max(Sq - K * df, 0.0) : max(K * df - Sq, 0.0);
        const double upper = call ? Sq : K * df;
        if (price <= lower || price >= upper)
            return 0.0;

        /* Bracket: [lo, hi] always contains the root, since BS price is increasing in vol */
        double lo = 1e-6, hi = 5.0;              /* 0.0001% to 500% */
        double sigma = 0.3;                       /* starting guess */
        const double tol = 1e-10;

        for (int iter = 0; iter < 100; ++iter)
        {
            double d1, d2;
            ComputeD1D2(S, K, T, r, q, sigma, &d1, &d2);

            double model = call
                ? Sq * NormCdf(d1) - K * df * NormCdf(d2)
                : K * df * NormCdf(-d2) - Sq * NormCdf(-d1);
            double diff = model - price;

            if (fabs(diff) < tol)
                return sigma;

            /* Tighten the bracket using the sign of diff */
            if (diff > 0.0) hi = sigma; else lo = sigma;

            /* Newton step; fall back to bisection if vega is tiny or step leaves bracket */
            double vega = Sq * NormPdf(d1) * sqrt(T);
            double next = (vega > 1e-12) ? sigma - diff / vega : 0.5 * (lo + hi);
            if (next <= lo || next >= hi)
                next = 0.5 * (lo + hi);

            if (fabs(next - sigma) < 1e-12)
                return next;
            sigma = next;
        }
        return sigma;   /* best estimate after max iterations */
    }


    /* =BinomialCRR(Spot, Strike, Years, Rate, Vol, Steps, IsCall, IsAmerican, [DivYield])
    * -- type string "BBBBBBBBBB" (return B, then nine B arguments)
    *
    * Cox-Ross-Rubinstein binomial tree for European or American calls and puts.
    *   dt = T / Steps,  u = exp(Vol * sqrt(dt)),  d = 1 / u
    *   p  = (exp((r - q) * dt) - d) / (u - d),  discount per step = exp(-r * dt)
    * IsCall:     1 = call, 0 = put.
    * IsAmerican: 1 = American (early exercise checked at every node), 0 = European.
    *             With q > 0, early exercise of an American call can be optimal.
    * Steps is rounded to the nearest whole number (1 to 100,000).
    * Returns 0 on bad input, or if p falls outside (0, 1) (use more steps). */
    __declspec(dllexport) double WINAPI BinomialCRR(double S, double K, double T,
        double r, double sigma, double Steps, double IsCall, double IsAmerican, double q)
    {
        const bool call = (IsCall != 0.0);
        const bool american = (IsAmerican != 0.0);

        /* At or past expiry, return the payoff (same convention as BlackScholes). */
        if (T <= 0.0 && S > 0.0 && K > 0.0)
            return call ? max(S - K, 0.0) : max(K - S, 0.0);

        const long n = (long)floor(Steps + 0.5);
        if (S <= 0.0 || K <= 0.0 || sigma <= 0.0 || n < 1 || n > 100000)
            return 0.0;

        const double dt = T / n;
        const double u = exp(sigma * sqrt(dt));
        const double d = 1.0 / u;
        const double p = (exp((r - q) * dt) - d) / (u - d);
        const double disc = exp(-r * dt);
        if (p <= 0.0 || p >= 1.0)
            return 0.0;

        /* One array of option values, overwritten as we step back through the tree.
         * v[j] is the node with j down moves; its stock price is S * u^(i-j) * d^j. */
        double* v = (double*)malloc((n + 1) * sizeof(double));
        if (v == NULL)
            return 0.0;

        /* Payoffs at expiry: start at the bottom node and multiply up by u*u. */
        double ST = S * pow(d, (double)n);
        const double u2 = u * u;
        for (long j = n; j >= 0; --j)
        {
            v[j] = call ? max(ST - K, 0.0) : max(K - ST, 0.0);
            ST *= u2;
        }

        /* Backward induction.  j must run upwards from 0 so that v[j + 1] still
         * holds the value from step i + 1 when v[j] is overwritten. */
        const double d2 = d * d;
        for (long i = n - 1; i >= 0; --i)
        {
            double Sij = S * pow(u, (double)i);   /* top node at step i (j = 0) */
            for (long j = 0; j <= i; ++j)
            {
                double value = disc * (p * v[j] + (1.0 - p) * v[j + 1]);
                if (american)
                {
                    double exercise = call ? Sij - K : K - Sij;
                    if (exercise > value)
                        value = exercise;
                }
                v[j] = value;
                Sij *= d2;
            }
        }

        double price = v[0];
        free(v);
        return price;
    }
}