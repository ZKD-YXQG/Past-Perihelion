// SPDX-License-Identifier: MIT
#pragma once
#include "PrismTide.h"
#include "PrismInertia.h"

namespace PP7 {
enum Phase : Int {
    Atrium, YardFilm, Checklist, Pilotage, SleepFilm, Destination, Handoff, RingFilm,
    LegacyIntercept, FlareFilm, LastBurn, HullFilm, Safing, DescentFilm, SelfCheck, Field, Lattice, Phases
};
constexpr Int ReelOf(Int phase){
    return phase==YardFilm?0:phase==SleepFilm?1:phase==RingFilm?2:phase==FlareFilm?3:
        phase==HullFilm?4:phase==DescentFilm?5:-1;
}
constexpr float ClipDuration[6]={90,56,64,28,25,55};
constexpr Int NextAfterReel[6]={Checklist,Destination,FlareFilm,LastBurn,Safing,SelfCheck};
// Save slot 8 was the old manual shield diversion. The two films now play back to back.
constexpr Int ResumePhase(Int phase){return phase==LegacyIntercept?FlareFilm:phase;}
// The intended orbit crosses the temperate belt. The unpowered descent
// can end on either side of the northern shelf break. Keep the original
// single int32 field: 0 and 1 map old saves onto representative sites.
struct ImpactSite {
    static constexpr Int Band=12*60, Meridians=360*60, Count=Band*2*Meridians;
    Int north, east;
    constexpr Int Shelf() const {return north<60*60?1:0;}
    static constexpr ImpactSite Decode(Int stored){
        if(stored==0)return {61*60+4,32*60+15};
        if(stored==1)return {53*60+41,-21*60-9};
        const Int index=stored-2;
        return {48*60+index%(Band*2),index/(Band*2)-180*60};
    }
};
struct Journey {
    constexpr ImpactSite Impact()const{return ImpactSite::Decode(Shore);}
    void BeginVoyage(std::uint32_t noise){Shore=2+Int(noise%ImpactSite::Count);}
    Int PhaseId=Atrium, Readout=0, Marks=0, Shore=0, Rank=0, Track=0, SpareA=0;
    Int SpareB=0, Attempt=0, Interlocks=0, Retries=0;
    float Yaw=0,Pitch=0,YawSpeed=0,PitchSpeed=0,Lock=0,Seconds=0,Throttle=0.f;
    float Bank=0, Distance=0;
    State S;
    Prop::Motion Rigid;
    template<class F> void Fields(F& v,bool extended=true){
        v(PhaseId,Readout,Marks,Shore,Rank,Track,SpareA,SpareB,Attempt,Interlocks,Retries,
            Yaw,Pitch,YawSpeed,PitchSpeed,Lock,Seconds,Throttle,Bank,Distance);
        S.Fields(v);
        if(extended)Rigid.Fields(v);
    }
    bool IsFlight()const{return PhaseId==Pilotage||PhaseId==LastBurn;}
    bool IsSurface()const{return PhaseId==Field||PhaseId==Lattice;}
    bool Emergency()const{return PhaseId==LastBurn;}
    bool Valid()const{
        if(PhaseId<0||PhaseId>=Phases||Marks<0||Marks>7||Shore<0||Shore>=ImpactSite::Count+2||Rank<0||Rank>3||Track<0||Track>3
           ||SpareA<0||SpareA>2||SpareB<0||SpareB>4||Interlocks<0||Interlocks>3||Readout<0||Readout>=3
           ||Retries<0||Retries>10000||Attempt<0||Attempt>1)return false;
        for(float f:{Yaw,Pitch,YawSpeed,PitchSpeed,Lock,Seconds,Throttle,Bank,Distance})
            if(!std::isfinite(f)||std::abs(f)>1.e7f)return false;
        if(std::abs(Yaw)>31||std::abs(Pitch)>24||Lock<0||Lock>1.1f||Seconds<0||Throttle<0||Throttle>1.01f)return false;
        if(!Rigid.Valid()||std::abs(YawSpeed)>20||std::abs(PitchSpeed)>20||std::abs(Bank)>28)return false;
        if(IsSurface()&&(!S.Valid()||(PhaseId==Lattice&&!S.Started)))return false;
        return true;
    }
    void Change(Int next){
        PhaseId=next;Lock=Seconds=0;Attempt=0;
        if(IsFlight()){
            Yaw=Pitch=YawSpeed=PitchSpeed=Bank=Distance=Throttle=0;Track=0;Rigid={};
        }
        if(next==Safing){
            Throttle=YawSpeed=PitchSpeed=0;
            Rigid={};
        }
        if(next==SelfCheck)S.Start(Impact().Shelf(),Rank);
    }
    float AimYaw()const{
        constexpr float y[4]={-11,12.5f,3,3};
        return Emergency()?(Impact().Shelf()?-14.5f:12.5f):y[Track];
    }
    float AimPitch()const{
        constexpr float p[4]={6,4.5f,-7,-7};
        return Emergency()?(Impact().Shelf()?-6.f:-10.f):p[Track];
    }
    float Radius()const{return Emergency()?2.8f:3.34f;}
    float Error()const{
        float dx=AimYaw()-Yaw,dy=AimPitch()-Pitch;
        return std::sqrt(dx*dx+dy*dy);
    }
    float Deadline()const{return 35.f+9.f*Range(float(Retries),0,4);}
    bool Inside()const{return Error()<Radius();}
    bool FlyingComplete()const{return Track>=(Emergency()?1:3);}
    bool Settled()const{return Inside()&&std::abs(YawSpeed)<.92f&&std::abs(PitchSpeed)<.92f;}
    float StopYaw()const{return Yaw+float(Prop::Motion::Stop(YawSpeed,Prop::MaxYaw*Prop::Motion::Authority(Emergency())));}
    float StopPitch()const{return Pitch+float(Prop::Motion::Stop(PitchSpeed,Prop::MaxPitch*Prop::Motion::Authority(Emergency())));}
    bool Steer(float dt,float x,float y,bool thrust,bool assist){
        if(!IsFlight()||Attempt||FlyingComplete()||!(dt>0))return false;
        dt=Range(dt,0,.25f);
        x=Range(x,-1,1);y=Range(y,-1,1);
        const int steps=std::max(1,int(std::ceil(dt*120.f-.00001f)));
        const float h=dt/steps;
        for(int n=0;n<steps;++n){
            Seconds+=h;
            if(Emergency()&&Seconds>Deadline()){
                Attempt=1;Lock=Throttle=0;
                for(auto& valve:Rigid.Valve)valve=0;
                return false;
            }
            const bool boost=thrust||(assist&&Inside());
            Rigid.Tick(h,x,y,boost,assist,Emergency(),Inside(),AimYaw(),AimPitch(),
                       Yaw,Pitch,Bank,YawSpeed,PitchSpeed,Throttle);
            Distance=float(std::min(Rigid.Position.Norm(),1.e6));
            const bool close=Settled()&&Throttle>(Emergency()?.45f:.59f)&&boost;
            Lock=Range(Lock+h*(close?(Emergency()?.61f:.88f):-1.33f),0,1);
            if(Lock>=1.f){
                ++Track;Lock=0;
                if(!Emergency()&&!assist)Rank=std::min(3,Rank+1);
                return true;
            }
        }
        return false;
    }
};
struct Router {
    Int Values[3]={},Goal[3]={};
    void Begin(Int id){
        for(Int i=0;i<3;++i)Goal[i]=(id*3+i*2+(id>>i))%4;
        for(Int i=0;i<3;++i)Values[i]=Goal[i];
        // Always solvable, including when manual reset is requested.
        Press(id%3);Press((id+1)%3);
        if(id&1)Press((id+1)%3);
        if(id>2)Press((id+2)%3);
    }
    void Press(Int k){
        if(k<0||k>=3)return;
        Values[k]=(Values[k]+1)%4;
        if(k<2)Values[k+1]=(Values[k+1]+1)%4;
    }
    bool Ready()const{
        return Values[0]==Goal[0]&&Values[1]==Goal[1]&&Values[2]==Goal[2];
    }
    Int Hint()const{for(Int i=0;i<3;++i)if(Values[i]!=Goal[i])return i;return -1;}
};
}
