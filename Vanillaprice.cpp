/*
 * vanillaPrice.c
 *
 * Black-Scholes pricing of European vanilla options, exposed as
 * Excel worksheet functions through the NTULib XLL.
 *
 * Registration of these functions with Excel is done in NTULIB.c
 * (see the g_rgWorksheetFuncs table).  This file only contains the
 * maths and the exported C functions.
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

/* Validate inputs and compute d1 and d2.  Returns 0 on bad input. */
static int ComputeD1D2(double S, double K, double T, double r, double sigma,
    double* d1, double* d2)
{
    if (S <= 0.0 || K <= 0.0 || sigma <= 0.0 || T <= 0.0)
        return 0;

    double sqrtT = sqrt(T);
    *d1 = (log(S / K) + (r + 0.5 * sigma * sigma) * T) / (sigma * sqrtT);
    *d2 = *d1 - sigma * sqrtT;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Exported worksheet functions                                       */
/*                                                                    */
/* All take doubles and return a double, so the Excel type string is  */
/* "BBBBBBB" (return B, then six B arguments) unless noted otherwise. */
/* IsCall: 1 = call, 0 = put.                                         */
/* ------------------------------------------------------------------ */

/* =BlackScholes(Spot, Strike, Years, Rate, Vol, IsCall) */
extern "C" {
    __declspec(dllexport) double WINAPI BlackScholes(double S, double K, double T,
        double r, double sigma, double IsCall)
    {
        double d1, d2;

        /* At or past expiry, return the payoff. */
        if (T <= 0.0 && S > 0.0 && K > 0.0)
            return IsCall != 0.0 ? max(S - K, 0.0) : max(K - S, 0.0);

        if (!ComputeD1D2(S, K, T, r, sigma, &d1, &d2))
            return 0.0;

        if (IsCall != 0.0)
            return S * NormCdf(d1) - K * exp(-r * T) * NormCdf(d2);
        else
            return K * exp(-r * T) * NormCdf(-d2) - S * NormCdf(-d1);
    }

    /* =BSDelta(Spot, Strike, Years, Rate, Vol, IsCall) */
    __declspec(dllexport) double WINAPI BSDelta(double S, double K, double T,
        double r, double sigma, double IsCall)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, sigma, &d1, &d2))
            return 0.0;
        return IsCall != 0.0 ? NormCdf(d1) : NormCdf(d1) - 1.0;
    }

    /* =BSGamma(Spot, Strike, Years, Rate, Vol)  -- type string "BBBBBB" */
    __declspec(dllexport) double WINAPI BSGamma(double S, double K, double T,
        double r, double sigma)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, sigma, &d1, &d2))
            return 0.0;
        return NormPdf(d1) / (S * sigma * sqrt(T));
    }

    /* =BSVega(Spot, Strike, Years, Rate, Vol)  -- type string "BBBBBB"
     * Returned per 1.00 change in vol; divide by 100 for a 1% move. */
    __declspec(dllexport) double WINAPI BSVega(double S, double K, double T,
        double r, double sigma)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, sigma, &d1, &d2))
            return 0.0;
        return S * NormPdf(d1) * sqrt(T);
    }

    /* =BSTheta(Spot, Strike, Years, Rate, Vol, IsCall)
     * Returned per year; divide by 365 for a per-calendar-day theta. */
    __declspec(dllexport) double WINAPI BSTheta(double S, double K, double T,
        double r, double sigma, double IsCall)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, sigma, &d1, &d2))
            return 0.0;

        double term1 = -S * NormPdf(d1) * sigma / (2.0 * sqrt(T));
        if (IsCall != 0.0)
            return term1 - r * K * exp(-r * T) * NormCdf(d2);
        else
            return term1 + r * K * exp(-r * T) * NormCdf(-d2);
    }

    /* =BSRho(Spot, Strike, Years, Rate, Vol, IsCall)
     * Returned per 1.00 change in rate; divide by 100 for a 1% move. */
    __declspec(dllexport) double WINAPI BSRho(double S, double K, double T,
        double r, double sigma, double IsCall)
    {
        double d1, d2;
        if (!ComputeD1D2(S, K, T, r, sigma, &d1, &d2))
            return 0.0;

        if (IsCall != 0.0)
            return K * T * exp(-r * T) * NormCdf(d2);
        else
            return -K * T * exp(-r * T) * NormCdf(-d2);
    }

    /* =BSImpliedVol(Price, Spot, Strike, Years, Rate, IsCall)
 * Returns the volatility that reproduces Price under Black-Scholes.
 * Returns 0 if the price is outside the no-arbitrage bounds or no solution is found. */
    __declspec(dllexport) double WINAPI BSImpliedVol(double price, double S, double K,
        double T, double r, double IsCall)
    {
        if (price <= 0.0 || S <= 0.0 || K <= 0.0 || T <= 0.0)
            return 0.0;

        const double df = exp(-r * T);
        const bool call = (IsCall != 0.0);

        /* No-arbitrage bounds: intrinsic (vol -> 0) and the vol -> infinity limit */
        const double lower = call ? max(S - K * df, 0.0) : max(K * df - S, 0.0);
        const double upper = call ? S : K * df;
        if (price <= lower || price >= upper)
            return 0.0;

        /* Bracket: [lo, hi] always contains the root, since BS price is increasing in vol */
        double lo = 1e-6, hi = 5.0;              /* 0.0001% to 500% */
        double sigma = 0.3;                       /* starting guess */
        const double tol = 1e-10;

        for (int iter = 0; iter < 100; ++iter)
        {
            double d1, d2;
            ComputeD1D2(S, K, T, r, sigma, &d1, &d2);

            double model = call
                ? S * NormCdf(d1) - K * df * NormCdf(d2)
                : K * df * NormCdf(-d2) - S * NormCdf(-d1);
            double diff = model - price;

            if (fabs(diff) < tol)
                return sigma;

            /* Tighten the bracket using the sign of diff */
            if (diff > 0.0) hi = sigma; else lo = sigma;

            /* Newton step; fall back to bisection if vega is tiny or step leaves bracket */
            double vega = S * NormPdf(d1) * sqrt(T);
            double next = (vega > 1e-12) ? sigma - diff / vega : 0.5 * (lo + hi);
            if (next <= lo || next >= hi)
                next = 0.5 * (lo + hi);

            if (fabs(next - sigma) < 1e-12)
                return next;
            sigma = next;
        }
        return sigma;   /* best estimate after max iterations */
    }


  /* =BinomialCRR(Spot, Strike, Years, Rate, Vol, Steps, IsCall, IsAmerican)
  * -- type string "BBBBBBBBB" (return B, then eight B arguments)
  *
  * Cox-Ross-Rubinstein binomial tree for European or American calls and puts.
  *   dt = T / Steps,  u = exp(Vol * sqrt(dt)),  d = 1 / u
  *   p  = (exp(r * dt) - d) / (u - d),  discount per step = exp(-r * dt)
  * IsCall:     1 = call, 0 = put.
  * IsAmerican: 1 = American (early exercise checked at every node), 0 = European.
  * Steps is rounded to the nearest whole number (1 to 100,000).
  * Returns 0 on bad input, or if p falls outside (0, 1) (use more steps). */
    __declspec(dllexport) double WINAPI BinomialCRR(double S, double K, double T,
        double r, double sigma, double Steps, double IsCall, double IsAmerican)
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
        const double p = (exp(r * dt) - d) / (u - d);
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