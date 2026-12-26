// SPDX-License-Identifier: MIT
#pragma once
#include "PrismTide.h"

namespace PP7 {
enum Phase : Int {
    Atrium, YardFilm, Checklist, Pilotage, SleepFilm, Destination, Handoff, RingFilm,
    AwakeCore, FlareFilm, LastBurn, HullFilm, Safing, DescentFilm, SelfCheck, Field, Lattice, Phases
};
constexpr Int ReelOf(Int phase){
    return phase==YardFilm?0:phase==SleepFilm?1:phase==RingFilm?2:phase==FlareFilm?3:
        phase==HullFilm?4:phase==DescentFilm?5:-1;
}
constexpr float ClipDuration[6]={21,47,60,26,22,51};
constexpr Int NextAfterReel[6]={Checklist,Destination,AwakeCore,LastBurn,Safing,SelfCheck};
constexpr Int RadarOrder[4]={1,2,0,2};
struct Journey {
    Int PhaseId=Atrium, Readout=0, Marks=0, Shore=0, Rank=0, Track=0, Sector=0;
    Int Disarmed=0, Attempt=0, Interlocks=0, Retries=0;
    float Yaw=0,Pitch=0,YawSpeed=0,PitchSpeed=0,Lock=0,Seconds=0,Throttle=.22f;
    float Bank=0, Distance=0;
    State S;
    template<class F> void Fields(F& v){
        v(PhaseId,Readout,Marks,Shore,Rank,Track,Sector,Disarmed,Attempt,Interlocks,Retries,
            Yaw,Pitch,YawSpeed,PitchSpeed,Lock,Seconds,Throttle,Bank,Distance);
        S.Fields(v);
    }
    bool IsFlight()const{return PhaseId==Pilotage||PhaseId==LastBurn;}
    bool IsSurface()const{return PhaseId==Field||PhaseId==Lattice;}
    bool Emergency()const{return PhaseId==LastBurn;}
    bool Valid()const{
        if(PhaseId<0||PhaseId>=Phases||Marks<0||Marks>7||Shore<0||Shore>1||Rank<0||Rank>3||Track<0||Track>3
           ||Sector<0||Sector>2||Disarmed<0||Disarmed>4||Interlocks<0||Interlocks>3||Readout<0||Readout>=3
           ||Retries<0||Retries>10000||Attempt<0||Attempt>1)return false;
        for(float f:{Yaw,Pitch,YawSpeed,PitchSpeed,Lock,Seconds,Throttle,Bank,Distance})
            if(!std::isfinite(f)||std::abs(f)>1.e7f)return false;
        if(std::abs(Yaw)>31||std::abs(Pitch)>24||Lock<0||Lock>1.1f||Seconds<0||Throttle<0||Throttle>1.01f)return false;
        if(IsSurface()&&(!S.Valid()||(PhaseId==Lattice&&!S.Started)))return false;
        return true;
    }
    void Change(Int next){
        PhaseId=next;Lock=Seconds=0;Attempt=0;
        if(IsFlight()){
            Yaw=Pitch=YawSpeed=PitchSpeed=Bank=Distance=0;Throttle=Emergency()?.82f:.21f;Track=0;
        }
        if(next==SelfCheck)S.Start(Shore,Rank);
    }
    float AimYaw()const{
        constexpr float y[4]={-11,12.5f,3,3};
        return Emergency()?(Shore?-14.5f:12.5f):y[Track];
    }
    float AimPitch()const{
        constexpr float p[4]={6,4.5f,-7,-7};
        return Emergency()?(Shore?-6.f:-10.f):p[Track];
    }
    float Radius()const{return Emergency()?2.8f:3.34f;}
    float Error()const{
        float dx=AimYaw()-Yaw,dy=AimPitch()-Pitch;
        return std::sqrt(dx*dx+dy*dy);
    }
    float Deadline()const{return 35.f+9.f*Range(float(Retries),0,4);}
    bool Inside()const{return Error()<Radius();}
    bool FlyingComplete()const{return Track>=(Emergency()?1:3);}
    // y>0 means nose up. The throttle and attitude are independent. An aid can
    // trim the last few degrees or replay a missed emergency without a hard reset.
    bool Steer(float dt,float x,float y,bool thrust,bool assist){
        if(!IsFlight()||Attempt||FlyingComplete())return false;
        dt=Range(dt,0,.083333f);
        Seconds+=dt;
        if(Emergency()&&Seconds>Deadline()){Attempt=1;Lock=0;return false;}
        const float control=assist?.48f:1.f;
        auto approach=[dt](float value,float target,float inverseTime){
            return value+(target-value)*(1.f-std::exp(-dt*inverseTime));
        };
        float magnitude=Emergency()?17.6f:15.7f;
        float sx=Range(x,-1,1)*magnitude*control,sy=Range(y,-1,1)*magnitude*control;
        if(assist){
            sx+=Range((AimYaw()-Yaw)*1.66f,-11,11);
            sy+=Range((AimPitch()-Pitch)*1.66f,-11,11);
        }else if(Inside()&&x==0&&y==0){
            sx=(AimYaw()-Yaw)*.78f;sy=(AimPitch()-Pitch)*.78f;
        }
        YawSpeed=approach(YawSpeed,sx,6.7f);PitchSpeed=approach(PitchSpeed,sy,6.7f);
        Yaw=Range(Yaw+YawSpeed*dt,-29,29);Pitch=Range(Pitch+PitchSpeed*dt,-21,21);
        Bank=approach(Bank,YawSpeed*.87f,3.38f);
        Throttle=approach(Throttle,thrust||assist?1.f:Emergency()?.39f:.18f,4.74f);
        Distance+=dt*(.19f+.826f*Throttle);
        bool close=Inside()&&Throttle>.65f&&(thrust||assist);
        Lock=Range(Lock+dt*(close?(Emergency()?.585f:1.0f):-1.54f),0,1);
        if(Lock>=1.f){
            ++Track;Lock=0;
            if(!Emergency()&&!assist)Rank=std::min(3,Rank+1);
            return true;
        }
        return false;
    }
    bool Hit(Int sector){
        if(PhaseId!=AwakeCore||Disarmed>=4||sector<0||sector>=3)return false;
        Sector=sector;
        if(RadarOrder[Disarmed]!=sector)return false;
        ++Disarmed;return true;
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
