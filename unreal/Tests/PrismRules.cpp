// SPDX-License-Identifier: MIT
#include "PrismJourney.h"
#include "PrismSurvey.h"
#include "PrismGathering.h"
#include "PrismScenario.h"
#include "PrismOutlook.h"
#include "PrismTransport.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include <cstring>
using namespace PP7;
static int checks=0;
static void verify(bool b,int n){
    ++checks;
    if(!b){std::fprintf(stderr,"failed check at line %d after %d checks\n",n,checks);std::exit(2);}
}
#define CHECK(condition) verify(!!(condition),__LINE__)
static void report(const State& x){
    auto f=x.Flow();
    std::printf("t %.2fh  awake %d | rank %d | gate %x  kWh %.1f %+.1f  food %.1f L %.1f T %.1f M %.1f trust %.1f end %d\n",
        x.Hour(),x.AwakeCount(),x.Computer(),x.Attuned,x.Charge,f.Net(),x.Meals,x.Water,x.Temp,x.Metal,x.Trust,x.Finish);
    for(int i=0;i<Sites;++i)std::printf("%d:%d/%d ",i,x.D[i].Tier,int(x.D[i].Wear));
    std::puts("");
}
static void answer(State& x,bool left=true){
    if(!x.Command)return;
    auto ok=x.Resolve(left);if(ok!=Accepted)ok=x.Resolve(!left);CHECK(ok==Accepted);
}
static void step(State& x){
    if(x.Command){int tick=x.Clock;x.Tick();CHECK(x.Clock==tick);}
    answer(x,x.Command!=Wires&&x.Command!=GreySky);
    x.Tick();
    if(!x.Valid()){report(x);CHECK(false);}
}
static void weather(){
    State s;s.Start(0,0);CHECK(s.Wake(Mechanic)==Accepted);
    CHECK(Outlook(s,1).Window==4*Hours);s.A[Pilot].Awake=1;
    CHECK(Outlook(s,1).Window==7*Hours);s.D[Forecast].Tier=1;
    CHECK(Outlook(s,1).Window==13*Hours);
    s.D[Switchyard].Tier=s.D[Array].Tier=s.D[Thermion].Tier=2;
    s.Attuned=(1<<Power)|(1<<Compute);s.A[Kite].Awake=s.A[Wren].Awake=1;
    s.Seen=(1<<Crises)-1;s.Clock=56*Hours;
    CHECK(s.SetCompanion(true)==Accepted);CHECK(s.Valid());
    const int head=s.HistoryHead;
    for(int mode=0;mode<3;++mode){
        Outlook view(s,mode);
        CHECK(view.Window==21*Hours);CHECK(s.HistoryHead==head&&s.Clock==56*Hours&&s.Heater==1);
        State branch=s;branch.Heater=mode;
        for(int j=0;j<=view.Span;++j){
            const auto& p=view.Time[j];
            CHECK(p.Charge==branch.Charge&&p.Temp==branch.Temp&&p.Meals==branch.Meals&&p.Water==branch.Water);
            if(j<view.Span)branch.Tick();
        }
    }
    s.Charge=0;s.Clock=68*Hours;Outlook failsafe(s,2);
    CHECK(failsafe.Offline&&failsafe.Span==1&&failsafe.FirstDark==0);CHECK(s.Lina);
    CHECK(s.SetCompanion(false)==Accepted);s.Charge=91;s.Seen=0;s.Clock=61*Hours;
    Outlook event(s,2);CHECK(event.Decision&&event.Span==1);
    s.Clock=TrialHours*Hours-2;s.Seen=(1<<Crises)-1;
    Outlook last(s,1);CHECK(last.Span==2&&last.Terminal);
}
static void rackChoice(){
    auto fields=[](State s){
        std::vector<double> data;
        auto writer=[&](auto&... args){(data.push_back(double(args)),...);};
        s.Fields(writer);return data;
    };
    auto denied=[&](State& s,Result reason){
        auto before=fields(s);
        CHECK(s.Consent()==reason);CHECK(s.SetCompanion(true)==reason);
        CHECK(before==fields(s));CHECK(s.Valid());
    };
    for(int first=0;first<3;++first){
        State s;s.Start(0,0);CHECK(s.Wake(first)==Accepted);
        denied(s,NoLink);
        s.D[Switchyard].Tier=s.D[Array].Tier=s.D[Thermion].Tier=2;
        s.Attuned=(1<<Power)|(1<<Compute);s.A[Kite].Awake=s.A[Wren].Awake=1;
        s.Seen=(1<<Crises)-1;s.Clock=56*Hours;
        s.Charge=21.999f;denied(s,NoEnergy);
        s.Charge=22;CHECK(s.Consent()==Accepted);
        const auto snapshot=fields(s);
        for(int repeat=0;repeat<12;++repeat){
            CHECK(s.Consent()==Accepted);
            Outlook projection(s,repeat%3);
            CHECK(projection.Window<21*Hours);
            CHECK(fields(s)==snapshot);
        }
        State dim=s;dim.D[Switchyard].Tier=1;dim.D[Thermion].Tier=0;dim.Heater=2;
        CHECK(dim.Flow().Net()<2.6f);denied(dim,NoPower);
        auto off=s;CHECK(off.SetStation(Array,false)==Accepted);
        denied(off,NoLink);CHECK(off.SetStation(Array,true)==Accepted);
        CHECK(!off.Lina&&!off.LinaEver&&!off.Auto);
        CHECK(s.SetCompanion(true)==Accepted);
        CHECK(s.Charge==14&&s.Threads()==2&&!s.Auto&&!s.Running(Kite));
        denied(s,Already);
        s.Auto=1;
        CHECK(s.SetCompanion(false)==Accepted);
        CHECK(!s.Lina&&!s.Auto&&s.LinaEver&&s.Threads()==0&&s.Charge==14);
        CHECK(s.Running(Kite));denied(s,NoEnergy);
        s.Charge=22;
        CHECK(s.SetCompanion(true)==Accepted);
        CHECK(s.Charge==14&&!s.Auto);
    }
}
static void switchgear(){
    State s;s.Start(0,1);CHECK(s.Access(0)==InvalidState);CHECK(s.Wake(Pilot)==Accepted);
    CHECK(s.Access(0)==Accepted);CHECK(s.Access(1)==NoPower);CHECK(s.Access(2)==NoPath);
    CHECK(s.Transfer(0,1,-1)==NoLink);CHECK(s.Transfer(15,1,10)==BadTarget);
    CHECK(s.Transfer(0,3,10)==BadTarget);CHECK(s.ReserveRoute==0);
    s.D[Switchyard].Tier=1;s.D[Passage].Tier=1;s.Attuned=(1<<Power)|(1<<Life);s.A[Wren].Awake=1;
    CHECK(s.Valid());
    for(int bank=0;bank<3;++bank)for(int output:{1,2}){
        int count=0;
        for(int mask=0;mask<16;++mask){
            auto a=s;a.Charge=.0f;a.Dark=33;a.Temp=-6;a.HeatStrike=17;a.A[Pilot].Stress=15;
            const auto r=a.Transfer(bank,output,mask);
            if(r==Accepted){
                ++count;CHECK(a.Spent(bank)==output);CHECK(a.Valid());CHECK(!a.LinaEver);
                CHECK(a.Transfer(bank,3-output,mask)==Already);
                CHECK(a.Transfer(bank,output,mask)==Already);
                CHECK(a.Charge==(output==1?18.f:0.f));CHECK(a.Temp==(output==2?1.f:-6.f));
                CHECK(a.A[Pilot].Stress==(output==1?15:6));
                CHECK(a.Dark==(output==1?0:33));CHECK(a.HeatStrike==(output==2?0:17));
                auto full=s;full.Charge=full.MaxCharge();full.Temp=28;
                CHECK(full.Transfer(bank,output,mask)==StorageFull);CHECK(!full.Spent(bank));
            }else{
                CHECK(r==NoLink);CHECK(!a.Spent(bank));CHECK(a.Charge==0&&a.Temp==-6);
            }
        }
        CHECK(count==1);
    }
    CHECK(s.Transfer(0,1,10)==Accepted);CHECK(s.Transfer(1,2,5)==Accepted);CHECK(s.Transfer(2,2,9)==Accepted);
    CHECK(s.Valid());CHECK(s.ReserveRoute==41);
    s.ReserveRoute=3;CHECK(!s.Valid());
}
static void samples(){
    State x;x.Start(0,2);
    CHECK(x.Valid());CHECK(x.Capacity()==1);CHECK(!x.Lina&&!x.LinaEver);
    CHECK(x.SetCompanion(true)!=Accepted);
    CHECK(x.Wake(Geologist)==Accepted);CHECK(x.Wake(Pilot)==NoPower);
    CHECK(x.Connect(Power)==NoLink);CHECK(x.SetCompanion(true)==NoLink);
    CHECK(x.Send(Geologist,Switchyard,Build)==Accepted);
    float left=x.Metal;
    for(int i=0;i<7;i++)step(x);
    float work=x.D[Switchyard].Work;CHECK(work>0);
    CHECK(x.Recall(Geologist)==Accepted);
    CHECK(x.D[Switchyard].Work==work);CHECK(x.Metal==left);
    CHECK(x.Send(Rook,Switchyard,Build)==Accepted);
    CHECK(x.Metal==left);
    for(int i=0;i<45&&!x.Intact(Switchyard);i++)step(x);
    CHECK(x.Intact(Switchyard));CHECK(x.Command==Wires);CHECK(x.Clock<59);
    answer(x,false);CHECK(x.Connect(Power)==Accepted);CHECK(x.Connect(Power)==Already);
    CHECK(x.Capacity()==2);
    CHECK(x.Wake(Pilot)==Accepted);CHECK(x.Wake(Mechanic)==NoPath);
    CHECK(x.Send(Pilot,Melt,Build)==CutOff);
    CHECK(x.Fly(Stores)==Accepted);CHECK(x.Fly(Stores)==TooSoon);
    CHECK(x.Send(Pilot,Melt,Build)==Busy);
    for(int i=0;i<10;i++)step(x);
    CHECK(x.Returns==1);CHECK(x.AirTime==0);
    CHECK(x.Send(Wren,Array,Build)==Accepted);
    CHECK(x.SetCompanion(true)==NoLink);
    for(int i=0;i<70&&!x.Intact(Array);++i)step(x);
    answer(x);
    CHECK(x.Connect(Compute)==Accepted);
    CHECK(x.Capacity()==4&&x.A[Kite].Awake);CHECK(!x.Lina&&!x.LinaEver);
    CHECK(x.Send(Kite,Breakers,Build)==Accepted);
    CHECK(x.SetCompanion(true)==NeedsRecall);
    CHECK(x.Recall(Kite)==Accepted);
    x.D[Thermion].Tier=1;x.D[Melt].Tier=1;x.Charge=60;
    CHECK(x.SetCompanion(true)==Accepted);
    CHECK(x.LinaEver&&x.Lina&&!x.Auto);CHECK(x.Charge==52);
    CHECK(x.Send(Kite,Breakers,Build)==NoThreads);
    CHECK(x.SetStation(Array,false)==NeedsRecall);
    for(int charter=0;charter<Charters;++charter){
        auto y=x;y.Scheme=charter;float active=y.Flow().Net();
        CHECK(y.SetCompanion(false)==Accepted);CHECK(std::abs(y.Flow().Net()-active-2.6f)<.0001f);
    }
    const float with=x.Flow().Net();CHECK(x.SetCompanion(false)==Accepted);
    CHECK(std::abs(x.Flow().Net()-with-2.6f)<.0001f);
    CHECK(x.SetCompanion(true)==Accepted);
    x.Auto=1;x.Charge=.1f;step(x);CHECK(!x.Lina&&!x.Auto&&x.LinaEver);
    for(int i=0;i<20;i++)step(x);
    CHECK(!x.Lina); // restoration must be a fresh opt-in
    x.Charge=71;x.Trust=30;x.A[Pilot].Fatigue=71;
    answer(x);CHECK(x.Enact(Overtime)==NoVote);
    CHECK(x.Enact(Overtime,true)==Accepted);CHECK(x.Trust==14);
    CHECK(x.Enact(Rested)==TooSoon);
    State helper;helper.Start(0,1);helper.Wake(Pilot);
    CHECK(helper.Send(Rook,Breakers,Build,true)==Accepted);
    CHECK(helper.RemoteReady(Rook)==TooSoon);
    for(int i=0;i<20&&helper.A[Rook].Out;i++)step(helper);
    float initial=helper.Charge;
    CHECK(helper.Assist(Rook)==Accepted);CHECK(helper.Charge==initial-2.f);
    CHECK(helper.Assist(Rook)==Already);
    for(int i=0;i<30&&!helper.Intact(Breakers);i++)step(helper);
    CHECK(helper.Intact(Breakers));
    State corrupted=x;corrupted.A[Rook].Target=Sites+1;CHECK(!corrupted.Valid());
    corrupted=x;corrupted.Charge=NAN;CHECK(!corrupted.Valid());
    corrupted=x;corrupted.Lina=0;corrupted.Auto=1;CHECK(!corrupted.Valid());
}
// The planner uses only public orders. Never edit campaign resources or timers
// here. A no-companion run needs a separate, valid completion path.
static State finish(int hero,int route,bool companion,int shore,int rating,int style){
    float lowest=999.f,lowC=999.f,lowN=999.f;
    State x;x.Start(shore,rating);CHECK(x.Wake(hero)==Accepted);
    for(int k=0;k<TrialHours*Hours&&!x.Finish;++k){
        CHECK(x.Clock==k);CHECK(x.Valid());
        if(x.Command){
            bool choose=x.Command!=Wires&&x.Command!=Signal&&x.Command!=GreySky;
            if(style==1)choose=!choose;
            answer(x,choose);
        }
        for(int g=0;g<Buses;g++)x.Connect(g);
        if(x.AwakeCount()<3&&x.Charge>35&&x.Meals>5&&x.Water>4)
            for(int h=0;h<3;h++)if(x.Wake(h)==Accepted)break;
        if(companion&&!x.Lina&&x.Consent()==Accepted&&x.On(Thermion)){
            CHECK(x.SetCompanion(true)==Accepted);x.Auto=1;
        }
        if(!companion)CHECK(!x.Lina&&!x.LinaEver&&!x.Auto);
        if(x.A[Pilot].Awake&&x.Clock>=x.NextFlight&&x.Charge>46&&x.Returns<10&&x.A[Pilot].Duty==Idle)
            x.Fly(x.Meals<12?Stores:Causeway);
        if(x.Flow().Storm>.32f&&x.Charge>32)x.Heater=2;
        else x.Heater=x.Charge<33?0:1;
        if(x.Scheme!=Reserve&&x.Hour()>10)x.Enact(Reserve);
        if(x.Ending(route)==Accepted){CHECK(x.Complete(route)==Accepted);break;}
        ReferenceOrders(x,companion,[&](int who,int site,int kind){
            return x.Send(who,site,kind)==Accepted;
        });
        step(x);
        if(x.Clock>=67*Hours&&x.Clock<81*Hours){
            lowest=std::min(lowest,x.Charge);lowC=std::min(lowC,x.Temp);lowN=std::min(lowN,x.Flow().Net());
        }
    }
    if(hero==0&&route==Shelter&&shore==0&&rating==0)std::printf("pressure late min battery %.1f temp %.1f net %.1f\n",lowest,lowC,lowN);
    if(x.Finish!=route||x.LinaEver!=int(companion)){
        std::printf("Route %d hero %d companion %d land %d flight %d style %d\n",route,hero,int(companion),shore,rating,style);
        report(x);
    }
    CHECK(x.Finish==route);CHECK(x.LinaEver==int(companion));CHECK(x.AwakeCount()==3);CHECK(x.Valid());
    return x;
}
static void flight(){
    for(std::uint32_t x:{0u,719u,720u,1439u,1440u,31103999u,4294967295u}){
        Journey sample;sample.BeginVoyage(x);const Int key=sample.Shore;
        CHECK(sample.Impact().north>=2880&&sample.Impact().north<4320);
        CHECK(sample.Impact().east>=-10800&&sample.Impact().east<10800);
        for(int p:{YardFilm,Destination,Handoff,LastBurn,DescentFilm,SelfCheck,Field})sample.Change(p);
        CHECK(sample.Shore==key&&sample.S.Landfall==sample.Impact().Shelf()&&sample.Valid());
        Journey copy=sample;CHECK(copy.Impact().north==sample.Impact().north&&copy.Impact().east==sample.Impact().east);
    }
    CHECK(ImpactSite::Decode(0).Shelf()==0&&ImpactSite::Decode(1).Shelf()==1);
    Journey bad;bad.Shore=ImpactSite::Count+2;CHECK(!bad.Valid());
    for(int i=0;i<Buses;++i){
        Router r;r.Begin(i);CHECK(!r.Ready());
        for(int j=0;j<9;++j)r.Press(r.Hint());
        CHECK(r.Ready());
    }
    for(int hz:{14,24,30,60,120,165})for(int shore:{0,1})for(bool aid:{false,true}){
        Journey j;j.Shore=shore;
        for(int phase:{Pilotage,LastBurn}){
            j.Change(phase);
            for(int k=0;k<hz*36&&!j.FlyingComplete();++k){
                auto input=[](float d){return std::abs(d)<1.3f?0.f:d>0?1.f:-1.f;};
                j.Steer(1.f/hz,aid?0:input(j.AimYaw()-j.Yaw),aid?0:input(j.AimPitch()-j.Pitch),true,aid);
                CHECK(j.Valid());
            }
            CHECK(j.FlyingComplete());
        }
        CHECK(j.Rank==(aid?0:3));j.Change(LastBurn);
        for(int k=0;k<38*hz;++k)j.Steer(1.f/hz,0,0,false,false);
        CHECK(j.Attempt==1);
        CHECK(NextAfterReel[2]==FlareFilm&&NextAfterReel[3]==LastBurn);
        CHECK(ResumePhase(LegacyIntercept)==FlareFilm);
    }
}
static void entropy(){
    std::mt19937 rng(7705);
    for(int run=0;run<170;++run){
        Journey j;j.Change(SelfCheck);j.Change(Field);auto& x=j.S;
        x.Wake(rng()%3);
        for(int t=0;t<TrialHours*6&&!x.Finish;t++){
            answer(x,(rng()%2)!=0);
            for(int op=0;op<4;op++){
                const int i=rng()%Units,s=rng()%Sites;
                switch(rng()%16){
                    case 0:x.SetCompanion((rng()%2)!=0);break;
                    case 1:x.Recall(i);break;
                    case 2:x.SetHeat(rng()%3);break;
                    case 3:x.SetStation(s,rng()%2);break;
                    case 4:x.Wake(i);break;
                    case 5:x.Connect(i);break;
                    case 6:x.Enact(rng()%Charters,(rng()%2)!=0);break;
                    case 7:x.Fly(s);break;
                    case 8:x.Send(i,s,1+rng()%5);break;
                    case 9:x.Assist(i);break;
                    default:x.Send(i,s,x.Action(s),rng()%2);break;
                }
                CHECK(j.Valid());
            }
            step(x);
            if(t%31==0){
                std::vector<float> saved;
                auto store=[&](auto&... a){(saved.push_back(float(a)),...);};
                j.Fields(store);
                int k=0;Journey out;
                auto read=[&](auto&... a){((a=static_cast<std::remove_reference_t<decltype(a)>>(saved[k++])),...);};
                out.Fields(read);
                CHECK(k==int(saved.size()));CHECK(out.Valid());
                CHECK(std::abs(j.S.Flow().Net()-out.S.Flow().Net())<.0001f);
            }
        }
    }
}
static void survey(){
    CHECK(SunHeight(0.f)<SunHeight(5.f));
    CHECK(SunHeight(6.f)<SunHeight(10.f)&&SunHeight(10.f)<SunHeight(12.f));
    CHECK(SunHeight(12.f)>.98f&&SunHeight(22.f)<.1f);
    for(int i=0;i<144*6;++i){
        CHECK(std::abs(SunHeight(i/6.f+24)-SunHeight(i/6.f))<.00001f);
    }
    for(int tier=0;tier<=2;tier++){
        State s;
        s.Start(1,3);CHECK(s.Wake(Pilot)==Accepted);
        s.D[Hangar].Tier=tier;
        CHECK(s.Fly(Breakers)==Accepted);
        const int duration=s.AirTime;
        CHECK(duration==(tier?5:9));
        const auto start=SurveyPath(s,0.);
        CHECK(start.Along==0.&&start.Clearance==0.);
        CHECK(start.Pad==(tier?Hangar:Berths));
        double prior=0.;
        for(int t=0;t<=duration*60;++t){
            // Take the hangar offline or finish it part way through this flight.
            if(t==80)s.D[Hangar].Tier=tier?0:2;
            s.Clock=t/60;s.AirTime=duration-t/60;
            const auto arc=SurveyPath(s,(t%60)/60.);
            CHECK(arc.Pad==start.Pad);
            CHECK(arc.Phase>=0.&&arc.Phase<=1.);
            CHECK(arc.Along>=0.&&arc.Along<=1.);
            CHECK(arc.Clearance>=0.&&arc.Clearance<=1.);
            CHECK(arc.Phase<=.5?arc.Along>=prior:arc.Along<=prior);
            if(t==duration*30)CHECK(arc.Along==1.&&arc.Clearance>.3&&arc.Clearance<.5);
            if(t==duration*60)CHECK(arc.Along==0.&&arc.Clearance==0.&&arc.Turn==1.);
            prior=arc.Along;
        }
    }
}
static void greeting(){
    for(int first=0;first<3;first++)for(int second=0;second<3;second++){
        if(first==second)continue;
        const int late=3-first-second;
        State s;s.Start(0,0);
        CHECK(s.Wake(first)==Accepted);
        CHECK(Gathering(s,2.).Count==1);
        CHECK(AfterRevival(s)==0&&s.Wake(second)==NoPower);
        s.D[Switchyard].Tier=1;
        CHECK(s.Connect(Power)==Accepted&&s.Valid());
        State empty=s;
        empty.D[Passage].Tier=1;empty.Stage=2;
        CHECK(AfterRevival(empty)==0);
        CHECK(empty.Wake(second)==Accepted&&AfterRevival(empty)==1&&empty.Valid());
        CHECK(s.Wake(second)==Accepted&&AfterRevival(s)==0);
        s.D[Passage].Tier=1;s.Stage=2;
        CHECK(s.Wake(late)==NoPath&&AfterRevival(s)==1);
        auto pair=Gathering(s,5.);
        CHECK(pair.Mark[first].LookAt==second&&pair.Mark[second].LookAt==first);
        CHECK(pair.Last==second&&!pair.Mark[late].Present);
        CHECK(s.Connect(Life)==Accepted&&s.Valid());
        CHECK(s.Wake(late)==Accepted&&AfterRevival(s)==2&&s.Valid());
        CHECK(Gathering(s,0.).Last==late);
        Gathering prev(s,0.);
        for(int tick=1;tick<=360;++tick){
            const Gathering room(s,tick/60.);
            for(int i=0;i<3;++i){
                const auto& m=room.Mark[i];
                const auto& old=prev.Mark[i];
                CHECK(m.Present&&m.LookAt!=i&&room.Mark[m.LookAt].Present);
                CHECK(std::hypot(m.X-old.X,m.Y-old.Y)<2.2);
                for(int j=0;j<i;j++)CHECK(std::hypot(m.X-room.Mark[j].X,m.Y-room.Mark[j].Y)>146.);
            }
            prev=room;
        }
        CHECK(prev.Mark[late].Y>prev.Mark[first].Y&&prev.Mark[first].X<0&&prev.Mark[second].X>0);
        for(int j=0;j<LogLength+1;j++)s.LogIt(Deployed,Rook,Melt);
        CHECK(Gathering(s,3.).Count==3);
    }
}
int main(){
    greeting();
    survey();
    flight();entropy();switchgear();weather();rackChoice();
    CHECK(CompletedFilm(true,true,false,false,60,58,1.9f));
    CHECK(!CompletedFilm(true,false,false,false,60,58,2.2f));
    CHECK(!CompletedFilm(true,true,true,false,60,58,2.2f));
    CHECK(!CompletedFilm(false,true,false,false,60,58,2.2f));
    CHECK(!CompletedFilm(true,false,false,true,60,59.999f-.02f,0));
    CHECK(CompletedFilm(true,false,false,false,60,59.94f,.25f));
    samples();
    int rounds=0;
    for(int hero=0;hero<3;++hero)for(int ending:{Shelter,PassageSouth})for(bool opt:{false,true})
        for(int shore:{0,1})for(int rank:{0,3})for(int style:{0,1}){
            auto x=finish(hero,ending,opt,shore,rank,style);
            if(rounds==0)report(x);
            ++rounds;
        }
    State idler;idler.Start(1,1);idler.Wake(Geologist);
    for(int j=0;j<Hours*TrialHours&&!idler.Finish;++j)step(idler);
    CHECK(idler.Finish>=Cold);
    std::printf("PP7 PASS %d legal campaigns + failure + %d assertions\n",rounds,checks);
}
