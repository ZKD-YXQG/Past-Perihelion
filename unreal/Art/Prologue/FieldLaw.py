"""Geometry of the four-coil deflection test and grazing contacts, metres."""
# SPDX-License-Identifier: MIT
import math
half=286.
PROFILE=(182.,200.,13.,74.,143.,65.,93.)
def band(x):
    fore,spread,up,beam,grow,rise,ridge=PROFILE
    # Widen at the deployed port and starboard radiators. Fore and aft
    # protection stay close to their respective attitude nozzles.
    lift=math.exp(-((x+fore)/spread)**2)
    span=math.sqrt(max(0.,1.-(abs(x)/half)**4))
    return (up*lift,span*(beam+grow*lift),span*(rise+ridge*lift))
def port(x,z,standoff=0.):
    up,beam,depth=band(x)
    assert depth>abs(z-up)
    return -beam*math.sqrt(1.-((z-up)/depth)**2)-standoff
def emit():
    # Generate the runtime formula from this file, no lookup textures.
    fore,spread,up,beam,grow,rise,ridge=PROFILE
    # Both compilers evaluate the probe locations in double precision.
    return ('''// SPDX-License-Identifier: MIT
// Generated from Art/Prologue/FieldLaw.py. Units are metres.
#pragma once
#include "CoreMinimal.h"
namespace RelayField {
inline constexpr double Half=%s;
inline FVector Meridional(double x,double a){
    double lift=FMath::Exp(-FMath::Square((x+%s)/%s));
    double span=FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(FMath::Square(x/Half))));
    return {x,-FMath::Cos(a)*span*(%s+%s*lift),%s*lift+FMath::Sin(a)*span*(%s+%s*lift)};
}
}
'''%(half,fore,spread,beam,grow,up,rise,ridge))
if __name__=='__main__':
    from pathlib import Path
    (Path(__file__).resolve().parents[2]/'Source/PastPerihelion/RelayCanopy.h').write_bytes(emit().encode('utf8'))
