// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// The recorder on the isolated emergency bus and the dock sequencer do
// not depend on the HUD, simulation speed, renderer or selected language.
namespace PP7::Commissioning {
constexpr int Banks=9, Systems=4;
constexpr float Battery=30.f;
constexpr double Duration[3]={7.10,9.38,7.73};
constexpr float Step(float a,float b,float t) {
    const float u=t<=a?0.f:t>=b?1.f:(t-a)/(b-a);
    return u*u*(3.f-2.f*u);
}
constexpr float Limit(float f){return f<0.f?0.f:f>1.f?1.f:f;}
constexpr float Envelope(float t,float a,float b,float attack=.24f,float release=.19f){
    return Step(a,a+attack,t)*(1.f-Step(b-release,b,t));
}
struct Check {
    std::int32_t Running=-1; // The last completed row remains accessible via Journey::Readout.
    double Elapsed=0.;
    double ReserveUsed=0.;
    std::int32_t Closing=0;
    template<class F> void Fields(F& v){v(Running,Elapsed,ReserveUsed,Closing);}
    bool Valid(bool check,bool safing) const {
        if(!std::isfinite(Elapsed)||!std::isfinite(ReserveUsed)||Elapsed<0||ReserveUsed<0||ReserveUsed>Battery)return false;
        if(Running< -1||Running>2||Closing<0||Closing>1)return false;
        if(Running>=0&&(!check||Elapsed>=Duration[Running]))return false;
        if(Running<0&&Elapsed!=0)return false;
        if(!safing&&(ReserveUsed>0||Closing))return false;
        return !Closing||ReserveUsed>=Battery-.56;
    }
    int Next(int done) const {
        for(int i=0;i<3;++i)if(!(done&(1<<i)))return i;
        return -1;
    }
    bool Busy() const {return Running>=0;}
    bool Begin(int id) {
        if(id<0||id>=3||Busy())return false;
        Running=id;Elapsed=0;
        return true;
    }
    int Advance(double dt) {
        if(!Busy()||!(dt>0)||!std::isfinite(dt))return -1;
        Elapsed+=dt;
        if(Elapsed+1.e-6<Duration[Running])return -1;
        int done=Running;
        Running=-1;Elapsed=0;
        return done;
    }
    // A soft power-down still has the hardware deadline. The contactor
    // opens first if the final 540 ms fade would run past the reserve.
    bool Consume(double dt) {
        if(dt>0.&&std::isfinite(dt))ReserveUsed=std::min(double(Battery),ReserveUsed+dt);
        return ReserveUsed>=Battery-1.e-6;
    }
    void Close(){Closing=1;ReserveUsed=std::max(ReserveUsed,double(Battery)-.54);}
    float Remaining()const{return float(std::max(0.,Battery-ReserveUsed));}
    float Time()const{return float(Elapsed);}
    float Frac()const{return Busy()?Limit(float(Elapsed/Duration[Running])):0.f;}
    float Window()const{return Busy()?Envelope(Time(),.12f,float(Duration[Running])-.06f,.94f,.98f):0.f;}
    float Detail()const{return Busy()?Envelope(Time(),.79f,float(Duration[Running])-.7f,.41f,.56f):0.f;}
    static constexpr float Dwell(int i){return 1.03f+.492f*i;}
    float Seal(int i)const{return Limit((Time()-Dwell(i))/1.008f);}
    // Small, reproducible variations between bulkhead leak probes, Pa/min.
    // A reading only counts when its pressure hold finishes below the limit.
    static constexpr float Leak(int i){return .24f+.062f*((i*11+3)%9);}
    float Differential(int i)const{
        float q=Seal(i);
        return 4.8f*Step(.0f,.42f,q)-Leak(i)*Step(.44f,1.f,q)*.001f;
    }
    int Sealed()const{int n=0;for(int j=0;j<Banks;++j)n+=Seal(j)>=1.f&&Leak(j)<1.f;return n;}
    static constexpr float Coil(int i){return 1.07f+.42f*i;}
    float Main(int i)const{
        if(Running!=1||i<0||i>=6)return 0;
        return .28f*Envelope(Time(),Coil(i),4.81f,.31f,.65f)+.121f*Envelope(Time(),3.57f,4.51f);
    }
    // Opposed pairs use the same nozzle IDs as the flight solver.
    // This is an unloaded induction test while the vessel is restrained.
    float Jet(int i)const{
        if(Running!=1||i<0||i>=12)return 0;
        // Each opposed pair tests equal thrust on opposite faces and
        // produces a torque couple. The inverse pulse then unloads the yoke.
        constexpr int group[]={0,1,2,2,3,3,1,0,3,3,2,2};
        const float start=4.20f+.495f*group[i];
        return .623f*Envelope(Time(),start,start+.475f,.104f,.128f);
    }
    bool CoilDone(int i)const{return Time()>=Coil(i)+.415f;}
    float Field(int ring)const {
        if(Running!=1||ring<0||ring>=4)return 0;
        return Envelope(Time(),6.22f+.274f*ring,8.53f,.29f,.53f);
    }
    float Air(int i)const{return Limit((Time()-(1.112f+1.24f*i))/1.207f);}
    int LivePlant()const{
        int n=0;for(int i=0;i<Systems;++i)n+=Air(i)>=1;
        return n;
    }
};
} // namespace PP7::Commissioning
