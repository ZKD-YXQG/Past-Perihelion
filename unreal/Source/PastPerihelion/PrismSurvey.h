// SPDX-License-Identifier: MIT
#pragma once
#include "PrismTide.h"

namespace PP7 {
inline float SunHeight(float localHour){
    // The simulation starts at 05:00. The warmest air follows solar noon by two hours.
    return std::clamp(.274f-.771f*std::cos(localHour*.261799388f),.018f,1.f);
}

// Follow a single outbound, observation and return flight. Calculate the
// launch pad from saved dispatch times, even if the hangar was completed
// or disabled mid-flight. No new fields in existing save files.
struct SurveyArc{
    Int Pad;
    double Phase, Along, Clearance, Turn;
};
inline SurveyArc SurveyPath(const State& s,double remainder){
    const bool fast=s.NextFlight-s.Clock<8*Hours;
    const double duration=fast?5.:9.;
    const double t=std::clamp(1.-(s.AirTime-remainder)/duration,0.,1.);
    const auto smooth=[](double x){
        const double a=std::clamp(x,0.,1.);
        return a*a*(3.-2.*a);
    };
    const double leg=std::min(t,1.-t);
    const double cruise=smooth((leg-.065)/.362);
    const double altitude=smooth(leg/.142)*(1.-.617*smooth((leg-.339)/.133));
    return {fast&&s.FlyTo!=Hangar?Hangar:Berths,t,cruise,altitude,smooth((t-.415)/.17)};
}
}
