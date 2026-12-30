// SPDX-License-Identifier: MIT
#include "Meridian.h"

namespace M11 {
namespace {
constexpr I Nodes=Bit(Sites*Fleet)-1;
constexpr bool Within(I x,I lo,I hi){return x>=lo&&x<=hi;}
bool Available(I flags,I index){return (flags&Bit(index))!=0;}
}
namespace {
float Distance3(Point a,Point b){return Length(Length(a.X-b.X,a.Y-b.Y),a.Z-b.Z);}
Point Between(Point a,Point b,float f){
    return {Mix(a.X,b.X,f),Mix(a.Y,b.Y,f),Mix(a.Z,b.Z,f)};
}
}
bool Trail::Valid()const{
    if(!Within(Size,0,Knots)||!(Travel>=0&&Travel<=1.e8f))return false;
    for(auto& p:P)if(!(std::abs(p.X)<=Geo::Reach&&std::abs(p.Y)<=Geo::Reach&&p.Z>=-3&&p.Z<=650))return false;
    return true;
}
void Trail::Plot(Point p,bool force){
    if(Size>0&&Distance3(P[Size-1],p)<(force?.1f:8.f))return;
    if(Size==Knots){
        // Discard the least informative interior point, retaining curves, the
        // launch pad and the most recent observation. Samples are spatial.
        float low=1.e10f;I drop=1;
        for(I j=1;j<Knots-1;++j){
            float a=Distance3(P[j-1],P[j]),b=Distance3(P[j],P[j+1]);
            Point mid=Between(P[j-1],P[j+1],a/std::max(.001f,a+b));
            float error=Distance3(mid,P[j])+(a+b)*.023f;
            if(error<low){low=error;drop=j;}
        }
        for(I j=drop;j<Knots-1;++j)P[j]=P[j+1];
        --Size;
    }
    P[Size++]=p;
}
Point Trail::At(float ratio)const{
    if(!Size)return {};
    float len=0;
    for(I j=1;j<Size;++j)len+=Distance3(P[j-1],P[j]);
    float distance=len*Bound(ratio,0.f,1.f);
    for(I j=1;j<Size;++j){
        const float arc=Distance3(P[j-1],P[j]);
        if(distance<=arc&&arc>.0001f)return Between(P[j-1],P[j],distance/arc);
        distance-=arc;
    }
    return P[Size-1];
}
void Network::Departure(I model){
    Car.Reset(Site,model);Took=Site;Teaching=Rider=0;
    Course={};Course.Plot({Car.X,Car.Y,Car.Z});
}
I Network::Service(I station)const{
    const I lines=Lines(station);
    for(I i=0;i<Fleet;++i)if(Available(lines,i))return i;
    return -1;
}
I Network::Reserved(I station)const{return (Boost&Bit(station))||Lines(station);}
I Network::Economy(I frame)const{return frame==Badger?Stock:frame==Heron?Power:Food;}
Account Network::Output(I station,I frame)const{
    Account q;
    if(!Within(station,0,Sites-1)||!Within(frame,0,Fleet-1)||Path(station,frame).Size<2)return q;
    const bool log=Available(Finds,station*Fleet+frame);
    const I upkeep=Clip(I(Path(station,frame).Travel/1600.f),0,2);
    q[Power]=-1-upkeep;
    q[Economy(frame)]+=(frame==Heron?5:3)+(log?2:0);
    q[Charts]=log?1:0;
    return q;
}
Reply Account::Can(Account a)const{
    if(V[Power]<a[Power])return NeedPower;
    if(V[Stock]<a[Stock])return NeedParts;
    if(V[Food]<a[Food])return NeedRations;
    if(V[Charts]<a[Charts])return NeedSurvey;
    return Ok;
}
void Network::Start(bool trek,I lead,bool lina,I metal,I rapport){
    *this={};
    Stage=Hail;Origin=trek?1:0;First=Clip(lead,0,2);Lina=lina?1:0;
    Trust=Clip(42+rapport/4+(trek?2:5),42,75);
    Bank={{trek?17:21,10+Clip(metal/12,0,3)+(First==0),trek?9:12,trek?4:1}};
    if(First==1)Bank.Bank(Food,3);
    if(First==2)Bank.Bank(Power,3);
    Took=-1;
}
I Network::Peers(I station)const{
    const auto job=Alliance(station);
    const auto extra=JoinedWork(job)?Bit(Coasts[job].Partner(station)):0;
    return Atlas[station].Peers|extra;
}
I Network::Online()const{
    const I healthy=Joined&~Storm;
    I live=healthy&1;
    for(I pass=0;pass<Sites;++pass){
        I before=live;
        for(I i=0;i<Sites;++i)if(Available(healthy,i)&&(Peers(i)&live))live|=Bit(i);
        if(live==before)break;
    }
    return live;
}
I Network::Border()const{
    I fringe=0,live=Online();
    for(I i=0;i<Sites;++i)if(Available(live,i))fringe|=Peers(i);
    return fringe&~live;
}
// Walk backwards from the requested site to the nearest live frontier.
// Treat a paired trunk as an edge, including during an outage. At equal
// distance prefer a dark installed relay, then a convoy already in transit.
I Network::FirstHop(I station)const{
    if(!Within(station,0,Sites-1))return -1;
    if(Nearby(station))return station;
    const I border=Border();
    I layer=Bit(station),visited=layer;
    for(I pass=0;layer&&pass<Sites;++pass){
        const I choices=layer&border;
        if(choices){
            I pick=choices&Storm;
            if(!pick)pick=choices;
            if(Within(Convoy,0,Sites-1)&&Available(pick,Convoy))return Convoy;
            for(I i=0;i<Sites;++i)if(Available(pick,i))return i;
        }
        I next=0;
        for(I i=0;i<Sites;++i)if(Available(layer,i))next|=Peers(i);
        layer=next&~visited;visited|=layer;
    }
    return -1;
}
I Network::Population()const{
    I n=0,live=Online();
    for(I i=0;i<Sites;++i)if(Available(live,i))n+=Atlas[i].People;
    return n;
}
bool Network::Requested(I station)const{
    return Within(station,0,Sites-1)&&Available(Border(),station);
}
bool Network::Nearby(I station)const{
    return Within(station,0,Sites-1)&&Available(Online()|Border(),station);
}
I Network::Bandwidth()const{
    return 1+Lina+Star(ClockArc)+(Cargo==Lidar)+Has(Mains)+(Answer(Assembly)==2)+(Count(Online())>=5);
}
I Network::Engaged()const{return Count(Boost&Online())+Count(Repeating);}
I Network::Audience()const{return Count(Online());}
I Network::StormTarget()const{
    if(Day<2||Day%4!=2)return -1;
    I candidates=Joined&~Storm&~1;
    if(!candidates)return -1;
    I rank=(Day/4*7+Origin+First+Count(Works))%Count(candidates);
    for(I i=1;i<Sites;++i)if(Available(candidates,i)&&rank--==0)return i;
    return -1;
}
I Network::Samples(I vehicle)const{
    return Count(Finds&(0x9249<<vehicle));
}
I Network::TripDays(I project)const{
    return Clip(2+project-(Answer(Orbit)==2?1:0),1,4);
}
I Network::Credit()const{
    return Count(Surveyed)+2*Count(Finds)+Count(Works)+Count(Science)*2+Count(Hop.Cleared);
}
I Network::Resolve()const{
    // Shared cartography needs three independent readings or an observatory
    // reconstruction. The survey desk is a full alternative to field piloting.
    I count=0;
    for(I i=0;i<Fleet;++i)if((Surveyed&(0x9249<<i))!=0)++count;
    return Has(Survey)?3:count;
}
bool Network::IsReady()const{
    return Online()==All&&Answer(Assembly)&&Answer(Floodgate)&&Resolve()==3&&
        Count(Works)>=2&&Count(Science)>=1&&Trust>=40;
}
// Two spacecraft have complementary transmission windows. Until the
// crew have recovered both local timing records the second pilot is unusable.
// Six-day planning cycle, independent of whether the player opens this screen.
I Network::Beam(I offset)const{
    constexpr I supply[]={6,8,8,6,3,5};
    const I scheduled=supply[EclipsePhase(offset)];
    return SecondLight()?std::max(6,scheduled):scheduled;
}
Account Network::Flow()const{
    // Asteria carries stores and an isotope cell. The capital can bootstrap
    // a broken economy even with no other producer connected.
    Account change={{5,1,2,1}};
    const I live=Online();
    for(I i=0;i<Sites;++i){
        if(!Available(live,i))continue;
        const bool tier=Available(Works,i);
        const bool fast=Available(Boost,i);
        I rate=Atlas[i].Makes==Power?Beam():Atlas[i].Makes==Food?4:2;
        if(tier)rate+=i==1?4:2;
        if(fast)rate+=i==1?4:2;
        change[Atlas[i].Makes]+=rate;
        if(i)change[Power]-=1+int(tier);
        if(fast&&i!=1)--change[Power];
        if(i!=0&&i!=3&&i!=2)--change[Food];
        if(tier&&i==5)change[Charts]+=2;
    }
    for(I id=0;id<Sites;++id){
        I frame=Service(id);
        if(frame<0||!Available(live,id))continue;
        auto cargo=Output(id,frame);
        for(I k=0;k<Goods;++k)change[k]+=cargo[k];
    }
    change[Power]+=int(Has(Mains))*3+int(Answer(Floodgate)==2)*3;
    change[Food]+=int(Answer(Floodgate)==1)*2+int(Cargo==Greenhouse);
    change[Stock]+=int(Answer(Assembly)==2);
    change[Charts]+=int(Cargo==Lidar)+int(Answer(Orbit)==1);
    if(Answer(Orbit)==2)change[Power]+=3;
    if(Star(SeedArk))change[Food]+=4;
    if(Star(Lantern))change[Charts]+=2;
    if(Answer(ReplyAtDawn)==2)change[Stock]+=2;
    for(I i=0;i<3;++i){
        const I mask=Coasts[i].Mask();
        if(!JoinedWork(i)||(live&mask)!=mask)continue;
        if(i==0)change[Charts]+=3;
        else if(i==1)change[Power]+=4;
        else{change[Food]+=3;change[Stock]+=1;}
    }
    return change;
}
Account Network::Price(I op,I arg)const{
    switch(op){
    case Adapt:return {{Build==1?5:2,arg?4:2,1,0}};
    case Dispatch:
        if(Available(Storm,Site))return {{2,1,0,0}};
        return {{4,Has(Truss)?2:4,2,0}};
    case Develop:return {{3,Has(Truss)?5:7,2,0}};
    case Protect:return {{2,0,0,0}};
    case Pair:return {{4,6,2,0}};
    case Route:return Available(Repeating,Site*Fleet+arg)?Account{}:Account{{1,0,0,0}};
    case Research:return {{2,2,0,arg==Survey?8:5}};
    case Commission:{
        if(arg==ClockArc)return {{12,14,5,10-Samples(Heron)}};
        if(arg==SeedArk)return {{9,8,16-2*Samples(Petrel),6}};
        return {{23,30-3*Samples(Badger),12,11}};
    }
    default:return {};
    }
}
Reply Network::Check(I op,I arg)const{
    if(op<0||op>=Orders||!Active())return NoInput;
    if(Stage==Docket&&op!=Vote)return DocketFirst;
    switch(op){
    case Listen:return Stage==Hail||Stage==Uplink?Ok:NoInput;
    case Adapt:
        if(Stage!=Workshop||Build>=3||!Within(arg,0,1))return NoInput;
        if(Bank[Stock]<Price(op,arg)[Stock]+(2-Build)*2)return NeedParts;
        break;
    case Manifest:if(Stage!=Workshop||Build!=3||!Within(arg,0,Tools-1))return NoInput;break;
    case Lift:if(Stage!=Workshop||Build<3)return NoInput;break;
    case Assist:
        if(!Driving()&&Stage!=Transfer)return NoInput;
        if(NeedsEcho())return NeedEcho;
        break;
    case Sweep:
        if(!Driving())return NoInput;
        if(NeedsEcho()){
            if(Car.Frame==Heron&&Clearance()<19.f)return AboveTerrain;
            if(Car.Frame==Badger&&std::abs(Car.Speed)>4.f)return BrakeFirst;
            if(Car.Frame==Petrel&&std::abs(Car.Speed)>13.5f)return SlowPulse;
        }
        break;
    case Bind:if(!Driving())return NoInput;return InRange();
    case Field:
        if(Stage!=Globe)return NoInput;
        if(!Nearby(Site))return OutOfReach;
        if(Convoy==Site)return OwnCarrier;
        if(!Within(arg,0,Fleet-1))return NoInput;
        break;
    case Helm:
        if(!Driving()||!Joined||!Within(arg,0,Fleet-1))return NoInput;
        if(!Available(Online(),Site)&&arg!=Atlas[Site].Pilot)return OutOfReach;
        if(Car.Frame==arg)return AlreadyDone;
        break;
    case Recall:if(!Driving())return NoInput;break;
    case TakeMap:if(!Driving()||!Joined)return NoInput;break;
    case Focus:if(Stage!=Globe||!Within(arg,0,Sites-1))return NoInput;break;
    case Lead:
        if(Stage!=Globe)return NoInput;
        if(!Available(Online(),Site))return OutOfReach;
        if(!Reserved(Site)&&Engaged()>=Bandwidth())return AtCapacity;
        break;
    case Dispatch:
        if(Stage!=Globe)return NoInput;
        if(Available(Online(),Site))return AlreadyDone;
        if(!Requested(Site))return OutOfReach;
        if(Convoy!=-1)return OwnCarrier;
        break;
    case Develop:
        if(Stage!=Globe)return NoInput;
        if(!Available(Online(),Site))return OutOfReach;
        if(Available(Works,Site))return AlreadyDone;
        break;
    case Pair:{
        if(Stage!=Globe||!Within(arg,0,2)||Alliance(Site)!=arg)return NoInput;
        if(JoinedWork(arg))return AlreadyDone;
        const auto& a=Coasts[arg];
        if((Online()&a.Mask())!=a.Mask())return NeedPartner;
        if((Finds&a.Logs())!=a.Logs())return NeedLogs;
        break;
    }
    case Protect:
        if(Stage!=Globe||Forecast==-1)return NoInput;
        if(Reserve)return AlreadyDone;
        break;
    case Research:
        if(Stage!=Globe||!Within(arg,0,Techs-1))return NoInput;
        if(Has(arg))return AlreadyDone;
        break;
    case Commission:
        if(Stage!=Globe||!Completed()||!Within(arg,0,Projects-1))return NoInput;
        if(Star(arg))return AlreadyDone;
        if(Running>=0)return YardBusy;
        if(arg==Lantern&&(!Star(ClockArc)||!Star(SeedArk)))return NeedsRing;
        if(!Available(Online(),4)||!Available(Online(),5))return NeedNetwork;
        break;
    case Shift:
        if(Stage!=Globe||Day>=1000000)return NoInput;
        break;
    case Vote:
        if(Stage!=Docket||!Within(arg,0,1)||Agenda<1||Agenda>4||Answer(Agenda))return NoInput;
        break;
    case Route:case Teach:case Monitor:
        if(Stage!=Globe||!Within(arg,0,Fleet-1))return NoInput;
        if(!Available(Online(),Site))return OutOfReach;
        if(!(Surveyed&Channel(arg))||Path(Site,arg).Size<2)return NeedSurvey;
        if(op==Monitor&&Service(Site)!=arg)return NoInput;
        if(op==Route&&!Reserved(Site)&&Engaged()>=Bandwidth())return AtCapacity;
        break;
    case Rejoin:
        if(Stage!=Globe||Completed())return NoInput;
        if(Online()!=All)return NeedNetwork;
        if(Trust<40)return NeedVotes;
        if(Count(Works)<2)return PickDistrict;
        if(Resolve()<3||!Science)return NeedSurvey;
        if(!IsReady())return DocketFirst;
        break;
    default:return NoInput;
    }
    return Bank.Can(Price(op,arg));
}
void Network::Raise(I station){
    const bool isNew=!Available(Joined,station);
    Joined|=Bit(station);
    Storm&=~Bit(station);
    Trust=Clip(Trust+(isNew?4:2),0,100);
    if(isNew)Bank.Bank(Charts,1);
}
void Network::Discuss(){
    if(Stage!=Globe)return;
    if(Star(Lantern)&&!Answered())Agenda=ReplyAtDawn;
    else if(!Answer(Assembly)&&Count(Joined)>=3)Agenda=Assembly;
    else if(!Answer(Floodgate)&&Count(Joined)>=5)Agenda=Floodgate;
    else return;
    Stage=Docket;Page=0;
}
void Network::Distribute(){
    const Account delta=Flow();
    Short=0;
    for(I i=0;i<Goods;++i){
        if(Bank[i]+delta[i]<0)Short|=Bit(i);
        Bank.Bank(i,delta[i]);
    }
    // Local minimum service is guaranteed. At low reserves, stand down
    // enhancement jobs instead of locking the player out of recovery.
    if(Short){
        Boost=Repeating=0;
        if(Short&Bit(Power))Bank.Bank(Power,6);
        if(Short&Bit(Food))Bank.Bank(Food,5);
        Trust=Clip(Trust-5,12,100);
    }else Trust=Clip(Trust+1+(Answer(Assembly)==1),12,100);
}
void Network::NextDay(){
    Flag=0;
    Distribute();
    if(Convoy>=0){
        Raise(Convoy);
        Flag|=Bit(Convoy);Convoy=-1;
    }
    if(Forecast!=-1){
        if(Reserve||Answer(Orbit)==1){
            Trust=Clip(Trust+2,0,100);Flag|=64;
        }else{
            Storm|=Bit(Forecast);Flag|=128;
        }
    }
    Boost&=Online();
    for(I j=0;j<Sites;++j)if(!Available(Online(),j))Repeating&=~(7<<(j*Fleet));
    while(Engaged()>Bandwidth()){
        if(Boost)Boost&=Boost-1;
        else Repeating&=Repeating-1;
    }
    if(Running!=-1&&!Short&&Available(Online(),4)&&Available(Online(),5)){
        if(!--DurationLeft){
            Deployed|=Bit(Running);Running=-1;
            Trust=Clip(Trust+4,0,100);
        }
    }
    Reserve=0;
    ++Day;
    Forecast=StormTarget();
    Discuss();
}
Reply Network::Apply(I op,I arg){
    Reply ok=Check(op,arg);
    if(ok!=Ok)return ok;
    Bank.Spend(Price(op,arg));
    switch(op){
    case Listen:
        if(Stage==Hail){
            if(++Page==3){Page=0;Stage=Workshop;}
        }else if(Stage==Uplink){
            if(++Page==2){Page=0;Stage=Globe;Discuss();}
        }
        break;
    case Adapt:Mods|=arg<<Build;++Build;break;
    case Manifest:Cargo=arg;break;
    case Lift:
        if(Cargo==Supply)Bank.Bank(Stock,11);
        if(Cargo==Greenhouse)Bank.Bank(Food,9);
        if(Cargo==Lidar)Bank.Bank(Charts,4);
        Stage=Transfer;break;
    case Assist:
        if(Rider)Rider=0;
        else if(Driving())Car.Cruise^=1;
        else Hop.Auto^=1;
        break;
    case Sweep:
        Car.Ping=3.5f;
        if(NeedsEcho()){
            Charted|=Channel(Car.Frame);Bank.Bank(Charts,1);
        }
        break;
    case Bind:FinishTask();break;
    case Field:{
        const bool limited=!Available(Online(),Site);
        const I choice=limited?Atlas[Site].Pilot:arg;
        if(Took!=Site||choice!=Car.Frame)Departure(choice);
        Took=Site;Stage=Surface;Car.Cruise=0;Car.Contact=0;
        break;
    }
    case Helm:Departure(arg);break;
    case Recall:{
        I frame=Car.Frame,old=Teaching;
        Departure(frame);Teaching=old;break;
    }
    case TakeMap:
        Rider=0;Car.Cruise=0;Car.Contact=0;Stage=Globe;Discuss();break;
    case Focus:Site=arg;break;
    case Lead:Repeating&=~(7<<(Site*Fleet));Boost^=Bit(Site);break;
    case Route:{
        I old=Service(Site);
        Repeating&=~(7<<(Site*Fleet));Boost&=~Bit(Site);
        if(old!=arg)Repeating|=Channel(arg);
        break;
    }
    case Monitor:
        Departure(arg);Rider=1;Stage=Surface;break;
    case Teach:
        Departure(arg);Teaching=1;Stage=Surface;break;
    case Dispatch:Convoy=Site;break;
    case Develop:Works|=Bit(Site);Trust=Clip(Trust+2,0,100);break;
    case Pair:JointWorks|=Bit(arg);Trust=Clip(Trust+6,0,100);break;
    case Protect:Reserve=Bit(Forecast);break;
    case Research:Science|=Bit(arg);break;
    case Commission:Running=arg;DurationLeft=TripDays(arg);Launched=Day;break;
    case Shift:NextDay();break;
    case Vote:{
        Pacts|=(arg+1)<<(2*(Agenda-1));
        if(Agenda==Assembly)Trust=Clip(Trust+(arg?-5:8),0,100);
        if(Agenda==Floodgate)Bank.Bank(arg?Power:Food,8);
        if(Agenda==Orbit)Bank.Bank(Charts,12);
        if(Agenda==ReplyAtDawn){
            if(arg==0){Trust=100;Bank.Bank(Food,18);}
            else Bank.Bank(Stock,16);
        }
        Agenda=0;Stage=Globe;Discuss();break;
    }
    case Rejoin:Stage=Docket;Agenda=Orbit;break;
    default:return NoInput;
    }
    return Ok;
}
Finding Network::Task()const{
    if(!Driving())return NoTask;
    if(!Joined)return FirstMile;
    if(Requested(Site))return (Storm&Bit(Site))?Blackout:Retune;
    if(Rider)return Escort;
    if(Teaching)return Demonstrate;
    if(!(Surveyed&Channel(Car.Frame)))return Record;
    if(!(Finds&Channel(Car.Frame)))return ReturnVisit;
    return NoTask;
}
Point Network::Aim()const{
    auto task=Task();
    if(task==Escort)return Path(Site,Car.Frame).At(1.f);
    if(task==NoTask)return Geo::Dock(Site,Car.Frame);
    if(task==ReturnVisit)return Geo::Cache(Site,Car.Frame);
    return Geo::Mark(Site,Car.Frame);
}
bool Network::NeedsEcho()const{
    return Task()==ReturnVisit&&!Has(Survey)&&!(Charted&Channel(Car.Frame));
}
float Network::Clearance()const{
    return Car.Z-std::max(0.f,Geo::Grade(Site,Car.X,Car.Y));
}
float Network::Gap()const{
    Point p=Aim();
    return Length(Car.Distance(p),p.Z-Car.Z);
}
Reply Network::InRange()const{
    if(!Driving()||Task()==NoTask||Rider)return AlreadyDone;
    if(NeedsEcho())return NeedEcho;
    if(Gap()>(Car.Frame==Heron?33.f:Car.Frame==Petrel?23.f:18.f))return MoveCloser;
    if(std::abs(Car.Speed)>4.f||std::abs(Car.LiftRate)>5.f)return BrakeFirst;
    return Ok;
}
void Network::FinishTask(){
    const Finding task=Task();
    Car.Cruise=0;Car.Contact=0;Car.Ping=0;Car.Flush=3.5f;
    const I channel=Channel(Car.Frame);
    if(task==FirstMile||task==Retune||task==Blackout)Raise(Site);
    if(task==Demonstrate||!(Surveyed&channel)){
        Course.Plot({Car.X,Car.Y,Car.Z},true);
        Course.Travel=Car.Run;
        Logbook[Site*Fleet+Car.Frame]=Course;
        Teaching=0;
        if(task==Demonstrate)return;
    }
    if(task==ReturnVisit)Finds|=channel;
    else Surveyed|=channel;
    Manually|=Bit(Site);
    Bank.Bank(Charts,task==ReturnVisit?3:2);
    Bank.Bank(Car.Frame==Badger?Stock:Car.Frame==Heron?Power:Food,Has(Truss)?7:5);
    if(task==FirstMile){Stage=Uplink;Page=0;}
}
// A remote seat on the scheduled supply run. Follow the recorded bends,
// rather than moving the vehicle along a spline. Commands go through the
// same throttle, steering, altitude and obstacle tests as the local driver.
void Network::FollowRun(float dt){
    const auto& path=Path(Site,Car.Frame);
    const bool air=Car.Frame==Heron,land=Car.Frame==Badger;
    const float v=std::abs(Car.Speed);
    const float ahead=(land?7.f:air?21.f:15.f)+v*(land?.65f:.92f);
    const I last=path.Size-1;
    const auto final=path.P[last];
    const float gap=Car.Distance(final);
    // Advance in order. Taking a hairpin cannot select the return leg.
    auto projection=[&](I i){
        Point a=path.P[i-1],b=path.P[i];
        float x=b.X-a.X,y=b.Y-a.Y;
        return Bound(((Car.X-a.X)*x+(Car.Y-a.Y)*y)/std::max(.001f,x*x+y*y),0,1);
    };
    while(Rider<last&&(Car.Distance(path.P[Rider])<2.f+v*.14f||projection(Rider)>=.9999f))++Rider;
    Point p=Between(path.P[Rider-1],path.P[Rider],projection(Rider));
    float tail=0,preview=ahead;
    Point aim=p;
    for(I i=Rider;i<=last;++i){
        const Point q=path.P[i];
        const float d=Length(q.X-p.X,q.Y-p.Y);
        tail+=d;
        if(preview>0)aim=Between(p,q,Bound(preview/std::max(d,.001f),0,1));
        preview-=d;
        p=q;
    }
    // The driver can reclaim the seat on any frame, with the actual wheel
    // angle and momentum. No samples or second set of goods are earned.
    const float yaw=gap<2.f&&Rider==last?0.f:Car.To(aim);
    const float limit=Car.Limit()*(land?.84f:air?.78f:.75f);
    const float remaining=std::max(gap,tail);
    const float target=std::min(limit/(1.f+3.6f*std::abs(yaw)),Bound((remaining-.7f)*.84f,0,limit));
    Control cmd;
    cmd.Gas=target/Car.Limit();
    cmd.Turn=Bound((land?1.42f:1.3f)*yaw-Car.TurnRate*(land?.13f:air?.41f:.64f),-1,1);
    cmd.Stop=remaining<1.66f;
    if(air)cmd.Climb=Bound((aim.Z-Car.Z)*.044f,-1,1);
    Car.Advance(Site,dt,cmd,aim,First==2||Has(Survey));
    const bool arrived=cmd.Stop&&std::abs(Car.Speed)<.12f&&(!air||std::abs(aim.Z-Car.Z)<1.7f);
    if(arrived||Car.Bump||Car.Run>path.Travel*1.38f+49.f||Car.Age>std::min(880.f,62.f+path.Travel*.23f))Rider=0;
}
bool Network::Update(float seconds,Control input,bool tap){
    if(!std::isfinite(seconds)||seconds<=0||(!Driving()&&Stage!=Transfer))return false;
    const I n=Clip(I(std::ceil(Bound(seconds,0,.25f)*120.f)),1,30);
    const float dt=Bound(seconds,0,.25f)/n;
    for(I k=0;k<n;++k){
        if(Stage==Transfer){
            Hop.Advance(dt,input,First==2||(Mods&2)!=0);
            if(Hop.Seconds>=Journey::Duration){
                Bank.Bank(Power,Count(Hop.Cleared)*2+((Mods&2)?4:0));
                Bank.Bank(Stock,Count(Hop.Cleared)+((Mods&1)?6:0));
                Bank.Bank(Food,(Mods&4)?6:0);
                Site=0;Departure(Badger);Stage=Surface;
                return true;
            }
        }else{
            if(Rider){
                if(input.Stop||std::abs(input.Turn)+std::abs(input.Gas)+std::abs(input.Climb)>.06f)Rider=0;
                else{FollowRun(dt);continue;}
            }
            Car.Advance(Site,dt,input,Aim(),First==2||Has(Survey));
            if(Teaching||!(Surveyed&Channel(Car.Frame))){
                Course.Plot({Car.X,Car.Y,Car.Z});
                Course.Travel=Car.Run;
            }
            if(InRange()==Ok&&(input.Use||tap)){
                Car.Contact=Bound(Car.Contact+dt/(Has(Survey)?.73f:1.36f),0,1);
                if(Car.Contact>=1.f){
                    FinishTask();
                    return true;
                }
            }else Car.Contact=0;
        }
    }
    return false;
}
bool Network::Valid()const{
    if(Stage<0||Stage>=Chapters||!Within(Origin,0,1)||!Within(First,0,2)||!Within(Lina,0,1))return false;
    if(!Within(Page,0,Stage==Hail?2:Stage==Uplink?1:0)||!Within(Build,0,3)||
        !Within(Mods,0,Bit(Build)-1)||!Within(Cargo,0,Tools-1))return false;
    if(!Within(Day,0,1000000)||!Within(Site,0,Sites-1)||!Within(Trust,0,100)||
        !Within(Agenda,0,4)||!Within(Pacts,0,255)||!Within(Science,0,7))return false;
    if(!Within(Convoy,-1,Sites-1)||!Within(Took,-1,Sites-1)||!Within(Forecast,-1,Sites-1)||
        !Within(Flag,0,255)||!Within(Short,0,15)||!Within(Repeating,0,Nodes))return false;
    if(!Within(Running,-1,2)||!Within(DurationLeft,0,4)||!Within(Deployed,0,7)||!Within(Launched,0,Day))return false;
    if((Running==-1)!=(DurationLeft==0))return false;
    if(Running>=0&&(Star(Running)||DurationLeft>TripDays(Running)))return false;
    if((Running>=0||Deployed)&&!Completed())return false;
    if((Running==Lantern||Star(Lantern))&&(Deployed&3)!=3)return false;
    if((Answered()||Agenda==ReplyAtDawn)!=Star(Lantern))return false;
    for(I i=1;i<=4;++i)if(Answer(i)>2)return false;
    for(I i:{Joined,Storm,Boost,Works,Reserve,Manually})if(!Within(i,0,All))return false;
    if((Storm&1)||(Storm&~Joined)||(Works&~Joined)||(Manually&~Joined)||(Boost&~Online())||
        (Engaged()>Bandwidth())||(Reserve&&(Forecast<0||Reserve!=Bit(Forecast))))return false;
    if(!Within(JointWorks,0,7))return false;
    for(I i=0;i<3;++i)if(JoinedWork(i)){
        const auto& a=Coasts[i];
        if((Joined&a.Mask())!=a.Mask()||(Finds&a.Logs())!=a.Logs())return false;
    }
    if(!Within(Charted,0,Nodes)||(Charted&~Surveyed))return false;
    if(!Within(Surveyed,0,Nodes)||!Within(Finds,0,Nodes)||(Finds&~Surveyed))return false;
    for(I i:Bank.V)if(!Within(i,0,999))return false;
    if(!Hop.Valid()||!Car.Valid()||!Course.Valid()||!Within(Teaching,0,1))return false;
    if(Teaching&&(Took<0||!(Surveyed&Bit(Took*Fleet+Car.Frame))))return false;
    const I current=Online();
    for(I i=0;i<Sites;++i){
        if(Count(Lines(i))>1||(Lines(i)&&(!Available(current,i)||Available(Boost,i))))return false;
        for(I k=0;k<Fleet;++k){
            const Trail& trip=Path(i,k);
            if(!trip.Valid())return false;
            const bool known=Available(Surveyed,i*Fleet+k);
            if(!known&&Available(Repeating,i*Fleet+k))return false;
            if(known!=(trip.Size>=2))return false;
            if(known){
                const Point start=Geo::Dock(i,k),end=Geo::Mark(i,k);
                const Point a=trip.P[0],b=trip.P[trip.Size-1];
                if(Length(start.X-a.X,start.Y-a.Y)>1||Length(end.X-b.X,end.Y-b.Y)>35.f)return false;
            }
        }
    }
    if(Rider&&(!Driving()||Teaching||Car.Cruise||Service(Site)!=Car.Frame||
        !Within(Rider,1,Path(Site,Car.Frame).Size-1)))return false;
    if(!Active())return !Joined&&!Day&&!Build&&!Stage&&!Agenda&&!Pacts;
    if((Stage==Hail&&Build)||(Stage>=Transfer&&Build<3)||(Stage<Transfer&&Hop.Seconds!=0))return false;
    if((Stage>=Surface)!=(Hop.Seconds==Journey::Duration))return false;
    if((Stage==Docket)!=(Agenda!=0)||(Agenda&&Answer(Agenda)))return false;
    if(Joined&&(!(Joined&1)||Stage<Surface))return false;
    if(!Joined&&(Stage>Surface||Site||Day||Storm||Convoy!=-1))return false;
    if(InPort()&&(Took!=Site||(Joined&&!Nearby(Site))))return false;
    if(Convoy>=0&&!Requested(Convoy))return false;
    if(Forecast>=0&&(!Forecast||!Available(Joined,Forecast)))return false;
    return true;
}
} // namespace M11
