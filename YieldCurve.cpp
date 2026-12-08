// YieldCurve.cpp - YieldCurve class and its Excel worksheet functions
//
//   =Curve(today, ccy, times, dfs)            -> handle, e.g. "YC:00000001"
//   =CurveDF(curve, t_or_dates)               -> DF(s); accepts a range and spills
//   =CurveZero(curve, t_or_dates)             -> continuous zero rate(s)
//   =CurveFwd(curve, t1, t2)                  -> continuous forward rate between t1 and t2
//   =CurvePV(curve, cf_times, cf_amounts)          -> present value of cash flows
//   =BSCurve(S, K, T, sigma, isCall, curve)   -> Black-Scholes price discounting off the curve
//
// Registration rows are at the bottom of this file.

#include "YieldCurve.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <stdexcept>

namespace ntu {

    static const double kDateThreshold = 1000.0;   // above this, an input is an Excel date

    // ====================================================================
    // YieldCurve
    // ====================================================================

    YieldCurve::YieldCurve(double today, const std::wstring& ccy,
        const std::vector<double>& times, const std::vector<double>& dfs)
        : today_(today), ccy_(ccy)
    {
        if (today <= kDateThreshold)
            throw std::invalid_argument("today must be an Excel date");
        if (times.empty())
            throw std::invalid_argument("no curve points");
        if (times.size() != dfs.size())
            throw std::invalid_argument("times and DFs must have the same length");

        t_.push_back(0.0);
        lnDf_.push_back(0.0);

        for (size_t i = 0; i < times.size(); ++i) {
            double t = TimeFrom(times[i]);
            if (dfs[i] <= 0.0)
                throw std::invalid_argument("DFs must be positive");
            if (t <= t_.back()) {
                // tolerate an explicit (today, 1.0) first point
                if (i == 0 && t == 0.0 && std::fabs(dfs[i] - 1.0) < 1e-12)
                    continue;
                throw std::invalid_argument("times must be strictly increasing and after today");
            }
            t_.push_back(t);
            lnDf_.push_back(std::log(dfs[i]));
        }
        if (t_.size() < 2)
            throw std::invalid_argument("need at least one point after today");

        for (size_t i = 0; i < ccy_.size(); ++i)
            ccy_[i] = (wchar_t)std::towupper(ccy_[i]);
    }

    double YieldCurve::TimeFrom(double x) const
    {
        return (x > kDateThreshold) ? (x - today_) / 365.0 : x;
    }

    double YieldCurve::LogDF(double t) const
    {
        if (t <= 0.0) return 0.0;
        const size_t n = t_.size();

        if (t >= t_[n - 1]) {   // flat-forward extrapolation
            double slope = (lnDf_[n - 1] - lnDf_[n - 2]) / (t_[n - 1] - t_[n - 2]);
            return lnDf_[n - 1] + slope * (t - t_[n - 1]);
        }

        // t_[i-1] <= t < t_[i]
        size_t i = (size_t)(std::upper_bound(t_.begin(), t_.end(), t) - t_.begin());
        double w = (t - t_[i - 1]) / (t_[i] - t_[i - 1]);
        return lnDf_[i - 1] + w * (lnDf_[i] - lnDf_[i - 1]);
    }

    double YieldCurve::DF(double x) const
    {
        return std::exp(LogDF(TimeFrom(x)));
    }

    double YieldCurve::Zero(double x) const
    {
        double t = TimeFrom(x);
        if (t <= 0.0)                       // short end: rate of the first segment
            return -lnDf_[1] / t_[1];
        return -LogDF(t) / t;
    }

    double YieldCurve::Fwd(double x1, double x2) const
    {
        double t1 = TimeFrom(x1), t2 = TimeFrom(x2);
        if (t2 <= t1)
            throw std::invalid_argument("t2 must be after t1");
        return (LogDF(t1) - LogDF(t2)) / (t2 - t1);
    }

    // ====================================================================
    // Helpers for the Excel wrappers
    // ====================================================================

