// SPDX-License-Identifier: MIT
#include "PrismJourney.h"
#include <cstdio>
#include <vector>
#include <cstring>
#include <limits>
#include <cstdlib>
#include <random>
using namespace M11;
static I Returns=0;
[[noreturn]] void Fail(const char* what,int line,const Network& n){
    std::fprintf(stderr,"Line %d %s stage %d day %d online %d site %d mode %d xyz %.2f %.2f %.2f gap %.3f speed %.2f bump %d\n",
        line,what,n.Stage,n.Day,n.Online(),n.Site,n.Car.Frame,n.Car.X,n.Car.Y,n.Car.Z,n.Gap(),n.Car.Speed,n.Car.Bump);std::exit(4);
}
#define MUST(c) do{if(!(c))Fail(#c,__LINE__,n);}while(false)
std::vector<I> Freeze(Network n){
    std::vector<I> bits;
    auto push=[&](const auto& value){
        static_assert(sizeof(value)==sizeof(I));I word;std::memcpy(&word,&value,sizeof(word));bits.push_back(word);
    };
    auto write=[&](auto&... values){(push(values),...);};
    n.Fields(write);return bits;
}
Network Thaw(std::vector<I> bits){
    Network n;
    auto pop=[&](auto& value){MUST(!bits.empty());std::memcpy(&value,&bits.back(),sizeof(value));bits.pop_back();};
    std::reverse(bits.begin(),bits.end());
    auto read=[&](auto&... values){(pop(values),...);};
    n.Fields(read);MUST(bits.empty());return n;
}
void Execute(Network& n,I op,I arg=0){
    const auto result=n.Apply(op,arg);
    if(result!=Ok)std::fprintf(stderr,"order %d %d denied %d\n",op,arg,int(result));
    MUST(result==Ok);MUST(n.Valid());
    auto wire=Freeze(n);
    n=Thaw(wire);
    MUST(n.Valid()&&Freeze(n)==wire);
    ++Returns;
}
void Pass(Network& n){
    if(n.Stage==Docket)Execute(n,Vote,(n.Day+n.Site)%2);
}
Network Shore(I trek,I who,I kit,I cargo,bool assisted=true,I fps=40){
    Network n;n.Start(trek!=0,who,trek==1,32,64);
    for(I i=0;i<3;++i)Execute(n,Listen);
    for(I i=0;i<3;++i)Execute(n,Adapt,(kit>>i)&1);
    Execute(n,Manifest,cargo);Execute(n,Lift);
    if(assisted)Execute(n,Assist);
    for(I i=0;i<=fps*55&&n.Stage==Transfer;++i){
        Control cmd;
        if(!assisted){
            Point v=n.Hop.Error();
            cmd.Turn=Bound(v.X*2.8f,-1,1);cmd.Gas=Bound(v.Y*2.8f,-1,1);
        }
        n.Update(1.f/fps,cmd);MUST(n.Valid());
        if(i%(fps*5)==0)n=Thaw(Freeze(n));
    }
    MUST(n.Stage==Surface&&n.Hop.Cleared==7&&!n.Joined);
    return n;
}
void Pilot(Network& n,I fps,bool autoUse=true){
    if(n.NeedsEcho()){
        MUST(n.Check(Assist)==NeedEcho&&n.Check(Bind)==NeedEcho);
        if(n.Car.Frame==Heron)while(n.Clearance()<20.f)n.Update(.1f,{0,0,1,false,false});
        auto data=n.Bank[Charts];Execute(n,Sweep);Execute(n,Sweep);
        MUST(!n.NeedsEcho()&&n.Bank[Charts]==data+1);
    }
    if(n.Gap()>34.f)MUST(n.Check(Bind)==MoveCloser);
    if(!n.Car.Cruise)Execute(n,Assist);
    bool contact=false;
    for(int i=0;i<fps*130;++i){
        Control cmd;cmd.Use=!autoUse;
        contact=n.Update(1.f/fps,cmd,autoUse);
        MUST(n.Valid());if(contact)break;
    }
    MUST(contact);
}
Network Capital(){
    auto n=Shore(0,0,1,0);
    Pilot(n,60,false);
    MUST(n.Stage==Uplink&&n.Online()==1);
    Execute(n,Listen);Execute(n,Listen);
    return n;
}
void Places(){
    I routes=0;
    for(I site=0;site<Sites;++site)for(I f=0;f<Fleet;++f)for(I fps:{24,60,120}){
        Network n=Capital();
        n.Joined=All;n.Pacts=5;n.Site=site;
        n.Surveyed=0;n.Logbook[0]={};
        Execute(n,Field,f);MUST(n.Task()==Record);
        Pilot(n,fps);MUST(n.Task()==ReturnVisit);
        Pilot(n,fps);MUST(n.Task()==NoTask);
        MUST(n.Finds==n.Channel(f)&&n.Surveyed==n.Finds);
        Execute(n,TakeMap);Execute(n,Field,f);MUST(n.Task()==NoTask);
        Execute(n,Recall);MUST(n.Car.Run==0);
        ++routes;
    }
    std::printf("PORT_ROUTES %d chart and independent cache courses\n",routes);
}
void Rules(){
    auto n=Capital();
    MUST(n.Audience()==1&&n.Border()==6);
    Execute(n,Focus,5);MUST(n.Check(Dispatch)==OutOfReach&&n.Check(Field)==OutOfReach);
    Execute(n,Focus,1);Execute(n,Dispatch);MUST(n.Check(Field)==OwnCarrier);
    Execute(n,Focus,2);MUST(n.Check(Dispatch)==OwnCarrier);
    Execute(n,Shift);MUST(n.Online()==3);
    Execute(n,Field,0);
    MUST(n.Car.Frame==Petrel);Pilot(n,30);
    Execute(n,TakeMap);MUST(n.Stage==Docket&&n.Agenda==Assembly);
    Execute(n,Vote,0);
    Execute(n,Lead);Execute(n,Focus,1);MUST(n.Check(Lead)==AtCapacity);
    Execute(n,Shift);MUST(n.Forecast>0);Execute(n,Protect);
    Execute(n,Shift);MUST(!n.Storm);
    for(I site:{3,4,5}){
        Execute(n,Focus,site);Execute(n,Field,0);Pilot(n,60);
        Execute(n,TakeMap);Pass(n);
    }
    MUST(n.Joined==All&&n.Resolve()==3&&n.Audience()==Sites&&n.Population()==469);
    Execute(n,Research,Truss);Execute(n,Develop);Execute(n,Focus,0);Execute(n,Develop);
    MUST(n.IsReady());Execute(n,Rejoin);MUST(n.Agenda==Orbit);
    auto other=n;Execute(n,Vote,0);Execute(other,Vote,1);
    MUST(n.Completed()&&other.Completed()&&n.Flow()[Power]!=other.Flow()[Power]);
    auto archived=n;
    MUST(archived.Check(Commission,Lantern)==NeedsRing);
    for(I i=0;i<3;++i){
        int waited=0;
        while(archived.Check(Commission,i)!=Ok&&waited++<32)Execute(archived,Shift);
        Execute(archived,Commission,i);
        MUST(archived.Check(Commission,(i+1)%3)!=Ok);
        int shifts=0;
        while(archived.Running!=-1&&shifts++<16)Execute(archived,Shift);
        MUST(archived.Star(i)&&archived.Running==-1&&archived.DurationLeft==0);
    }
    MUST(archived.Stage==Docket&&archived.Agenda==ReplyAtDawn);
    auto alternate=archived;Execute(archived,Vote,0);Execute(alternate,Vote,1);
    MUST(archived.Answered()&&archived.Stage==Globe&&archived.Trust==100&&alternate.Answered()&&alternate.Flow()[Stock]==archived.Flow()[Stock]+2);
    std::printf("ORBIT_OK launches=3 days=%d branch=2\n",archived.Day);
    for(I i=0;i<4;++i){Execute(n,Shift);Execute(other,Shift);}
    MUST(!n.Storm&&other.Storm);
    n=other;
    for(I i=0;i<Sites;++i)if((n.Storm&Bit(i))){
        Execute(n,Focus,i);Execute(n,Field,0);Pilot(n,60);
        Execute(n,TakeMap);MUST(n.Online()==All);break;
    }
    n.Storm=Bit(1)|Bit(2);n.Boost=0;
    MUST(n.Online()==1&&n.Border()==6);
    n.Storm=Bit(1);MUST(n.Online()==(All^2));
    std::printf("NETWORK_OK residents %d branches 2 reserve vs cascade vs recovery\n",other.Population());
}
void MemoryRoutes(){
    auto n=Capital();
    MUST(n.Repeating==0&&n.Path(0,0).Size>=2);
    const auto before=n.Flow();
    Execute(n,Route,0);
    MUST(n.Service(0)==0&&n.Engaged()==1);
    const auto revenue=n.Output(0,0);
    auto after=n.Flow();
    MUST(after[Stock]-before[Stock]==revenue[Stock]&&after[Power]==before[Power]-1);
    auto saved=n.Path(0,0);
    int alloy=n.Bank[Stock];
    Execute(n,Shift);MUST(n.Bank[Stock]==alloy+after[Stock]);
    Execute(n,Teach,0);MUST(n.Task()==Demonstrate);
    n.Update(.2f,{1,0,0,false,false});
    MUST(n.Path(0,0).Travel==saved.Travel);
    for(I i=0;i<125;++i)n.Update(.04f,{1,i<29?.052f:i<73?-.061f:0.f,0,false,false});
    I stock=n.Bank[Stock];Pilot(n,60);
    MUST(n.Bank[Stock]==stock&&n.Task()==ReturnVisit);
    MUST(n.Path(0,0).Travel!=saved.Travel&&n.Path(0,0).Size>6);
    Execute(n,TakeMap);Execute(n,Lead);MUST(n.Engaged()==1&&!n.Repeating);
    Execute(n,Route,0);MUST(!n.Boost);
    Execute(n,Field,1);Pilot(n,60);Pilot(n,60);
    Execute(n,TakeMap);Execute(n,Route,1);
    MUST(n.Service(0)==1&&n.Output(0,1)[Charts]==1);
    Execute(n,Route,1);MUST(!n.Repeating&&!n.Engaged());
    n.Logbook[1].Size=999;MUST(!n.Valid());
    std::printf("ROUTE_LEARNING_OK daily yield, replacement, cancellation, wire guard\n");
}
void RunAlong(){
    I trials=0;
    for(I site=0;site<Sites;++site)for(I kind=0;kind<3;++kind)for(I fps:{24,60,120}){
        auto n=Capital();n.Joined=All;n.Pacts=5;n.Site=site;
        Execute(n,Field,kind);Execute(n,Recall);
        if(!(n.Surveyed&n.Channel(kind)))Pilot(n,fps);
        Execute(n,TakeMap);MUST(n.Check(Monitor,kind)==NoInput);
        Execute(n,Route,kind);Execute(n,Monitor,kind);
        MUST(n.Task()==Escort&&n.Check(Bind)==AlreadyDone&&n.Rider==1);
        const auto money=n.Bank;const auto previous=n.Path(site,kind);
        for(int i=0;i<fps*100&&n.Rider;++i){
            MUST(!n.Update(1.f/fps,{},true));MUST(n.Valid());
            if(i==fps*3){
                auto m=Thaw(Freeze(n));
                MUST(m.Valid()&&m.Rider==n.Rider);
                float x=m.Car.X;m.Update(.02f,{1,.2f,0,false,false});
                MUST(!m.Rider&&std::abs(m.Car.X-x)<1.3f&&m.Task()==ReturnVisit);
                Execute(m,TakeMap);Execute(m,Monitor,kind);Execute(m,Assist);MUST(!m.Rider&&!m.Car.Cruise);
                Execute(m,TakeMap);Execute(m,Monitor,kind);Execute(m,TakeMap);MUST(!m.Rider&&m.Service(site)==kind);
                m.Rider=999;MUST(!m.Valid());n=Thaw(Freeze(n));
            }
        }
        MUST(!n.Rider&&!n.Car.Bump&&n.Task()==ReturnVisit);
        MUST(n.Car.Distance(previous.P[previous.Size-1])<3.f&&std::abs(n.Car.Speed)<.25f);
        for(I k=0;k<Goods;++k)MUST(n.Bank[k]==money[k]);
        MUST(n.Path(site,kind).Travel==previous.Travel&&!n.Finds);
        Pilot(n,fps);MUST(n.Finds==n.Channel(kind));++trials;
    }
    std::printf("FLEET_MONITOR_OK %d runs, manual handoff, persistent cursor, no duplicate payout\n",trials);
}
void BuildLinks(){
    auto n=Capital();
    n.Joined=All;n.Pacts=5;n.Bank={{100,128,110,0}};
    for(I j=0;j<3;++j){
        auto a=Coasts[j];
        MUST(!(n.Peers(a.First)&Bit(a.Second)));
        Execute(n,Focus,a.First);MUST(n.Check(Pair,j)==NeedLogs);
        for(I i:{a.First,a.Second}){
            Execute(n,Focus,i);
            const I frame=i==a.First?a.CraftA:a.CraftB;
            Execute(n,Field,frame);Pilot(n,60);Pilot(n,60);Execute(n,TakeMap);
        }
        MUST((n.Finds&a.Logs())==a.Logs());
        auto alone=n;alone.Storm=Bit(j==0?a.Second:a.First);
        MUST(alone.Check(Pair,j)==NeedPartner);
        auto before=n.Flow();auto goods=n.Bank;
        Execute(n,Pair,j);
        MUST(n.Check(Pair,j)==AlreadyDone&&n.Bank[Stock]==goods[Stock]-6);
        MUST((n.Peers(a.First)&Bit(a.Second))&&(n.Peers(a.Second)&Bit(a.First)));
        MUST(n.Flow()[j==0?Charts:j==1?Power:Food]>before[j==0?Charts:j==1?Power:Food]);
        auto bad=n;bad.Finds&=~a.Logs();MUST(!bad.Valid());
    }
    n.Storm=Bit(1)|Bit(2);
    MUST(n.Online()==(All^n.Storm)&&n.Valid());
    auto bypass=n;bypass.JointWorks=6;MUST(bypass.Valid()&&bypass.Online()==1);
    std::printf("JOINT_WORKS_OK three independent links, recovery via far coast and archive guards\n");
}
void Physics(){
    Network n=Shore(1,2,6,1,false,120);
    float y=n.Car.Y;
    for(I i=0;i<200;++i)n.Update(1.f/60.f,{0,1,0,false,false});
    MUST(n.Car.X==0&&n.Car.Y==y&&n.Car.Bearing==0);
    for(I i=0;i<55;++i)n.Update(1.f/60.f,{1,0,0,false,false});
    MUST(n.Car.X>0&&n.Car.Y>y&&n.Car.Bearing>0);
    auto car=n.Car;
    for(I f=0;f<3;++f){
        car.Reset(0,f);car.Bearing=Tau*.25f;
        for(I j=0;j<6200;++j){
            car.Advance(0,.01f,{1,0,0,false,false},{},false);
            MUST(car.Valid());
        }
        if(f==Badger)MUST(car.Y<=Geo::Beach(0,car.X)-19.f);
        if(f==Petrel)MUST(car.Y>Geo::Beach(0,car.X)+18.f);
        MUST(car.Bump);
    }
    auto b=n;b.Car.X=std::numeric_limits<float>::quiet_NaN();MUST(!b.Valid());
    b=n;b.Stage=Globe;MUST(!b.Valid());b=n;b.Hop.Seconds=-1;MUST(!b.Valid());
    b=n;b.Site=Sites;MUST(!b.Valid());b=n;b.First=-1;MUST(!b.Valid());
    PP7::Journey p;p.Planet=n;MUST(!p.Valid());p.Change(PP7::Meridian);MUST(p.Valid());
    std::printf("MOTION_OK 3 drive models and denied corruption\n");
}
// Optional long-run regression. Start from an organically established port.
// A fixed stream of orders exercises optional branches and mixed save states.
void Diary(){
    std::mt19937 r(1733);
    Network start=Capital();
    int stats[Orders]={};int total=0;
    for(int pass=0;pass<240;pass++){
        Network n=start;
        for(int step=0;step<240;step++){
            auto perform=[&](int op,int item=0){
                MUST(n.Valid());
                if(n.Check(op,item)!=Ok)return;
                auto old=Freeze(n);
                if(n.Apply(op,item)!=Ok)Fail("Check and commit differ",__LINE__,n);
                if(!n.Valid()){
                    auto orig=Thaw(old);
                    std::fprintf(stderr,"Bad transition %d arg %d previous stage %d site %d move %d storm %d took %d convoy %d forecast %d\n",op,item,orig.Stage,orig.Site,orig.Teaching,orig.Storm,orig.Took,orig.Convoy,orig.Forecast);
                    Fail("Invalid branch",__LINE__,n);
                }
                ++stats[op];++total;
            };
            if(n.Stage==Docket)perform(Vote,r()%2);
            if(n.Stage==Globe){
                if(r()%2)perform(Focus,r()%6);
                switch(r()%19){
                    case 0:case 1:perform(Shift);break;
                    case 2:perform(Lead);break;
                    case 3:case 4:perform(Dispatch);break;
                    case 5:perform(Route,r()%3);break;
                    case 6:perform(Teach,r()%3);break;
                    case 7:perform(Develop);break;
                    case 8:perform(Protect);break;
                    case 9:perform(Research,r()%3);break;
                    case 10:perform(Rejoin);break;
                    case 11:perform(Monitor,n.Service(n.Site));break;
                    case 12:perform(Pair,Alliance(n.Site));break;
                    case 13:perform(Commission,r()%3);break;
                    default:perform(Field,r()%3);break;
                }
            }
            if(n.Stage==Surface){
                if(!n.Rider&&r()%11==0)perform(Helm,r()%3);
                if(r()%15==0)perform(Recall);
                if(n.Rider&&r()%4==0)perform(Assist);
                if(n.NeedsEcho())perform(Sweep);
                if(!n.Car.Cruise&&!n.Rider&&n.Task()!=NoTask)perform(Assist);
                if(r()%3)for(int m=0;m<80&&n.Task()!=NoTask;++m){
                    bool end=n.Update(.25f,{},true);
                    MUST(n.Valid());if(end)break;
                }
                if(n.InRange()==Ok)perform(Bind);
                if(r()%3)perform(TakeMap);
            }
            if(step%6==0){auto data=Freeze(n);auto copy=Thaw(data);MUST(copy.Valid()&&Freeze(copy)==data);n=copy;}
        }
    }
    Network n=start;
    MUST(stats[Dispatch]>0&&stats[Helm]>0&&stats[Protect]>0&&stats[Vote]>0&&stats[Commission]>0&&stats[Rejoin]>0);
    std::printf("DIARY_OK sessions=240 steps=57600 valid=%d links=%d changes=%d storms=%d decisions=%d launches=%d rejoin=%d\n",
        total,stats[Dispatch],stats[Helm],stats[Protect],stats[Vote],stats[Commission],stats[Rejoin]);
}
void Zenith(){
    Network n{};
    // The same non-linear flight clock drives ground range and indicated
    // speed. Verify even short routes and cross-check the analytic derivative.
    int clocks=0;
    for(double km:{20.,2800.,5162.,7642.,11346.,16719.}){
        M11::Journey leg{};
        double travelled=0.,previous=0.;
        for(int i=0;i<=54*60;++i){
            leg.Seconds=i/60.f;
            const auto path=leg.Track(km);
            MUST(path.Fraction>=previous&&path.Fraction<=1.);
            MUST(std::abs(km*1000.*(1.-path.Fraction)-path.ToGo)<1.e-5);
            MUST(path.Speed>=0.&&path.Speed<7410.&&path.Scale>=1.);
            if(km>=2800.&&leg.Height()<4800.f){
                const double remaining=leg.Seconds<28.f?path.Fraction*km*1000.:-path.ToGo;
                MUST(std::abs(remaining-path.Local)<.01);
                if(leg.Seconds>40.f)MUST(path.Speed<410.);
            }
            if(i==0)MUST(path.Fraction==0.&&path.Speed==0.);
            if(i==54*60)MUST(path.ToGo==0.&&path.Speed==0.);
            travelled+=path.Speed*path.Scale/60.;
            previous=path.Fraction;
            ++clocks;
        }
        MUST(std::abs(travelled-km*1000.)<12.);
    }
    std::printf("TRACK_OK %d clock samples, endpoints and speed integrals\n",clocks);
    n.Joined=1;
    int routes=0;
    for(I alliances=0;alliances<8;++alliances){
        n.JointWorks=alliances;
        for(I joined=1;joined<=All;joined+=2)for(I outages=0;outages<=All;outages+=2){
            n.Joined=joined;n.Storm=outages&joined;
            for(I goal=0;goal<Sites;++goal){
                const int next=n.FirstHop(goal);++routes;
                MUST(next>=0&&next<Sites&&n.Nearby(next));
                if(n.Nearby(goal)){MUST(goal==next);continue;}
                MUST(n.Requested(next));
                I seen=Bit(goal),edge=seen;
                for(I pass=0;pass<Sites;++pass){
                    if(edge&n.Border()){MUST(edge&Bit(next));break;}
                    I wave=0;
                    for(I site=0;site<Sites;++site)if(n.Peers(site)&edge)wave|=Bit(site);
                    edge=wave&~seen;seen|=edge;
                    MUST(edge!=0);
                }
            }
        }
    }
    n={};n.Joined=All;
    for(int i=0;i<Sites;++i){
        const auto feature=Geo::Centre(i);
        const auto vehicle=Atlas[i].Pilot;
        MUST(!Geo::Clear(i,vehicle,feature.X,feature.Y,0));
        const auto goal=Geo::Mark(i,vehicle);
        if(vehicle==Heron){
            MUST(Length(goal.X-feature.X,goal.Y-feature.Y)<.01f);
            MUST(Geo::Roof(i,goal.X,goal.Y)<goal.Z);
            MUST(Geo::Clear(i,Heron,goal.X,goal.Y,goal.Z));
        }else{
            MUST(Length(goal.X-feature.X,goal.Y-feature.Y)>feature.R+21.f);
        }
        if(i!=2)for(int k=0;k<32;++k){
            const float x=feature.X+feature.R*std::cos(Tau*k/32),y=feature.Y+feature.R*std::sin(Tau*k/32);
            MUST(std::abs(Geo::Grade(i,x,y)-Geo::Grade(i,feature.X,feature.Y))<.001f);
        }
        for(I vessel=0;vessel<3;++vessel){
            const auto base=Geo::Dock(i,vessel);
            MUST(Geo::Clear(i,vessel,base.X,base.Y,base.Z));
        }
    }
    int single=0,dual=0;
    for(int day=0;day<6;++day){
        n.Day=day;n.JointWorks=0;n.Storm=0;
        const int original=n.Beam();
        MUST(n.EclipsePhase(-1)==(day+5)%6&&n.EclipsePhase(1)==(day+1)%6);
        MUST(n.Beam()==n.Beam(6)&&n.Beam(1)==n.Beam(-5));
        single+=original;
        n.JointWorks=Bit(1);
        MUST(n.SecondLight()&&n.Beam()>=6&&n.Beam()>=original);
        dual+=n.Beam();n.Storm=Bit(2);
        MUST(!n.SecondLight()&&n.Beam()==original);
    }
    MUST(dual==40&&single==36);
    std::printf("ZENITH_RULES_OK routes=%d six_day_grid=%d twin=%d pads=6 berths=18\n",routes,single,dual);
}
int main(int argc,char** argv){
    if(argc==2&&!std::strcmp(argv[1],"--diary")){Diary();return 0;}
    Physics();Zenith();
    for(I trek=0;trek<2;++trek)for(I f=0;f<3;++f)for(I kit=0;kit<8;++kit){
        auto n=Shore(trek,f,kit,(kit+trek)%3,kit!=5,kit%2?24:60);
        MUST(n.Car.Frame==Badger);
    }
    Rules();Places();MemoryRoutes();RunAlong();BuildLinks();
    std::printf("MERIDIAN_RULES_OK 48 transfers %d round trips\n",Returns);
    return 0;
}
