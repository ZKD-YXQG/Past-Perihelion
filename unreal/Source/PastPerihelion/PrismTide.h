// SPDX-License-Identifier: MIT
// Eos • six people/machines, one civil clock. This model intentionally has no
// Unreal dependencies, so command validation and time evolution can be replayed.
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace PP7 {
using Int=std::int32_t;
constexpr Int Hours=6; // one fixed tick = ten local minutes
constexpr float Step=1.f/Hours;
enum Site : Int {
    Berths, Switchyard, Breakers, Melt, Thermion, Passage, Array, Shelf, Garden,
    Relay, Forecast, Hangar, Geothermal, Battery, Stores, Recorder, Causeway, Sites
};
enum Unit : Int {Mechanic, Geologist, Pilot, Rook, Wren, Kite, Units};
enum Bus : Int {Navigation, Power, Deflection, Compute, Life, Memory, Buses};
enum Order : Int {Idle, Build, Expand, Collect, Reinforce, Patch, Return, Recon};
enum Pending : Int {NoDecision, Wires, Buried, SeedCase, Algorithm, Promise, LostCrew, Signal, GreySky, LastWatch, Crises};
enum Mandate : Int {Rested, Overtime, Rations, Reserve, MutualAid, Charters};
enum End : Int {Playing, Shelter, PassageSouth, Cold, Hunger, Mutiny, Drain, Expired};
enum Result : Int {
    Accepted, NoUnit, Busy, Already, Locked, NoMetal, NoEnergy, NoFood, NoWater,
    NoCrew, NoThreads, NoPower, NoPath, NoHeat, TooTired, TooSoon, BadTarget, NoOperator,
    NoData, NoVote, NeedsRecall, InvalidState, Grounded, StorageFull, NoLink, CutOff
};
struct Plot {
    Int X,Y,Credit;         // cm from the wreck, metal cost
    float Labour;           // effective work hours
    float Draw;             // kW (negative = generation)
    Int Before;             // connection to trunk
    Int Specialist;         // human specialty or Rook for structural work
};
// These are real addresses on the ground, including the severed transfer tube,
// both crushed drill assemblies and the missing starboard cooling skid.
inline constexpr Plot Map[Sites] = {
    { 1221, -2040, 0, .1f, 0.f,-1, Mechanic},        // airlock
    {-4850, -5680, 4, 2.8f,-6.6f, Berths, Mechanic}, // cold start
    {-15830,-5370, 0, 1.9f, 0.f, Berths, Rook},
    { 8040, -4960, 5, 3.8f, 1.6f, Berths, Geologist},
    { 16130,-6430, 9, 5.5f,-5.3f, Melt, Mechanic},
    {-12980,-11870,10,6.8f, .8f, Switchyard, Mechanic},
    {-6510,-13900,10, 7.2f, 1.7f, Switchyard, Mechanic},
    { 13950,-15260,6, 5.3f, 1.4f, Melt, Geologist},
    { 2430,-11130,12, 7.5f, 2.1f, Passage, Geologist},
    {-1140,-21760,12, 7.2f, 1.6f, Array, Pilot},
    { 8020,-18150, 6, 4.4f, .6f, Melt, Pilot},
    {-14190,-21470,8, 4.9f, .7f, Passage, Pilot},
    { 5320,-25800,16,10.3f,-8.4f, Shelf, Geologist},
    {-22940,-8280, 7, 4.1f, 0.f, Switchyard, Rook},
    { 8040,-11130, 0, 2.3f, 0.f, Berths, Rook},
    {-22420,-16110,5, 3.6f, .1f, Breakers, Pilot},
    { 18450,-23400,13,8.6f, 0.f, Forecast, Pilot}
};
inline constexpr Int Link[Buses]={Relay,Switchyard,Thermion,Array,Passage,Recorder};
inline constexpr Int GateCost[Buses]={3,2,3,4,2,2};
inline constexpr Int TrialHours=144;
inline constexpr Int StormStart[]={18,41,67,102,130};
inline constexpr Int StormEnd[]={24,49,82,110,144};
inline constexpr float StormPower[]={.74f,.92f,1.f,.98f,1.f};

inline float Range(float x,float a,float b){return x<a?a:(x>b?b:x);}
constexpr bool ValidSite(Int i){return i>=0 && i<Sites;}
constexpr bool ValidUnit(Int i){return i>=0 && i<Units;}
constexpr bool ValidHuman(Int i){return i>=0 && i<Rook;}
constexpr bool ValidGate(Int i){return i>=0 && i<Buses;}
inline Int Bits(Int v){Int c=0;for(;v>0;v>>=1)c+=v&1;return c;}
struct District {
    Int Tier=0, Offline=0;  // load shedding is explicit, never a phantom production bonus
    Int Job=Idle, Assisted=0;
    float Work=0, Need=0, Wear=0, Shield=0;
    Int Batches=0;
    template<class F> void Fields(F& v){v(Tier,Offline,Job,Assisted,Work,Need,Wear,Shield,Batches);}
};
struct Agent {
    Int Awake=0, Target=-1, Duty=Idle, Out=0, OutMax=0, Home=0, HomeMax=0, Loop=0;
    float Fatigue=0, Stress=0;
    Int Jobs=0;
    template<class F> void Fields(F& v){v(Awake,Target,Duty,Out,OutMax,Home,HomeMax,Loop,Fatigue,Stress,Jobs);}
};
struct Balance {
    float Watts=0,Use=0,Water=0,Meals=0,Heat=0,Air=0,Storm=0;
    float Net()const{return Watts-Use;}
};
enum SignalId : Int {Awakened=1, Deployed, Recalled, Built, Returned, Broken, WardOff, Policy,
    Question, Answered, Connected, CompanionOn, CompanionOff, ShelterAlert, Recovered,
    VoteLost, Settled, Front, BroughtBack, Flown, Disaster, Pledge, Rejected, Upgraded,
    Queued, Guarded, Restored, Harvest, PassageOpen, Piloted, ReserveUsed};
struct Log {
    Int Tick=0, Code=0,A=0,B=0;
    template<class F> void Fields(F& v){v(Tick,Code,A,B);}
};
constexpr Int LogLength=42;
struct State {
    Int Clock=0, Stage=1, Started=0, Finish=Playing;
    Int First=-1, Command=NoDecision, Seen=0, ChoiceA=0, Attuned=0;
    Int Scheme=Rested, NextPolicy=0, Heater=1, Landfall=0, Flight=0;
    Int Lina=0, LinaEver=0, Auto=0, Conversed=0, Evacuation=0;
    Int NextFlight=0, FlyTo=-1, AirTime=0, Returns=0, PromiseDue=0;
    Int HeatStrike=0, Starved=0, Dark=0, Dispute=0, Depart=0, Fronts=0;
    Int ReserveRoute=0, QuickJob=-1, Gear=0, HistoryHead=0;
    float Charge=93, Water=12, Meals=10, Metal=17, Temp=9, Trust=58;
    District D[Sites];
    Agent A[Units];
    Log History[LogLength];
    // Field order is the save ABI. No struct dumps, no padding, pointers or native bool.
    template<class F> void Fields(F& v){
        v(Clock,Stage,Started,Finish,First,Command,Seen,ChoiceA,Attuned,
          Scheme,NextPolicy,Heater,Landfall,Flight,Lina,LinaEver,Auto,Conversed,Evacuation,
          NextFlight,FlyTo,AirTime,Returns,PromiseDue,HeatStrike,Starved,Dark,Dispute,Depart,
          Fronts,ReserveRoute,QuickJob,Gear,HistoryHead,Charge,Water,Meals,Metal,Temp,Trust);
        for(auto& x:D)x.Fields(v);
        for(auto& x:A)x.Fields(v);
        for(auto& x:History)x.Fields(v);
    }
    void Start(Int shore,Int flightRating) {
        *this=State{};
        Landfall=shore==1?1:0;Flight=flightRating<0?0:(flightRating>3?3:flightRating);
        Charge+=Flight*5.f+(Landfall?8.f:0.f);Metal+=Landfall?0.f:5.f;
        if(Landfall)Water+=4;
        D[Berths].Tier=1;
        A[Rook].Awake=1;
    }
    void LogIt(Int code,Int a=0,Int b=0){
        History[HistoryHead%LogLength]=Log{Clock,code,a,b};++HistoryHead;
    }
    const Log* Entry(Int offset)const{
        if(offset<0||offset>=LogLength||offset>=HistoryHead)return nullptr;
        return History+(HistoryHead-1-offset)%LogLength;
    }
    float Hour()const{return Clock*Step;}
    Int Day()const{return 1+(Clock+5*Hours)/(24*Hours);}
    Int HourOfDay()const{return (Clock/Hours+5)%24;}
    bool Intact(Int site)const{return ValidSite(site)&&D[site].Tier>0 && D[site].Wear<100;}
    bool On(Int site)const{return Intact(site)&&D[site].Offline==0;}
    bool Has(Int gate)const{return ValidGate(gate)&&(Attuned&(1<<gate))!=0;}
    bool Option(Int crisis)const{return crisis>0&&crisis<Crises&&(ChoiceA&(1<<crisis))!=0;}
    bool Resolved(Int crisis)const{return crisis>0&&crisis<Crises&&(Seen&(1<<crisis))!=0&&crisis!=Command;}
    Int AwakeCount()const{return A[0].Awake+A[1].Awake+A[2].Awake;}
    Int JobsAt(Int site)const{Int c=0;for(const auto& x:A)c+=x.Target==site && x.Duty>Idle && x.Duty<Return;return c;}
    Int Tier(Int site)const{return On(site)?D[site].Tier:0;}
    Int Capacity()const{return Has(Compute)&&On(Array)?4:(Has(Power)&&On(Switchyard)?2:1);}
    Int Computer()const{return Has(Compute)&&Has(Power)&&On(Array)&&On(Switchyard)?(Bits(Attuned)>=4?3:2):Bits(Attuned)>0?1:0;}
    Int Threads()const{
        Int used=Lina*2;
        for(Int i=Rook;i<Units;++i)used+=A[i].Duty!=Idle;
        return used;
    }
    bool Running(Int agent)const{
        if(!ValidUnit(agent))return false;
        if(agent<=Rook)return A[agent].Awake!=0;
        if(agent==Wren)return Capacity()>=2;
        return Capacity()>=4&&!Lina;
    }
    float MaxCharge()const{return 122.f+75.f*Tier(Battery);}
    float MaxWater()const{return 29.f+11.f*Tier(Melt);}
    Int ToFront()const{
        for(auto n:StormStart)if(Clock<n*Hours)return n*Hours-Clock;
        return 0;
    }
    Int ToClear()const{
        for(Int i=0;i<5;++i)if(Clock>=StormStart[i]*Hours&&Clock<StormEnd[i]*Hours)return StormEnd[i]*Hours-Clock;
        return 0;
    }
    Int Warning()const{return (Lina?21:On(Forecast)?13:A[Pilot].Awake?7:4)*Hours;}
    float StormAt(float hour)const{
        for(Int i=0;i<5;++i){
            if(hour>StormStart[i]-1.8f&&hour<StormEnd[i]+.93f){
                float rise=Range((hour-StormStart[i]+1.8f)/2.3f,0,1);
                float fall=Range((StormEnd[i]+.93f-hour)/1.57f,0,1);
                return StormPower[i]*rise*fall;
            }
        }
        return .0f;
    }
    // Three single-use banks. Each two-bit pair records the output that
    // was actually committed. Partial throws are deliberately transient.
    Int Spent(Int bank)const{return bank>=0&&bank<3?((ReserveRoute>>(bank*2))&3):0;}
    Result Access(Int bank)const;
    Result Transfer(Int bank,Int output,Int mask);
    static Int Potential(Int bank,Int mask){
        constexpr int cells[3][4]={{12,18,24,30},{20,28,16,21},{14,17,31,22}};
        if(bank<0||bank>=3||mask<0||mask>15)return -1;
        Int sum=0;
        for(Int i=0;i<4;++i)if(mask&(1<<i))sum+=cells[bank][i];
        return sum;
    }
    Balance Flow()const;
    float Pace(Int unit,Int site)const;
    Int Travel(Int unit,Int site)const;
    Int Price(Int site,Int kind)const;
    float Labour(Int site,Int kind)const;
    Int Action(Int site)const;
    Result Eligible(Int unit,Int site,Int kind)const;
    Result Send(Int unit,Int site,Int kind,bool cycle=false);
    Result Recall(Int unit);
    Result RemoteReady(Int unit)const;
    Result Assist(Int unit);
    void Arrive(Int site);
    void ReturnUnit(Int i,bool begun);
    void Land(Int i);
    Result AllowWake(Int human)const;
    Result Wake(Int human);
    Result LinkReady(Int gate)const;
    Result Connect(Int gate);
    Result Consent()const;
    Result SetCompanion(bool on);
    Result SetStation(Int site,bool enabled);
    Result SetHeat(Int level);
    Result Fly(Int site);
    Int Opinion(Int human,Int act)const;
    Result Enact(Int act,bool overrideVote=false);
    Result Resolve(bool firstOption);
    Int Goal()const;
    Result Ending(Int target)const;
    Result Complete(Int target);
    void Tick();
    bool Valid()const;
    void TrustBy(float amount){Trust=Range(Trust+amount,0,100);}
    void Decide(Int crisis){Command=crisis;Seen|=1<<crisis;LogIt(Question,crisis);}
    void ClipStores(){
        Charge=Range(Charge,0,MaxCharge());Water=Range(Water,0,MaxWater());
        Meals=Range(Meals,0,72);Metal=Range(Metal,0,255);Temp=Range(Temp,-64,28);Trust=Range(Trust,0,100);
    }
};
} // namespace PP7
