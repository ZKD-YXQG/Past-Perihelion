// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"

// KeplerStations.py, centimetres. The UE rotator's roll is the negative of
// Blender X rotation. The six non-breakaway roots are baked into ArkFlight.
namespace KeplerWing {
    inline constexpr double Pitch[] = {.638,.428,.217};
    inline constexpr double Stride = 1355.9;
    inline FVector Root(){return {-14920.,-4260.,2270.};}
    inline FVector FromRoot(int32 Lane,int32 Station){
        const double Length=Stride*Station;
        return {1850.*Lane-675.*Station,-Length*FMath::Cos(Pitch[Lane]),Length*FMath::Sin(Pitch[Lane])};
    }
    inline FQuat Roll(int32 Lane){
        return FRotator(0.,0.,FMath::RadiansToDegrees(Pitch[Lane])).Quaternion();
    }
}