    // Apply f to a number or to each cell of an array; returns the same shape
    template <class F>
    static LPXLOPER12 MapOver(LPXLOPER12 x, F f)
    {
        if (x->xltype == xltypeNum)
            return RetNum(f(x->val.num));
        if (x->xltype != xltypeMulti)
            return RetErr(xlerrValue);

        static std::vector<XLOPER12> buf;
        static XLOPER12 ret;
        const size_t n = (size_t)x->val.array.rows * (size_t)x->val.array.columns;
        buf.assign(n, XLOPER12());
        for (size_t i = 0; i < n; ++i) {
            const XLOPER12& c = x->val.array.lparray[i];
            if (c.xltype == xltypeNum) {
                buf[i].xltype = xltypeNum;
                buf[i].val.num = f(c.val.num);
            }
            else {
                buf[i].xltype = xltypeErr;
                buf[i].val.err = xlerrNA;
            }
        }
        ret.xltype = xltypeMulti;
        ret.val.array.rows = x->val.array.rows;
        ret.val.array.columns = x->val.array.columns;
        ret.val.array.lparray = buf.data();
        return &ret;
    }

    static double NormCdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

} // namespace ntu

using namespace ntu;

// ====================================================================
// Excel worksheet functions
// ====================================================================

// =Curve(today, ccy, times, dfs)
extern "C" __declspec(dllexport)
LPXLOPER12 WINAPI Curve(double today, LPXLOPER12 ccy, LPXLOPER12 times, LPXLOPER12 dfs)
{
    try {
        std::wstring c;
        std::vector<double> t, d;
        if (!ReadString(ccy, c) || c.empty()) return RetStr(L"#Error: ccy must be text, e.g. \"SGD\"");
        if (!ReadNumbers(times, t))           return RetStr(L"#Error: times must be numbers");
        if (!ReadNumbers(dfs, d))             return RetStr(L"#Error: DFs must be numbers");

        std::shared_ptr<YieldCurve> curve = std::make_shared<YieldCurve>(today, c, t, d);
        return RetStr(PutObjectId(L"YC", curve));   // "YC:00000001"; replaces this cell's previous curve
    }
    catch (const std::exception& e) {
        return RetStr(L"#Error: " + Widen(e.what()));
    }
}

// =CurveDF(curve, t_or_dates)   (range in -> range out)
extern "C" __declspec(dllexport)
LPXLOPER12 WINAPI CurveDF(LPXLOPER12 handle, LPXLOPER12 x)
{
    std::shared_ptr<YieldCurve> curve = GetCurve(handle);
    if (!curve) return RetErr(xlerrRef);
    return MapOver(x, [&](double v) { return curve->DF(v); });
}

// =CurveZero(curve, t_or_dates)  (range in -> range out)
extern "C" __declspec(dllexport)
LPXLOPER12 WINAPI CurveZero(LPXLOPER12 handle, LPXLOPER12 x)
{
    std::shared_ptr<YieldCurve> curve = GetCurve(handle);
    if (!curve) return RetErr(xlerrRef);
    return MapOver(x, [&](double v) { return curve->Zero(v); });
}

// =CurveFwd(curve, t1, t2)
extern "C" __declspec(dllexport)
LPXLOPER12 WINAPI CurveFwd(LPXLOPER12 handle, double t1, double t2)
{
    std::shared_ptr<YieldCurve> curve = GetCurve(handle);
    if (!curve) return RetErr(xlerrRef);
    try { return RetNum(curve->Fwd(t1, t2)); }
    catch (const std::exception&) { return RetErr(xlerrNum); }
}

// =CurvePV(curve, cf_times, cf_amounts)   past cash flows (t < 0) are ignored
extern "C" __declspec(dllexport)
LPXLOPER12 WINAPI CurvePV(LPXLOPER12 handle, LPXLOPER12 times, LPXLOPER12 amounts)
{
    std::shared_ptr<YieldCurve> curve = GetCurve(handle);
    if (!curve) return RetErr(xlerrRef);

    std::vector<double> t, a;
    if (!ReadNumbers(times, t) || !ReadNumbers(amounts, a) || t.size() != a.size())
        return RetErr(xlerrValue);

    double pv = 0.0;
    for (size_t i = 0; i < t.size(); ++i)
        if (curve->TimeFrom(t[i]) >= 0.0)
            pv += a[i] * curve->DF(t[i]);
    return RetNum(pv);
}

