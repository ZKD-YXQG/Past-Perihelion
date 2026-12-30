// SPDX-License-Identifier: MIT
// Deterministic reference player for the standalone rules and editor watches.
// The supplied function must issue an actual order, at the normal price.
#pragma once
#include "PrismTide.h"
namespace PP7 {
template<class F> void ReferenceOrders(const State& x,bool companion,F dispatch){
    for(int who:{Rook,Wren,Kite,Mechanic,Geologist,Pilot}){
        if(!x.Running(who)||x.A[who].Duty||x.A[who].Fatigue>68||(who==Kite&&companion))continue;
        auto send=[&](Int j,Int action){
            if(x.JobsAt(j))return false;
            if(x.D[j].Job)action=x.D[j].Job;
            return x.Eligible(who,j,action)==Accepted&&dispatch(who,j,action);
        };
        if(!x.D[Switchyard].Tier&&send(Switchyard,Build))continue;
        if(!x.D[Breakers].Tier&&send(Breakers,Build))continue;
        if(x.Meals<7&&send(Stores,x.D[Stores].Tier?Collect:Build))continue;
        if(!x.D[Melt].Tier&&send(Melt,Build))continue;
        if(x.Metal<12&&send(Breakers,Collect))continue;
        if(!x.D[Thermion].Tier&&send(Thermion,Build))continue;
        if(x.D[Switchyard].Tier==1&&send(Switchyard,Expand))continue;
        bool tasked=false;
        for(int j:{Thermion,Melt,Garden,Geothermal,Relay,Forecast,Hangar,Causeway,Battery,Shelf})
            if(x.D[j].Wear>69&&send(j,Patch)){tasked=true;break;}
        if(tasked)continue;
        if(x.Metal<19&&send(Breakers,Collect))continue;
        for(int j:{Passage,Array,Shelf,Garden,Geothermal,Forecast,Hangar,Relay,Battery,Recorder,Causeway}){
            if(!x.D[j].Tier&&send(j,Build)){tasked=true;break;}
        }
        if(tasked)continue;
        if(x.Metal<28&&send(Shelf,Collect))continue;
        for(int j:{Thermion,Garden,Geothermal,Melt,Hangar,Relay})if(x.D[j].Tier==1&&send(j,Expand)){tasked=true;break;}
        if(tasked)continue;
        if(x.ToFront()>0&&x.ToFront()<11*Hours)
            for(int j:{Thermion,Garden,Geothermal,Melt})if(x.D[j].Shield<4&&send(j,Reinforce))break;
    }
}
}
