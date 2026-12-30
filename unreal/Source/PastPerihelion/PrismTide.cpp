// SPDX-License-Identifier: MIT
#include "PrismTide.h"

namespace PP7 {
Result State::Access(Int bank)const{
    if(!Started||Finish||Command)return InvalidState;
    if(bank<0||bank>=3)return BadTarget;
    if(Spent(bank))return Already;
    if(bank==1&&(!Has(Power)||!On(Switchyard)))return NoPower;
    if(bank==2&&(!Has(Life)||!On(Passage)))return NoPath;
    return Accepted;
}
Result State::Transfer(Int bank,Int output,Int mask){
    const Result check=Access(bank);
    if(check!=Accepted)return check;
    if(output!=1&&output!=2)return BadTarget;
    if(Potential(bank,mask)!=(output==1?48:36)||Bits(mask)!=2)return NoLink;
    if(output==1){
        if(Charge>=MaxCharge()-.01f)return StorageFull;
        Charge=std::min(MaxCharge(),Charge+18.f);
        Dark=0;
    }else{
        if(Temp>=27.99f)return StorageFull;
        Temp=std::min(28.f,Temp+7.f);
        if(Temp>=-4.f)HeatStrike=0;
        for(Int i=0;i<Rook;++i)if(A[i].Awake)A[i].Stress=std::max(0.f,A[i].Stress-9.f);
    }
    ReserveRoute|=output<<(bank*2);
    LogIt(ReserveUsed,bank,output);
    return Accepted;
}
Balance State::Flow()const{
    Balance f;
    f.Storm=StormAt(Hour());
    const float twilight=std::cos((Hour()-9.f)*.26179939f);
    f.Air=-35.f+7.5f*twilight-38.f*f.Storm+(Landfall?2.1f:0.f);
    const float people=float(AwakeCount());
    // Cells are kWh, production and load are kW. A five kW appliance consumes
    // exactly five kWh over six fixed steps, regardless of simulation speed.
    f.Watts=2.4f;
    f.Use=1.18f+.39f*(3-people)+.57f*people;
    const bool empty=Charge<.01f;
    const Int heat=empty?0:Heater;
    f.Use+=heat==0?.82f:heat==1?2.66f:5.63f;
    f.Heat=13.8f+(.438f*(f.Air+35.f))+(heat==0?-9.5f:heat==2?8.74f:0.f);
    if(!On(Switchyard))f.Heat-=4.3f;
    if(On(Passage))f.Heat+=2.23f*Tier(Passage);
    if(Has(Life))f.Heat+=2.5f;
    if(On(Geothermal))f.Heat+=3.31f;
    if(Option(Wires))f.Heat+=2.6f;
    if(Resolved(GreySky)&&!Option(GreySky))f.Heat+=2.3f;
    if(empty)f.Heat-=9.f;
    for(Int i=1;i<Sites;++i)if(On(i)){
        if(Map[i].Draw<0){
            float output=-Map[i].Draw*(D[i].Tier==2?1.49f:1.f);
            // Recover waste heat from the sealed start cartridges. The
            // cold junction benefits from cold air, then loses conduction
            // under rime. A jacket limits this loss during a storm.
            if(i==Thermion){
                const float gradient=Range((-f.Air-26.f)/44.f,0.f,1.f);
                const float fouling=Range((f.Storm-.58f)/.42f,0.f,1.f);
                output*=(.812f+.183f*gradient)*(1.f-(D[i].Shield>0?.154f:.483f)*fouling);
            }
            if(i==Switchyard)output*=(Has(Power)?1.f:.683f)*(Option(Wires)?.881f:1.f);
            if(i==Geothermal&&Resolved(Buried)&&!Option(Buried))output+=2.f;
            f.Watts+=output;
        }else{
            float cost=Map[i].Draw*(D[i].Tier==2?1.26f:1.f);
            if(i==Melt&&Water>=MaxWater()-.21f)cost*=.087f;
            if(i==Garden&&Meals>56)cost*=.087f;
            if(i==Relay&&Has(Navigation))cost*=.51f;
            if(i==Shelf)cost*=JobsAt(Shelf)?.91f:.119f;
            if(i==Array&&Has(Compute))cost*=.817f;
            if(i==Hangar&&AirTime==0)cost*=.132f;
            if(i==Array&&Option(Algorithm))cost*=.564f;
            f.Use+=cost;
        }
        if(D[i].Shield>0)f.Use+=.087f;
        // The longer the heat main becomes, the more energy its return leg
        // needs on cold nights. A winterised district has a shorter exposed run.
        if(i!=Breakers&&i!=Stores&&i!=Recorder&&i!=Causeway){
            const float metres=(std::abs(Map[i].X)+std::abs(Map[i].Y))*.01f;
            f.Use+=(.14f+.00072f*metres+(.31f+.00181f*metres)*f.Storm)*(D[i].Shield>0?.58f:1.f);
        }
    }
    f.Meals=-people*(Scheme==Rations?.073f:.104f);
    f.Water=-people*(Scheme==Rations?.083f:.114f);
    if(On(Melt)&&!empty&&Water<MaxWater()-.21f)f.Water+=(.713f+.43f*(D[Melt].Tier-1))*(A[Geologist].Awake?1.14f:1.f);
    if(On(Garden)&&!empty&&Meals<=56&&Temp>0&&Water>0){
        f.Meals+=(.339f+.164f*(D[Garden].Tier-1))*(A[Geologist].Awake?1.18f:1.f)*(Option(SeedCase)?1.27f:1.f);
        f.Water-=.178f;
    }
    if(AirTime>0)f.Use+=1.54f;
    for(Int i=0;i<Units;++i)if(A[i].Duty!=Idle)f.Use+=i<Rook?.119f:(i==Kite?1.16f:.681f);
    if(Scheme==Reserve)f.Use*=.856f;
    const float surge=Range((f.Storm-.48f)/.52f,0.f,1.f);
    f.Use+=surge*surge*(Clock>=60*Hours?9.31f:5.79f)*(Has(Deflection)?.837f:1.f);
    if(Clock>=64*Hours)f.Heat-=4.5f*f.Storm;
    if(Scheme==Overtime)f.Use*=1.073f;
    if(Has(Deflection))f.Use-=.41f*f.Storm;
    // The separate inference rack is a fixed load. Overtime and reserve
    // charters affect work systems, not the figures shown on consent.
    f.Use+=Lina*2.6f;
    return f;
}
float State::Pace(Int unit,Int site)const{
    if(!ValidUnit(unit)||!ValidSite(site))return 0;
    const auto& a=A[unit];const float storm=StormAt(Hour());
    const bool machine=unit>=Rook;
    float rate=machine?(unit==Rook?.871f:unit==Wren?.951f:1.164f):1.078f;
    if(!machine){
        if(Map[site].Specialist==unit)rate*=1.68f;
        if(unit==Mechanic&&(site==Battery||site==Breakers||site==Thermion||site==Array))rate*=1.17f;
        if(unit==Pilot&&site==Recorder)rate*=1.28f;
        rate*=1.f-.0048f*a.Fatigue-.003f*a.Stress;
        if(Scheme==Overtime)rate*=1.36f;
    }else{
        if(Map[site].Specialist==Rook)rate*=1.26f;
        if(A[Mechanic].Awake)rate*=1.094f;
        if(Has(Compute))rate*=1.17f;
        if(Lina)rate*=1.15f;
        if(Charge<=.01f)rate*=.371f; // internal emergency cell
    }
    if(Scheme==Reserve)rate*=.82f;
    if(site!=Passage&&site!=Array&&site!=Switchyard)rate*=1.f-storm*(Has(Deflection)?.177f:machine?.343f:.512f);
    if(On(Forecast))rate*=1.f+.117f*storm;
    if(Trust<28&&!machine)rate*=.782f;
    if(Scheme==MutualAid&&JobsAt(site)>1)rate*=1.227f;
    if(Resolved(Algorithm)&&!Option(Algorithm))rate*=1.051f;
    return Range(rate,.133f,2.83f);
}
Int State::Travel(Int unit,Int site)const{
    if(!ValidSite(site)||!ValidUnit(unit))return 0;
    float x=float(Map[site].X-Map[Berths].X),y=float(Map[site].Y-Map[Berths].Y);
    float speed=unit<Rook?3918.f:5706.f; // includes suit checks and cable placement
    if(A[Pilot].Awake)speed*=1.27f;
    if(On(Hangar))speed*=1.16f;
    return 1+Int(std::ceil(std::sqrt(x*x+y*y)/speed*(1.f+.49f*StormAt(Hour()))));
}
Int State::Price(Int site,Int kind)const{
    if(!ValidSite(site))return 0;
    if(kind==Build)return Map[site].Credit;
    if(kind==Expand)return 5+Map[site].Credit/2;
    if(kind==Reinforce)return 3;
    if(kind==Patch)return 0;
    return 0;
}
float State::Labour(Int site,Int kind)const{
    if(!ValidSite(site))return 0;
    if(kind==Build)return Map[site].Labour;
    if(kind==Expand)return 1.65f+.64f*Map[site].Labour;
    if(kind==Reinforce)return 1.66f;
    if(kind==Patch)return .83f+D[site].Wear*.0231f;
    if(kind==Collect)return site==Breakers?2.56f:site==Stores?3.53f:4.08f;
    return 0.f;
}
Int State::Action(Int site)const{
    if(!ValidSite(site)||site==Berths)return Idle;
    const auto& d=D[site];
    if(d.Job!=Idle)return d.Job;
    if(!d.Tier)return Build;
    if(d.Wear>=77.f)return Patch;
    if(site==Breakers||site==Shelf||site==Stores)return Collect;
    return d.Tier==1?Expand:Reinforce;
}
Result State::Eligible(Int unit,Int site,Int kind)const{
    if(Finish||Command||!Started)return InvalidState;
    if(!ValidUnit(unit)||!ValidSite(site)||site==Berths||kind<=Idle||kind>=Return)return BadTarget;
    if(!Running(unit))return unit==Kite&&Lina?NoThreads:NoUnit;
    const auto& a=A[unit];const auto& d=D[site];
    if(a.Duty!=Idle||(unit==Pilot&&AirTime))return Busy;
    if(unit>=Rook&&Threads()>=Capacity())return NoThreads;
    if(unit<Rook&&unit!=First&&!Intact(Passage))return CutOff;
    if(unit<Rook&&(a.Fatigue>82.f||a.Stress>79.f))return TooTired;
    if(d.Job!=Idle)return d.Job==kind?Accepted:Busy;
    if(kind==Build){
        if(d.Tier)return Already;
        if(!Intact(Map[site].Before))return NoPath;
        if(site==Passage&&!Has(Power))return NoLink;
        if(site==Garden&&!On(Melt))return NoWater;
        if(site==Geothermal&&!On(Shelf))return NoData;
        if(site==Relay&&!Has(Compute))return NoLink;
        if(site==Causeway&&!On(Hangar))return Grounded;
    }else{
        if(!d.Tier)return NoPath;
        if(kind!=Patch&&!Intact(site))return Locked;
        if(kind==Expand && d.Tier>=2)return Already;
        if(kind==Collect){
            if(site!=Breakers&&site!=Shelf&&site!=Stores)return BadTarget;
            if(!On(site))return Locked;
            if((site==Stores&&Meals>=66)||(site!=Stores&&Metal>=243))return StorageFull;
        }
        if(kind==Reinforce&&d.Shield>8.f)return Already;
        if(kind==Patch&&d.Wear<.5f)return Already;
    }
    return Metal+.0001f>=Price(site,kind)?Accepted:NoMetal;
}
Result State::Send(Int unit,Int site,Int kind,bool cycle){
    const auto valid=Eligible(unit,site,kind);
    if(valid!=Accepted)return valid;
    auto& d=D[site];auto& a=A[unit];
    if(!d.Job){
        Metal-=Price(site,kind);d.Job=kind;d.Assisted=0;d.Work=0;d.Need=Labour(site,kind);
    }
    a.Duty=d.Job;a.Target=site;a.Out=a.OutMax=Travel(unit,site);a.Home=a.HomeMax=0;
    a.Loop=cycle&&(site==Breakers||site==Shelf||site==Stores);
    LogIt(Deployed,unit,site);
    return Accepted;
}
Result State::RemoteReady(Int i)const{
    if(!Started||Command||Finish||i<Rook||i>=Units||!Running(i))return NoUnit;
    const auto& u=A[i];
    if(u.Duty==Idle||u.Duty>=Return||u.Out||!ValidSite(u.Target))return TooSoon;
    if(D[u.Target].Assisted)return Already;
    if(Charge<2.f)return NoEnergy;
    return Accepted;
}
Result State::Assist(Int i){
    auto can=RemoteReady(i);if(can!=Accepted)return can;
    const Int site=A[i].Target;auto& d=D[site];
    Charge-=2.f;
    d.Assisted=1;d.Work+=d.Need*.378f;
    LogIt(Piloted,i,site);
    if(d.Work>=d.Need)Arrive(site);
    return Accepted;
}
void State::ReturnUnit(Int i,bool begun){
    auto& a=A[i];
    if(a.Duty==Idle||a.Duty==Return)return;
    a.HomeMax=a.OutMax>0?a.OutMax:1;
    a.Home=begun?a.HomeMax:a.HomeMax-a.Out;
    a.Duty=Return;
    if(a.Home<1)Land(i);
}
Result State::Recall(Int unit){
    if(Finish||!ValidUnit(unit)||Command)return InvalidState;
    auto& a=A[unit];
    if(a.Duty==Idle)return Already;
    a.Loop=0;
    if(a.Duty==Return)return Accepted;
    LogIt(Recalled,unit,a.Target);
    ReturnUnit(unit,false); // d.Work and the committed supplies remain at the site
    return Accepted;
}
void State::Land(Int i){
    auto& a=A[i];
    Int site=a.Target;const bool repeat=a.Loop!=0;
    a.Target=-1;a.Out=a.OutMax=a.Home=a.HomeMax=a.Loop=a.Duty=0;
    if(repeat&&Running(i)&&!Finish&&site!=Berths&&Send(i,site,Collect,true)==Accepted)return;
    LogIt(Returned,i,site);
}
void State::Arrive(Int site){
    auto& d=D[site];const Int done=d.Job;
    int hands=0;bool expert=false;
    for(Int i=0;i<Units;++i)if(A[i].Target==site&&A[i].Duty==done&&A[i].Out==0){
        ++hands;expert|=Map[site].Specialist==i;
        A[i].Jobs++;
        if(i<Rook)TrustBy(.69f);
    }
    if(done==Build||done==Expand){
        d.Tier=done==Build?1:2;d.Wear=0;d.Offline=0;
        if(site==Switchyard&&done==Build){Charge+=19.f;TrustBy(4);}
        if(site==Passage&&done==Build){TrustBy(6);Stage=2;LogIt(PassageOpen);}
        if(site==Shelf&&done==Build){Metal+=8.f;Water+=3;}
        if(site==Recorder&&done==Build){TrustBy(5);Charge+=6;}
        if(site==Melt&&done==Build)Water+=4;
        if(site==Battery)Charge+=17.f;
        if(site==Garden)Meals+=2.5f;
        if(site==Causeway&&done==Build)TrustBy(3);
        LogIt(done==Build?Built:Upgraded,site,d.Tier);
    }
    if(done==Reinforce){d.Shield=36.f;d.Wear=0;LogIt(Guarded,site);}
    if(done==Patch){d.Wear=0;LogIt(Restored,site);}
    const bool first=(done==Build&&(site==Breakers||site==Stores));
    if(first||done==Collect){
        ++d.Batches;
        const float bonus=1.f+(expert?.19f:0.f)+(hands>1?.11f:0.f)+.38f*(d.Tier-1);
        if(site==Stores){
            float meals=(d.Batches<=3?5.f:2.77f)*bonus;
            Meals+=meals;Water+=1.7f*bonus;LogIt(Harvest,site,Int(meals));
        }else{
            float metal=(site==Shelf?18.f:(d.Batches>5?7.f:11.f))*bonus;
            if(Option(Buried))metal*=1.14f;
            Metal+=metal;LogIt(BroughtBack,site,Int(metal));
        }
    }
    d.Job=Idle;d.Need=0;d.Work=0;
    for(Int i=0;i<Units;++i)if(A[i].Target==site&&A[i].Duty==done)ReturnUnit(i,A[i].Out==0);
    ClipStores();
}


Result State::AllowWake(Int human)const{
    if(!ValidHuman(human)||Finish||Command)return InvalidState;
    if(A[human].Awake)return Already;
    if(!Started)return Accepted;
    if(!Has(Power)||!On(Switchyard))return NoPower;
    if(AwakeCount()==2&&(!On(Passage)||!Has(Life)))return NoPath;
    if(Charge<13.f)return NoEnergy;
    if(Temp<3)return NoHeat;
    if(Water<2)return NoWater;
    if(Meals<2)return NoFood;
    return Accepted;
}
Result State::Wake(Int human){
    const Result r=AllowWake(human);
    if(r!=Accepted)return r;
    if(!Started){First=human;Started=1;}
    else{Charge-=13.f;Water-=1.3f;Meals-=1.f;TrustBy(4.3f);}
    A[human].Awake=1;
    LogIt(Awakened,human,AwakeCount());
    return Accepted;
}
Result State::LinkReady(Int gate)const{
    if(!ValidGate(gate)||!Started||Command||Finish)return InvalidState;
    if(Has(gate))return Already;
    if(!On(Link[gate]))return NoLink;
    if(gate!=Power&&!Has(Power))return NoPower;
    if(Charge<GateCost[gate])return NoEnergy;
    return Accepted;
}
Result State::Connect(Int gate){
    auto can=LinkReady(gate);if(can!=Accepted)return can;
    Charge-=GateCost[gate];Attuned|=1<<gate;
    if(gate==Power)A[Wren].Awake=1;
    if(gate==Compute)A[Kite].Awake=1;
    if(gate==Life)Temp=Range(Temp+2,-64,28);
    if(gate==Memory)TrustBy(8);
    LogIt(Connected,gate,Computer());
    return Accepted;
}
Result State::Consent()const{
    if(!Started||Command||Finish)return InvalidState;
    if(Lina)return Already;
    if(!Has(Compute)||!Has(Power)||!On(Array)||!On(Switchyard))return NoLink;
    if(A[Kite].Duty!=Idle)return NeedsRecall;
    if(Capacity()-Threads()<2)return NoThreads;
    if(Charge<22)return NoEnergy; // spin-up + one emergency buffer
    if(Flow().Net()<2.6f)return NoPower;
    return Accepted;
}
Result State::SetCompanion(bool on){
    if(Finish||Command||!Started)return InvalidState;
    if(on){
        const auto can=Consent();if(can!=Accepted)return can;
        Charge-=8;LinaEver=1;Lina=1;Auto=0;LogIt(CompanionOn);
    }else{
        if(!Lina)return Already;
        Lina=0;Auto=0;LogIt(CompanionOff);
    }
    return Accepted;
}
Result State::SetStation(Int site,bool enabled){
    if(!Started||Finish||Command||!ValidSite(site)||site==Berths||Map[site].Draw<=0)return BadTarget;
    if(!Intact(site))return Locked;
    if(bool(D[site].Offline)!=enabled)return Already;
    if(!enabled){
        if(site==Array&&(Lina||A[Kite].Duty!=Idle))return NeedsRecall;
        if(site==Hangar&&AirTime>0)return Busy;
        if(JobsAt(site))return Busy;
    }
    D[site].Offline=enabled?0:1;LogIt(Policy,site,enabled?3:2);
    return Accepted;
}
Result State::SetHeat(Int level){
    if(level<0||level>2||!Started||Finish||Command)return InvalidState;
    Heater=level;LogIt(Policy,level,1);return Accepted;
}
Result State::Fly(Int site){
    if(!Started||Finish||Command||!ValidSite(site)||site==Berths)return BadTarget;
    if(!A[Pilot].Awake||A[Pilot].Duty!=Idle)return NoOperator;
    if(AirTime||Clock<NextFlight)return TooSoon;
    if(Charge<6)return NoEnergy;
    if(Flow().Storm>.72f&&!On(Hangar))return Grounded;
    Charge-=6;FlyTo=site;AirTime=On(Hangar)?5:9;
    NextFlight=Clock+(Tier(Hangar)==2?4:On(Hangar)?6:11)*Hours;
    LogIt(Flown,site);return Accepted;
}
Int State::Opinion(Int human,Int act)const{
    if(!ValidHuman(human)||!A[human].Awake||act<0||act>=Charters)return 0;
    const auto& a=A[human];
    const bool urgent=Charge<35||ToClear()>0;
    switch(act){
    case Rested:return a.Fatigue>37||a.Stress>14||!urgent||human!=Mechanic?1:-1;
    case Overtime:return a.Fatigue<43&&Trust>38&&(human==Mechanic||urgent||human==Pilot)?1:-1;
    case Rations:return Meals<6||Water<4||(human!=Geologist&&AwakeCount()==3)?1:-1;
    case Reserve:return urgent||human!=Pilot||!Intact(Hangar)?1:-1;
    case MutualAid:return (Trust>40||human==Geologist)&&a.Fatigue<72?1:-1;
    default:return 0;
    }
}
Result State::Enact(Int act,bool overrideVote){
    if(Finish||Command||!Started||act<0||act>=Charters)return InvalidState;
    if(Clock<NextPolicy)return TooSoon;
    if(act==Scheme)return Already;
    int yes=0;
    for(int i=0;i<Rook;++i)yes+=Opinion(i,act)>0;
    if(yes*2<=AwakeCount()){
        if(!overrideVote)return NoVote;
        TrustBy(-16);LogIt(VoteLost,act,yes);
    }else TrustBy(2.1f);
    Scheme=act;NextPolicy=Clock+8*Hours;LogIt(Policy,act);return Accepted;
}
Result State::Resolve(bool firstOption){
    if(!Command||Finish)return InvalidState;
    const Int crisis=Command;
    switch(crisis){
    case Wires:
        if(firstOption){if(Metal<3)return NoMetal;Metal-=3;TrustBy(4);}
        else{Charge+=13;TrustBy(-2);}
        break;
    case Buried:
        if(firstOption){if(Charge<8)return NoEnergy;Charge-=8;Metal+=14;}
        else{Water+=6;TrustBy(3);}
        break;
    case SeedCase:
        if(firstOption){if(Meals<2)return NoFood;Meals-=2;TrustBy(5);}
        else{Meals+=7.5f;TrustBy(-4);}
        break;
    case Algorithm:
        // This is a vote on shutdown reserves. Neither option activates an assistant.
        if(firstOption){if(Metal<6)return NoMetal;Metal-=6;}
        else{Metal+=4;TrustBy(2);}
        break;
    case Promise:
        if(firstOption){PromiseDue=Clock+17*Hours;TrustBy(6);LogIt(Pledge,Passage);}
        else{Charge+=8;TrustBy(-3);}
        break;
    case LostCrew:
        if(firstOption){if(Charge<11)return NoEnergy;Charge-=11;TrustBy(11);Gear|=1;}
        else{Metal+=9;TrustBy(-8);}
        break;
    case Signal:
        if(firstOption){if(Water<3)return NoWater;Water-=3;Metal+=8;Evacuation=1;}
        else{Meals+=3;TrustBy(4);}
        break;
    case GreySky:
        if(firstOption){if(Metal<9)return NoMetal;Metal-=9;Charge+=37;for(Int i:{Melt,Thermion,Geothermal})if(Intact(i))D[i].Shield=27;}
        else{TrustBy(-3);for(auto& a:A)if(a.Awake)a.Fatigue=Range(a.Fatigue+8,0,100);}
        break;
    case LastWatch:
        if(firstOption){if(Water<2)return NoWater;Water-=2;TrustBy(6);}
        else{Charge+=12;TrustBy(-1);}
        break;
    default:return InvalidState;
    }
    if(firstOption)ChoiceA|=1<<crisis;
    Command=NoDecision;LogIt(Answered,crisis,firstOption?1:2);ClipStores();
    return Accepted;
}
// A recommended next action. Negative values are specific interventions, not
// targets on the ice. Other legal orders can be issued at any time.
Int State::Goal()const{
    if(!Started)return -1;
    if(!Intact(Switchyard))return Switchyard;
    if(!Has(Power))return -2;
    if(Meals<4&&!On(Garden))return Stores;
    if(Water<4&&!On(Melt))return Melt;
    if(Charge<31&&Tier(Switchyard)<2&&!On(Thermion)&&Metal>=Price(Switchyard,Expand))return Switchyard;
    if(!Intact(Breakers))return Breakers;
    if(AwakeCount()==1&&Charge>=16&&Temp>3&&Meals>=2&&Water>=2)return -3;
    if(!Intact(Melt))return Melt;
    if(!On(Melt))return -100-Melt;
    if(Metal<9)return Breakers;
    if(!Intact(Thermion))return Thermion;
    if(!Intact(Passage))return Metal>=Map[Passage].Credit?Passage:Breakers;
    if(!Has(Life))return On(Passage)?-4:-100-Passage;
    if(AwakeCount()<3&&AllowWake(!A[0].Awake?0:!A[1].Awake?1:2)==Accepted)return -3;
    if(!Intact(Array))return Metal>=Map[Array].Credit?Array:Breakers;
    if(!On(Array))return -100-Array;
    if(!Has(Compute))return -5;
    if(!Intact(Shelf))return Shelf;
    if(!Intact(Garden))return Metal>=Map[Garden].Credit?Garden:Shelf;
    if(!On(Garden))return -100-Garden;
    if(!Intact(Geothermal))return Metal>=Map[Geothermal].Credit?Geothermal:Shelf;
    if(!Intact(Forecast))return Forecast;
    if(!Intact(Relay)&&!Intact(Hangar))return Metal>=Map[Relay].Credit?Relay:Shelf;
    if(On(Relay)&&!Has(Navigation))return -6;
    if(!Has(Deflection))return -7;
    if(!On(Recorder))return Recorder;
    if(!Has(Memory))return -8;
    if(!On(Relay)&&!On(Causeway))return Metal>=Map[Causeway].Credit?Causeway:Shelf;
    return -9;
}
Result State::Ending(Int target)const{
    if(!Started||Finish||Command||(target!=Shelter&&target!=PassageSouth))return InvalidState;
    if(Clock<82*Hours)return TooSoon;
    if(AwakeCount()<3)return NoCrew;
    if(!Has(Life)||!Has(Power)||!Has(Compute)||!On(Array)||!On(Passage))return NoLink;
    if(Temp<2)return NoHeat;
    if(Trust<22)return NoVote;
    if(target==Shelter){
        if(!On(Geothermal)||!On(Garden)||!On(Melt)||!On(Relay)||!Has(Navigation))return NoPath;
        if(Flow().Net()<0||Charge<26)return NoPower;
        if(Meals<4||Water<4)return NoFood;
    }else{
        if(!On(Causeway)||!On(Hangar)||!On(Forecast)||!A[Pilot].Awake)return NoPath;
        if(!Returns)return NoData;
        if(Charge<43)return NoEnergy;
        if(Metal<(Evacuation?8:15))return NoMetal;
        if(Meals<8||Water<9)return NoFood;
    }
    return Accepted;
}
Result State::Complete(Int target){
    const auto ok=Ending(target);if(ok!=Accepted)return ok;
    Finish=target;LogIt(Settled,target,Trust>=70?1:0);return Accepted;
}


void State::Tick(){
    if(!Started||Finish||Command)return;
    ++Clock;
    const auto f=Flow();
    const auto poor=Charge<.01f;
    Charge+=f.Net()*Step;Meals+=f.Meals*Step;Water+=f.Water*Step;
    Temp+=(f.Heat-Temp)*.069f;
    const auto clear=f.Storm<.33f;
    if(Lina&&(Charge<5.f||Capacity()<4||!On(Switchyard))){
        // An emergency suspension never schedules a restart. Reacquire explicit consent.
        Lina=Auto=0;LogIt(WardOff);
    }
    if(AirTime&&--AirTime==0){
        ++Returns;
        const Int target=FlyTo;
        if(target==Stores){Meals+=4.5f;Water+=2.f;}
        else if(target==Melt||target==Garden){Water+=5;Meals+=1.f;}
        else Metal+=On(Hangar)?8.f:4.5f;
        if(D[target].Job!=Idle&&JobsAt(target))D[target].Work+=2.f;
        if(target==Causeway)Evacuation=1;
        LogIt(BroughtBack,target,0);FlyTo=-1;
    }
    for(Int i=0;i<Units;++i){
        auto& a=A[i];
        if(!a.Awake)continue;
        if(i<Rook){
            const bool outside=a.Duty!=Idle;
            const float tempo=Scheme==Overtime?1.31f:1.f;
            a.Fatigue=Range(a.Fatigue+Step*(outside?(3.91f+2.19f*f.Storm)*tempo:Scheme==Rested?-6.71f:-4.1f),0,100);
            float risk=(outside?3.11f*f.Storm:0)+(Temp<0?1.94f:0)+(Water<.01f?2.7f:0);
            a.Stress=Range(a.Stress+Step*(risk-(outside?.66f:1.96f)),0,100);
            if(outside&&(a.Fatigue>98||a.Stress>89)&&a.Duty!=Return){
                a.Loop=0;ReturnUnit(i,false);TrustBy(-2);LogIt(ShelterAlert,i);continue;
            }
        }
        if(a.Duty==Idle)continue;
        if(a.Duty==Return){if(--a.Home<=0)Land(i);continue;}
        if(a.Out>0){--a.Out;continue;}
        if(a.Duty==Recon){ReturnUnit(i,true);continue;}
        const Int site=a.Target;
        auto& d=D[site];
        if(d.Job==a.Duty)d.Work+=Step*Pace(i,site);
        else{a.Loop=0;ReturnUnit(i,true);}
    }
    for(Int j=1;j<Sites;++j){
        auto& d=D[j];
        if(d.Job!=Idle&&d.Work>=d.Need&&JobsAt(j)>0){
            bool present=false;
            for(const auto& person:A)present|=person.Target==j&&person.Duty==d.Job&&person.Out==0;
            if(present)Arrive(j);
        }
        if(d.Shield>0)d.Shield=Range(d.Shield-Step,0,96);
        if(!On(j)||d.Shield>0||j==Passage||j==Switchyard||j==Array||j==Berths||j==Breakers||j==Stores)continue;
        // Exposed districts accumulate different amounts of rime. Structural
        // damage never deletes a constructed district or its paid upgrade.
        float rate=(j==Thermion||j==Relay||j==Melt||j==Forecast)?5.8f:3.63f;
        if(Has(Deflection)&&On(Thermion))rate*=.674f;
        if(d.Tier==2)rate*=.72f;
        if(Lina)rate*=.858f;
        if(!clear)d.Wear=Range(d.Wear+rate*f.Storm*Step,0,100);
        if(d.Wear>=100){LogIt(Broken,j);TrustBy(-1.25f);}
    }
    if(Lina&&Auto&&Clock%Hours==0){
        if(ToClear()||ToFront()<=2*Hours)Heater=Charge>28?2:1;
        else Heater=Charge<14?0:1;
        for(Int i:{Wren,Rook})if(A[i].Duty==Idle){
            for(Int j:{Melt,Thermion,Geothermal,Garden,Relay,Forecast,Shelf,Battery}){
                if(D[j].Tier&&D[j].Wear>=69.f&&JobsAt(j)==0&&Send(i,j,Patch)==Accepted)break;
            }
        }
    }
    ClipStores();
    if(poor&&Charge>.01f)LogIt(Recovered);
    Dark=Charge<=.01f?Dark+1:0;
    Starved=Meals<.01f||Water<.01f?Starved+1:0;
    HeatStrike=Temp<-4.f?HeatStrike+1:0;
    Dispute=Trust<=.01f?Dispute+1:0;
    TrustBy(Step*((Temp>6?.086f:Temp<0?-.713f:0.f)-(Starved?.936f:0.f)
         -(Dark?1.014f:0.f)+(Scheme==Rested?.043f:Scheme==Overtime?-.19f:Scheme==Rations?-.146f:Scheme==MutualAid?.12f:0.f)));
    for(Int i=0;i<5;++i){
        if(Clock==StormStart[i]*Hours)LogIt(Front,i,1);
        if(Clock==StormEnd[i]*Hours){++Fronts;LogIt(Front,i,2);TrustBy(3);}
    }
    if(PromiseDue){
        if(Intact(Passage)){PromiseDue=0;TrustBy(7.4f);LogIt(Pledge,Passage,1);}
        else if(Clock>=PromiseDue){PromiseDue=0;TrustBy(-12);LogIt(Pledge,Passage,2);}
    }
    if(HeatStrike>=7*Hours)Finish=Cold;
    else if(Dark>=7*Hours)Finish=Drain;
    else if(Starved>=11*Hours)Finish=Hunger;
    else if(Dispute>=5*Hours)Finish=Mutiny;
    else if(Clock>=TrialHours*Hours)Finish=Expired;
    if(Finish){LogIt(Disaster,Finish);return;}
    auto due=[this](Int c){return !(Seen&(1<<c));};
    if(due(Wires)&&Intact(Switchyard))Decide(Wires);
    else if(due(Buried)&&Clock>=10*Hours)Decide(Buried);
    else if(due(Promise)&&AwakeCount()>=2&&!Intact(Passage)&&Clock>=6*Hours)Decide(Promise);
    else if(due(SeedCase)&&(Clock>=21*Hours||Intact(Garden)))Decide(SeedCase);
    else if(due(Algorithm)&&Intact(Array))Decide(Algorithm);
    else if(due(LostCrew)&&(Intact(Recorder)||Clock>=32*Hours))Decide(LostCrew);
    else if(due(Signal)&&Clock>=47*Hours)Decide(Signal);
    else if(due(GreySky)&&Clock>=61*Hours)Decide(GreySky);
    else if(due(LastWatch)&&Clock>=82*Hours)Decide(LastWatch);
}

bool State::Valid()const{
    auto bit=[](Int x){return x>=0&&x<=1;};
    auto real=[](float x,float cap,float bottom=0.f){return std::isfinite(x)&&x>=bottom&&x<=cap;};
    if(ReserveRoute<0||ReserveRoute>=64||(!Started&&ReserveRoute!=0))return false;
    for(int i=0;i<3;++i)if(Spent(i)==3)return false;
    if(Clock<0||Clock>TrialHours*Hours||!bit(Started)||!bit(Lina)||!bit(LinaEver)||!bit(Auto)
       ||!bit(Landfall)||!bit(Evacuation)||Flight<0||Flight>3||Stage<1||Stage>2||Finish<0||Finish>Expired
       ||Command<0||Command>=Crises||Seen<0||Seen>=(1<<Crises)||ChoiceA<0||(ChoiceA&~Seen)
       ||Scheme<0||Scheme>=Charters||Heater<0||Heater>2||Attuned<0||Attuned>=(1<<Buses)
       ||(Command&&!(Seen&(1<<Command)))||HistoryHead<0||HistoryHead>1000000)return false;
    if(!real(Charge,273)||!real(Temp,28,-64)||!real(Trust,100)||!real(Metal,255)||!real(Water,51)||!real(Meals,72))return false;
    if(AirTime<0||AirTime>9||(AirTime?!ValidSite(FlyTo):FlyTo!=-1))return false;
    for(auto v:{HeatStrike,Starved,Dark,Dispute,Returns,NextFlight,NextPolicy,PromiseDue,Fronts})if(v<0||v>2000)return false;
    for(Int j=0;j<Sites;++j){
        const auto& d=D[j];
        if(!bit(d.Assisted)||!bit(d.Offline)||d.Tier<0||d.Tier>2||d.Job<0||d.Job>=Return||!real(d.Wear,100)
           ||!real(d.Shield,96)||!real(d.Work,32)||!real(d.Need,24)||d.Batches<0||d.Batches>1000)return false;
    }
    for(const auto& a:A){
        if(a.Duty<0||a.Duty>Recon||!bit(a.Awake)||!bit(a.Loop)||!real(a.Fatigue,100)||!real(a.Stress,100))return false;
        if(a.Out<0||a.Out>a.OutMax||a.OutMax>100||a.Home<0||a.Home>a.HomeMax||a.HomeMax>100||a.Jobs<0||a.Jobs>10000)return false;
        if(a.Duty==Idle){if(a.Target!=-1)return false;continue;}
        if(a.Duty==Recon && (a.Loop||a.OutMax<=0||a.Home||a.HomeMax))return false;
        if(!a.Awake||!ValidSite(a.Target)||a.Target==Berths||(a.Duty<Return&&a.Duty!=D[a.Target].Job))return false;
    }
    if(Started?(!ValidHuman(First)||!A[First].Awake):(First!=-1||AwakeCount()!=0))return false;
    if(Lina&&(!LinaEver||!Has(Compute)||!On(Array)||A[Kite].Duty!=Idle))return false;
    if(!Lina&&Auto)return false;
    if(A[Wren].Awake!=Int(Has(Power))||A[Kite].Awake!=Int(Has(Compute))||Threads()>Capacity())return false;
    for(auto& h:History)if(h.Tick<0||h.Tick>Clock||h.Code<0||h.Code>ReserveUsed)return false;
    return true;
}
} // namespace PP7
