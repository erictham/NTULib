// YieldCurve.h - discount curve object usable from any pricing function
//
// Interpolation : log-linear in DF (piecewise-flat continuous forwards)
// Extrapolation : flat forward from the last segment
// Time          : ACT/365F year fraction from 'today'
//
// Any time/date argument may be given either as a year fraction (e.g. 0.5)
// or as an Excel date serial (e.g. 46387). Values above 1000 are treated as dates.

#pragma once

#include "ObjectStore.h"

namespace ntu {

    class YieldCurve : public XLObject {
    public:
        // times: year fractions or Excel dates (strictly increasing, after today)
        // dfs  : discount factors (> 0), same length as times
        // A (t = 0, DF = 1) point is added automatically.
        YieldCurve(double today, const std::wstring& ccy,
            const std::vector<double>& times, const std::vector<double>& dfs);

        double Today() const { return today_; }
        const std::wstring& Ccy() const { return ccy_; }

        double TimeFrom(double tOrDate) const;              // -> year fraction
        double DF(double tOrDate) const;                    // 1.0 for t <= 0
        double Zero(double tOrDate) const;                  // continuously compounded
        double Fwd(double t1OrDate, double t2OrDate) const; // continuously compounded

    private:
        double LogDF(double t) const;

        double today_;
        std::wstring ccy_;
        std::vector<double> t_;     // pillar times, t_[0] = 0
        std::vector<double> lnDf_;  // log DFs,      lnDf_[0] = 0
    };

    // For use in other C++ files: returns nullptr if the handle is not a curve
    inline std::shared_ptr<YieldCurve> GetCurve(LPXLOPER12 handle)
    {
        return GetObject<YieldCurve>(handle);
    }

} // namespace ntu