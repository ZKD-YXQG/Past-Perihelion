// SPDX-License-Identifier: MIT
#pragma once
#include "PrismTide.h"

// Only acquired contours and contact times survive a stopped camera. Do
// not serialize a live frame, a pointer to a unit or a past visibility flag.
namespace PP7 {
struct OpticalSource {
    float X=0, Y=0, Radius=0; // metres, in the wreck's local tangent plane
    Int Actor=-1;
    bool Contains(float x,float y)const{
        return Radius>0 && (x-X)*(x-X)+(y-Y)*(y-Y)<Radius*Radius;
    }
};
struct Atlas {
    static constexpr Int Side=48;
    static constexpr float Spacing=15, OriginX=-360, OriginY=-460;
    // Survey film uses two 24-bit half rows so bit shifts are always defined.
    Int Rows[Side*2]{};
    Int Contact[Sites]{}; // tick + 1. Zero means no unit has ever seen this.
    Int ClosedBy=0;       // manual breaker lock, 1+crew id
    template<class F> void Fields(F& v){
        for(auto& w:Rows)v(w);
        for(auto& t:Contact)v(t);
        v(ClosedBy);
    }
    bool Valid(const State& s)const{
        if(ClosedBy<0||ClosedBy>Rook)return false;
        if(ClosedBy && (!s.Started||!s.A[ClosedBy-1].Awake||!s.D[Switchyard].Tier))return false;
        for(auto w:Rows)if(w<0||w>0x00ffffff)return false;
        for(auto t:Contact)if(t<0||std::int64_t(t)>std::int64_t(std::max(0,s.Clock))+1)return false;
        return true;
    }
    bool Charted(Int x,Int y)const{
        return x>=0&&x<Side&&y>=0&&y<Side&&(Rows[y*2+x/24]&(1<<(x%24)))!=0;
    }
    bool Known(Int k)const{return ValidSite(k)&&(k==Berths||Contact[k]);}
    bool Current(const State& s)const{return ClosedBy!=0&&s.On(Switchyard);}
    bool Stable(const State& s)const{return Current(s)&&s.Has(Power);}
    float Strength(const State& s)const{
        if(!Current(s))return .17f;
        if(!s.Has(Power))return .52f;
        return s.On(Array)&&s.Has(Compute)?.99f:.81f;
    }
    // A corridor-isolated sleeper has no uplink. Drone range depends on
    // actual flight altitude. A pilot in the hangar is not a second drone.
    float RangeOf(const State& s,Int unit)const{
        if(!s.Started||!s.Running(unit))return 0.f;
        if(unit<Rook&&unit!=s.First&&!s.Intact(Passage))return 0.f;
        if(unit==Pilot&&s.AirTime)return 0.f;
        const float optical=unit>=Rook?42.f:unit==Geologist?37.f:32.f;
        const float weather=s.StormAt(s.Hour());
        return (optical+35.f*Strength(s))*(1.f-weather*(s.Has(Deflection)?.19f:.38f));
    }
    void Observe(const State& s,const OpticalSource& src){
        if(!(src.Radius>0.f)||src.Radius>300.f||!std::isfinite(src.X)||!std::isfinite(src.Y)||
           std::abs(src.X)>1200.f||std::abs(src.Y)>1200.f)return;
        const int dx=int((src.X-OriginX)/Spacing),dy=int((src.Y-OriginY)/Spacing);
        const int steps=int(src.Radius/Spacing)+2;
        for(Int y=std::max(0,dy-steps);y<=std::min(Side-1,dy+steps);++y)
            for(Int x=std::max(0,dx-steps);x<=std::min(Side-1,dx+steps);++x)
                if(src.Contains(OriginX+(x+.5f)*Spacing,OriginY+(y+.5f)*Spacing))
                    Rows[2*y+x/24]|=1<<(x%24);
        for(Int k=0;k<Sites;++k)if(src.Contains(Map[k].X*.01f,Map[k].Y*.01f))
            Contact[k]=s.Clock+1;
        if(!ClosedBy && ValidHuman(src.Actor) && s.On(Switchyard)){
            const auto& a=s.A[src.Actor];
            const float ax=src.X-Map[Switchyard].X*.01f,ay=src.Y-Map[Switchyard].Y*.01f;
            // A glimpse from a ridge cannot throw a breaker. Only a crew
            // member at the cabinet, including the first return step, can.
            if(a.Target==Switchyard && a.Out==0 && a.Awake && ax*ax+ay*ay<16.f*16.f)
                ClosedBy=src.Actor+1;
        }
    }
    void Migrate(const State& s){
        // Import only constructed circuits from an older save. No invented
        // history of exploration, and no second trip for a running bus.
        for(Int k=0;k<Sites;++k)if(s.D[k].Tier)Contact[k]=s.Clock+1;
        if(s.Started&&s.D[Switchyard].Tier&&ValidHuman(s.First))ClosedBy=s.First+1;
    }
    int Cells()const{int n=0;for(int w:Rows)n+=Bits(w);return n;}
};

// A displaced unit need not spend the promised metal for a building just to
// photograph the site. The unit travels the very same route as a work party.
inline Result CanScout(const State& s,Int id,Int target){
    if(!s.Started||s.Finish||s.Command)return InvalidState;
    if(!ValidSite(target)||target==Berths||!ValidUnit(id))return BadTarget;
    if(!s.Running(id))return NoUnit;
    const auto& u=s.A[id];
    if(u.Duty!=Idle||(id==Pilot&&s.AirTime))return Busy;
    if(id<Rook){
        if(id!=s.First&&!s.Intact(Passage))return CutOff;
        if(u.Fatigue>82.f||u.Stress>79.f)return TooTired;
    }else if(s.Threads()>=s.Capacity())return NoThreads;
    return Accepted;
}
inline Result ScoutTo(State& s,Int id,Int target){
    Result ok=CanScout(s,id,target);
    if(ok!=Accepted)return ok;
    auto& a=s.A[id];
    a.Duty=Recon;a.Target=target;a.Out=a.OutMax=std::max(1,s.Travel(id,target));
    a.Home=a.HomeMax=a.Loop=0;
    s.LogIt(Deployed,id,target);
    return Accepted;
}
}
