// SPDX-License-Identifier: MIT
#pragma once
#include "PrismTide.h"

// Horizontal envelope of a completed district including its outriggers,
// pipe apron and the tier II expansion. Reserve it even while unbuilt so
// a second crew constructing a station can never bisect a live route.
// Map coordinates use the wreck's local X/Y plane in cm.
namespace PP7 {
inline bool InApron(double x,double y,double clearance=0.){
    for(int n=1;n<Sites;++n){
        const auto& p=Map[n];
        if(std::abs(x-p.X)>(n==Passage?1315.:1060.)+clearance)continue;
        const double dy=y-p.Y;
        if(dy>=-502.-clearance&&dy<=1016.+clearance)return true;
    }
    return false;
}
}
