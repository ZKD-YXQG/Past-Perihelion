// SPDX-License-Identifier: MIT
// Generated from Art/Prologue/FieldLaw.py. Units are metres.
#pragma once
#include "CoreMinimal.h"
namespace RelayField {
inline constexpr double Half=286.0;
inline FVector Meridional(double x,double a){
    double lift=FMath::Exp(-FMath::Square((x+182.0)/200.0));
    double span=FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(FMath::Square(x/Half))));
    return {x,-FMath::Cos(a)*span*(74.0+143.0*lift),13.0*lift+FMath::Sin(a)*span*(65.0+93.0*lift)};
}
}
