// SPDX-License-Identifier: MIT
// Blocking in centimetres from the rescue berth. The same marks are used by
// the character motors, the camera and the CPU-only order-of-arrival tests.
#pragma once
#include "PrismTide.h"
namespace PP7 {
struct Greeting {
    double X=0.,Y=0.,FaceX=0.,FaceY=-1.;
    int LookAt=-1;
    float WaveAt=-1.f;
    bool Present=false;
};
inline int AfterRevival(const State& s){
    if(!s.Intact(Passage))return 0;
    return s.AwakeCount()==3?2:s.AwakeCount()==2?1:0;
}
struct Gathering {
    Greeting Mark[3];
    int Last=-1,Count=0;
    Gathering()=default;
    explicit Gathering(const State& s,double t){
        const int first=s.First;
        if(first<Mechanic||first>Pilot||!s.A[first].Awake)return;
        // Newest wake first. The manifest is the authoritative fallback
        // when a long-running command log no longer contains an early wake.
        int order[3]={first,-1,-1};Count=1;
        int newest=-1;
        for(int j=0;const auto* line=s.Entry(j);++j){
            if(line->Code==Awakened&&line->A>=0&&line->A<3&&line->A!=first&&s.A[line->A].Awake){
                newest=line->A;break;
            }
        }
        for(int i=0;i<3;i++)if(i!=first&&i!=newest&&s.A[i].Awake)order[Count++]=i;
        if(newest>=0)order[Count++]=newest;
        Last=order[Count-1];
        auto arrive=[t](double start,double duration){
            // Short start and stop ramps with a long constant-speed walk.
            const double u=std::clamp((t-start)/duration,0.,1.);
            constexpr double ramp=.163;
            if(u<ramp)return .5*u*u/(ramp*(1.-ramp));
            if(u>1.-ramp)return 1.-.5*(1.-u)*(1.-u)/(ramp*(1.-ramp));
            return (u-.5*ramp)/(1.-ramp);
        };
        if(Count==1){
            const auto p=arrive(.08,1.93);
            Mark[first]={-109.+94.*p,-302.-103.*p,.7,-.65,-1,-1.f,true};
            return;
        }
        const bool three=Count==3;
        const double approach=arrive(.12,2.47);
        for(int k=0;k<2;k++){
            const double sign=k?1.:-1.;
            const double q=arrive(.16+.29*k,2.12);
            const bool answer=three&&t>4.36+.26*k;
            // The two waiting people make room for the new arrival.
            const int target=three&&!answer?Last:order[1-k];
            Mark[order[k]]={sign*(three?131.:105.+188.*(1.-q)),
                three?-461.+18.*k:-412.+26.*k+28.*(1.-q),
                -sign,three&&!answer?1.62-.73*approach:-.17,
                target,k?(three?4.32f:3.26f):2.08f,true};
        }
        if(three){
            const double turn=arrive(2.61,1.24);
            Mark[Last]={-4.+4.*approach,-52.-234.*approach,-.21+.68*turn,-1.,
                        turn<.5?order[0]:order[1],3.07f,true};
        }
    }
};
} // namespace PP7
