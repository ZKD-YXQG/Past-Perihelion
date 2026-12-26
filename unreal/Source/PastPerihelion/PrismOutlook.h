// SPDX-License-Identifier: MIT
#pragma once
#include "PrismTide.h"

namespace PP7 {
// Preview the real ten-minute watch clock in isolation. A decision belongs
// to the player, so the calculation stops before any new choice is made.
struct Outlook {
    struct Point {
        float Charge,Temp,Storm,Water,Meals;
    };
    static constexpr int Limit=21*Hours;
    Point Time[Limit+1]{};
    Int Span=0,Window=0,FirstDark=-1,FirstCold=-1,FirstShort=-1;
    bool Decision=false,Terminal=false,Offline=false;
    float MinCharge=0,MinTemp=0;
    explicit Outlook(State s,Int heater){
        if(heater>=0&&heater<=2)s.Heater=heater;
        Window=std::min(Limit,std::min(s.Warning(),std::max(0,TrialHours*Hours-s.Clock)));
        MinCharge=s.Charge;MinTemp=s.Temp;
        const bool wasOn=s.Lina!=0;
        for(int i=0;i<=Window;++i){
            Span=i;Time[i]=Point{s.Charge,s.Temp,s.StormAt(s.Hour()),s.Water,s.Meals};
            MinCharge=std::min(MinCharge,s.Charge);MinTemp=std::min(MinTemp,s.Temp);
            if(FirstDark<0&&s.Charge<.01f)FirstDark=i;
            if(FirstCold<0&&s.Temp< -4.f)FirstCold=i;
            if(FirstShort<0&&(s.Water<.01f||s.Meals<.01f))FirstShort=i;
            Decision=s.Command!=NoDecision;Terminal=s.Finish!=Playing;Offline=wasOn&&!s.Lina;
            if(!s.Started||Decision||Terminal||Offline||i==Window)break;
            s.Tick();
        }
    }
};
} // namespace PP7