// =BSCurve(S, K, T, sigma, isCall, curve)   T = year fraction or expiry date
// Uses the curve for discounting; forward = S / DF(T) (no dividends).
extern "C" __declspec(dllexport)
LPXLOPER12 WINAPI BSCurve(double S, double K, double T, double sigma, int isCall, LPXLOPER12 handle)
{
    std::shared_ptr<YieldCurve> curve = GetCurve(handle);
    if (!curve) return RetErr(xlerrRef);

    double t = curve->TimeFrom(T);
    if (S <= 0.0 || K <= 0.0 || t <= 0.0 || sigma <= 0.0)
        return RetErr(xlerrNum);

    double df = curve->DF(t);
    double F = S / df;
    double sd = sigma * std::sqrt(t);
    double d1 = (std::log(F / K) + 0.5 * sd * sd) / sd;
    double d2 = d1 - sd;
    double px = isCall ? df * (F * NormCdf(d1) - K * NormCdf(d2))
        : df * (K * NormCdf(-d2) - F * NormCdf(-d1));
    return RetNum(px);
}

// Call from xlAutoClose in NTULIB.C:   NTU_ClearObjects();
extern "C" void NTU_ClearObjects(void)
{
    ClearObjects();
}

/* ====================================================================
   Registration rows - paste into g_rgWorksheetFuncs in NTULIB.C

    { L"Curve",     L"QBQQQ",   L"Curve",     L"today,ccy,times,dfs",       L"1", L"NTULib Add-In", L"", L"",
      L"Builds a yield curve object from times and discount factors; returns a handle such as YC:00000001.",
      L"Valuation date", L"Currency code, e.g. SGD", L"Pillar times (year fractions) or dates", L"Discount factors" },
    { L"CurveDF",   L"QQQ",     L"CurveDF",   L"curve,t_or_dates",          L"1", L"NTULib Add-In", L"", L"",
      L"Discount factor(s) from a curve handle.",
      L"Curve handle from Curve()", L"Year fraction(s) or date(s)" },
    { L"CurveZero", L"QQQ",     L"CurveZero", L"curve,t_or_dates",          L"1", L"NTULib Add-In", L"", L"",
      L"Continuously compounded zero rate(s) from a curve handle.",
      L"Curve handle from Curve()", L"Year fraction(s) or date(s)" },
    { L"CurveFwd",  L"QQBB",    L"CurveFwd",  L"curve,t1,t2",               L"1", L"NTULib Add-In", L"", L"",
      L"Continuously compounded forward rate between t1 and t2.",
      L"Curve handle from Curve()", L"Start (year fraction or date)", L"End (year fraction or date)" },
    { L"CurvePV",   L"QQQQ",    L"CurvePV",   L"curve,cf_times,cf_amounts", L"1", L"NTULib Add-In", L"", L"",
      L"Present value of cash flows discounted off a curve.",
      L"Curve handle from Curve()", L"Cash flow times or dates", L"Cash flow amounts" },
    { L"BSCurve",   L"QBBBBJQ", L"BSCurve",   L"S,K,T,sigma,isCall,curve",  L"1", L"NTULib Add-In", L"", L"",
      L"Black-Scholes price discounting off a yield curve.",
      L"Spot price", L"Strike price", L"Expiry (year fraction or date)", L"Volatility", L"1 for call, 0 for put", L"Curve handle from Curve()" },

   Type codes: Q = XLOPER12 (values only), B = double, J = int.
   Do NOT add '$' (thread-safe): the object store and return buffers are shared.
   Note: PV is a built-in Excel function, hence the name CurvePV.
   ==================================================================== */