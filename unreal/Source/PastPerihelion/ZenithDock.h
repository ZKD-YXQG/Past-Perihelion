// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"

// Shared attachment points and landing contact datums, all in metres.
namespace M11Ferry {
inline constexpr double Plane=62.64,RestX=-129.,RestY=-497.;
inline constexpr double Shoulder=21.37,OutriggerSpan=7.94,ToeZ=1.842,JournalZ=-3.08;
inline const FVector Pads[]={{-115,-86,-13.6},{-115,86,-13.6},{98,-86,-13.6},{98,86,-13.6}};
inline FVector Footprint(int pod,int side){
    const int out=pod%2?1:-1;
    return FVector(RestX,RestY,0)+Pads[pod]+FVector(out*side*(Shoulder+OutriggerSpan),2.5*out,0.);
}
}
namespace M11Landscape {
    float Terrain(int place,float x,float y);
    double Contact(int place,double x,double y);
}
