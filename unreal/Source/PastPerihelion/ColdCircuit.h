#pragma once
// Shared rules for the 07 cold store. The damaged heater exceeds the reserve on
// its own. The coolant pump and door must remain on the same three-unit bus.
namespace PPCold {
    constexpr int Pump=1, Heater=2, Door=4, Capacity=3, Target=96, Low=74, High=110;
    constexpr int Demand(int Links){
        return (Links&Pump?2:0)+(Links&Heater?4:0)+(Links&Door?1:0);
    }
    constexpr bool Live(int Links){
        return Links>=0 && Links<8 && (Links&(Door|Pump))==(Door|Pump) && Demand(Links)<=Capacity;
    }
    constexpr int Nudge(int P,int Key){
        int V=Key==1?P+7:Key==2?P-4:P;
        return V<Low?Low:V>High?High:V;
    }
    constexpr bool Valid(int Aux,int Links,int P,int History){
        return Aux>=0 && Aux<=3 && Links>=0 && Links<8 && (Aux>=2 || Links==0) &&
            (Aux!=3 || Live(Links)) && (Aux==3 || P==86) && P>=Low && P<=High &&
            History>=0 && History<=3;
    }
}
