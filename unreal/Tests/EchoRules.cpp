// SPDX-License-Identifier: MIT
#include "PrismJourney.h"
#include "PrismSurvey.h"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>
namespace P=PP7;

static void require(bool ok,const char* where){
    if(!ok){std::cerr<<"FAILED / "<<where<<'\n';std::exit(2);}
}
int main(){
    for(int first:{0,1,2}){
        P::Journey j;
        j.BeginVoyage(3021u+first);
        j.Change(P::SelfCheck);
        j.Change(P::Field);
        auto& s=j.S;
        auto& a=j.Optics;
        require(s.Wake(first)==P::Accepted,"revive");
        require(a.RangeOf(s,P::Rook)>0&&a.RangeOf(s,(first+1)%3)==0,"no sleeper camera");
        require(!a.Known(P::Geothermal)&&!a.Current(s),"no invisible camera");
        require(!j.Identified(P::Geothermal)&&j.MinutesSinceContact(P::Geothermal)==-1,"no discovery on boot");
        require(!j.Identified(-1)&&!j.Identified(P::Sites)&&j.Identified(P::Switchyard),"only identified bearings");
        {
            auto recorded=j;
            auto& site=P::Map[P::Geothermal];
            recorded.Optics.Observe(recorded.S,{site.X*.01f,site.Y*.01f,2,P::Rook});
            require(recorded.Identified(P::Geothermal)&&recorded.MinutesSinceContact(P::Geothermal)==0,"live source");
            recorded.S.Clock+=P::Hours*26+2;
            require(recorded.MinutesSinceContact(P::Geothermal)==1580,"age across day 2");
        }
        const float metal=s.Metal;
        require(P::ScoutTo(s,P::Rook,P::Switchyard)==P::Accepted,"scout");
        require(P::ScoutTo(s,P::Rook,P::Melt)==P::Busy,"double dispatch");
        require(s.JobsAt(P::Switchyard)==0&&s.D[P::Switchyard].Job==P::Idle,"no side effect");
        require(s.Threads()==1&&s.Metal==metal,"thread but no metal");
        s.Tick();
        const auto out=s.A[P::Rook].Out;
        require(out>0&&s.Recall(P::Rook)==P::Accepted,"recall");
        s.Tick();
        require(s.A[P::Rook].Duty==P::Idle,"short return");
        s.D[P::Switchyard].Tier=1;
        a.Observe(s,{-48.5f,-56.8f,37,P::Rook});
        require(a.Known(P::Switchyard)&&!a.ClosedBy,"no remote switch");
        require(P::ScoutTo(s,first,P::Switchyard)==P::Accepted,"crew breaker");
        a.Observe(s,{-48.5f,-56.8f,42,first});
        require(!a.ClosedBy,"not on arrival");
        for(int i=0;i<20&&s.A[first].Out;++i){
            s.Tick();if(s.Command==P::Wires)require(s.Resolve(true)==P::Accepted,"wiring decision");
            require(j.Valid(),"outbound slot");
        }
        require(!s.A[first].Out,"completed route");
        require(s.RemoteReady(first)!=P::Accepted,"survey cannot grant coupling bonus");
        a.Observe(s,{-.2f,-56.f,89,first});
        require(!a.ClosedBy,"no long reach");
        a.Observe(s,{-48.5f,-56.8f,42,first});
        require(a.ClosedBy==first+1&&a.Current(s)&&!a.Stable(s),"one technician");
        const int visited=a.Cells(),last=a.Contact[P::Switchyard];
        require(visited>0&&visited<300,"local coverage");
        s.Tick();require(s.A[first].Duty==P::Return,"return step");
        for(int n=0;n<10;++n)s.Tick();
        a.Observe(s,{12.21f,-20.4f,17,-1});
        require(a.Contact[P::Switchyard]==last&&!a.Known(P::Causeway),"stale not refreshed");
        require(s.Connect(P::Power)==P::Accepted&&a.Stable(s)&&j.Valid(),"relinked");
        require(a.RangeOf(s,P::Wren)>0,"power expands the sensor network");
        std::vector<unsigned char> bytes;
        auto append=[&](auto& item){auto* v=reinterpret_cast<unsigned char*>(&item);bytes.insert(bytes.end(),v,v+sizeof(item));};
        auto save=[&](auto&... vals){(append(vals),...);};
        j.Fields(save,true,true);
        size_t off=0;
        auto read=[&](auto& item){require(off+sizeof(item)<=bytes.size(),"slot bounds");std::memcpy(&item,bytes.data()+off,sizeof(item));off+=sizeof(item);};
        auto load=[&](auto&... vals){(read(vals),...);};
        P::Journey clone;
        clone.Fields(load,true,true);
        require(clone.Valid()&&clone.Optics.Cells()==a.Cells()&&clone.Optics.ClosedBy==a.ClosedBy&&off==bytes.size(),"703 resume");
        clone.Optics.Rows[0]=-1;require(!clone.Valid(),"corrupt map");
        clone=j;clone.Optics.Contact[P::Melt]=s.Clock+3;require(!clone.Valid(),"future observation");
        P::Atlas old;old.Migrate(s);
        require(old.Current(s)&&!old.Known(P::Causeway)&&old.Cells()==0,"702 migration");
    }
    for(int rate:{24,30,60,90,120,144})for(int start:{0,1,2}){
        P::Journey j;j.Shore=start;j.Change(P::LastBurn);
        int old=6;
        for(int i=0;i<rate*35&&!j.FlyingComplete();++i){
            j.Steer(1.f/rate,0,0,false,true);
            require(j.OnlineEngines()<=old&&j.Valid(),"monotonic engine loss");old=j.OnlineEngines();
        }
        require(j.FlyingComplete()&&!j.Attempt,"assist remains usable");
        j.Change(P::Safing);
        require(!j.OnlineEngines()&&j.AvailableThrust()==0,"dead after film");
    }
    P::Journey j;j.Change(P::LastBurn);
    const int states[]={6,5,4,3,2,1,0};
    int k=0;
    for(float seconds:{0.f,1.3f,3.6f,6.f,10.f,15.f,35.f}){
        j.Seconds=seconds;
        require(j.OnlineEngines()==states[k++],"fault timing");
        const auto f=j.Rigid.Read(1.,seconds);
        require(std::abs(f.Force.X/1.204e9-j.AvailableThrust())<.00001,"load matches display");
        if(k==2)require(f.Moment.Norm()>1.e9,"fault changes torque");
    }
    std::cout<<"ECHO_RULES_OK / 3 starts, 18 approaches, 6 losses, scan, recall, stale contact, manual breaker, 702 and 703\n";
}
