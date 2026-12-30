// SPDX-License-Identifier: MIT
// Simulation coordinates are metres, seconds and degrees north/east.
// No world objects or clocks are serialized. The same code runs in headless tests.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace M11 {
using I=std::int32_t;
constexpr float Tau=6.28318530718f;
constexpr int Sites=6, All=(1<<Sites)-1;
enum Chapter:I {Dormant, Hail, Workshop, Transfer, Surface, Uplink, Globe, Docket, Chapters};
enum Vehicle:I {Badger, Heron, Petrel, Fleet};
enum Tool:I {Supply, Greenhouse, Lidar, Tools};
enum Yield:I {Power, Stock, Food, Charts, Goods};
enum Order:I {
    Listen, Adapt, Manifest, Lift, Assist, Bind, Field, Helm, Recall,
    TakeMap, Focus, Lead, Dispatch, Develop, Protect, Research, Shift,
    Vote, Rejoin, Route, Teach, Commission, Sweep, Monitor, Pair, Orders
};
enum Reply:I {
    Ok, NoInput, OutOfReach, AlreadyDone, NeedParts, NeedPower, NeedRations,
    NeedSurvey, OwnCarrier, NoCarrier, PickDistrict, NeedVotes, NeedNetwork,
    MoveCloser, BrakeFirst, AtCapacity, DocketFirst, YardBusy, NeedsRing, NeedEcho, AboveTerrain, SlowPulse, NeedLogs, NeedPartner, Replies
};
enum Tech:I {Truss, Mains, Survey, Techs};
enum Proposal:I {Assembly=1, Floodgate, Orbit, ReplyAtDawn};
enum Project:I {ClockArc, SeedArk, Lantern, Projects};
enum Finding:I {NoTask, FirstMile, Retune, Blackout, Record, ReturnVisit, Demonstrate, Escort};
constexpr I Bit(I id){return I(1)<<id;}
inline I Count(I mask){I n=0;while(mask>0){mask&=mask-1;++n;}return n;}
inline I Clip(I a,I low,I high){return a<low?low:a>high?high:a;}
inline float Bound(float a,float low,float high){return a<low?low:a>high?high:a;}
inline float Mix(float a,float b,float t){return a+(b-a)*t;}
inline float Ramp(float t){t=Bound(t,0,1);return t*t*(3-2*t);}
inline float Length(float a,float b){return std::sqrt(a*a+b*b);}
inline float Wrap(float a){return std::remainder(a,Tau);}
struct Point {float X=0,Y=0,Z=0;};
struct Station {
    float Latitude, Longitude;
    I People;            // permanent staff, before reunification
    I Peers;             // low orbit microwave / fibre links
    I Pilot;             // platform that can align the optical coupler
    I Makes;             // export before expansion
};
// West and east arcs meet at the old observatory. The tie-line at Narrows
// unlocks an alternate path. The equatorial sites are humid, never glacial.
constexpr Station Atlas[Sites]={
    {  0.30f,  32.25f, 136,  6, Badger, Stock },
    { 18.60f, -10.80f,  49,  9, Heron,  Power },
    {-15.45f,  71.60f,  76, 25, Petrel, Food  },
    { -6.50f, -58.25f, 118, 38, Badger, Food  },
    { 12.05f, 118.75f,  63, 36, Badger, Stock },
    { 26.40f,-143.50f,  27, 24, Heron,  Charts}
};
// Each agreement is unlocked by two complementary discoveries. A permanent
// physical link changes the graph even when either endpoint has lost power.
struct Joint {
    I First,Second,CraftA,CraftB;
    I Mask()const{return Bit(First)|Bit(Second);}
    I Logs()const{return Bit(First*Fleet+CraftA)|Bit(Second*Fleet+CraftB);}
    I Partner(I site)const{return site==First?Second:First;}
};
inline constexpr Joint Coasts[]={{0,5,Petrel,Heron},{1,2,Badger,Heron},{3,4,Petrel,Badger}};
inline constexpr I Alliance(I site){return site==0||site==5?0:site<=2?1:2;}
enum Cover:I {OpenField,Firs,Birch,Rock,Needles};
struct Scatter {
    float X,Y,Scale,Angle;
    Cover Type=OpenField;
};
// Surveyed pads share their location, obstacle envelope and service
// point with the chart and the physical district. Radii in metres.
struct Facility {float X,Y,R,H;};
struct Geo {
    static Facility Centre(I site);
    static float Unbuilt(I site,float x,float y);
    static constexpr float Interval=31.f;
    static Scatter CoverAt(I site,I col,I row);
    static float Roof(I site,float x,float y);
    static bool Receiver(I site,I index,Point& base);
    static float Aperture(I site,I index){return (site==1?1.721f:1.042f)+.094f*(index%4);}
    static constexpr I DishCount(I site){return site==1?15:site==5?3:site==2?4:site==3?5:site==4?7:6;}
    // The collision surface, pilot, chart and rendered shore use this one datum.
    static float Relief(float x,float y);
    static float Beach(I site,float x);
    static float Bed(I site,float x,float y);
    static float Grade(I site,float x,float y);
    static Point Dock(I site,I vehicle);
    static Point Mark(I site,I vehicle);
    static Point Cache(I site,I vehicle);
    static float Tide(I site,float x,float y,float t);
    static bool Clear(I site,I vehicle,float x,float y,float z);
    static constexpr float Reach=1600.f;
};
struct Control {
    float Gas=0,Turn=0,Climb=0;  // signed analogue input
    bool Stop=false,Use=false;
};
struct Account {
    I V[Goods]={};
    template<class F> void Fields(F& v){for(auto& x:V)v(x);}
    I& operator[](I k){return V[k];}
    I operator[](I k)const{return V[k];}
    void Bank(I k,I delta){V[k]=Clip(V[k]+delta,0,999);}
    void Earn(Account a){for(I i=0;i<Goods;++i)Bank(i,a[i]);}
    Reply Can(Account cost)const;
    void Spend(Account cost){for(I i=0;i<Goods;++i)Bank(i,-cost[i]);}
};
struct GroundTrack {
    double Fraction=0, ToGo=0, Speed=0, Scale=1, Local=0;
};
struct Journey {
    // A single compressed suborbital hop with inertial pointing, three glideslope
    // gates, and a terminal flare. A missed gate costs bonus stores, never a save.
    float Seconds=0,Deviation=0,Vertical=0,Drift=0,Sink=0,Engine=0,Roll=0;
    I Auto=0, Cleared=0, Samples=0;
    static constexpr float Duration=54.f;
    static constexpr float Gates[3]={13.f,26.f,40.f};
    template<class F> void Fields(F& v){
        v(Seconds,Deviation,Vertical,Drift,Sink,Engine,Roll,Auto,Cleared,Samples);
    }
    float Progress()const{return Bound(Seconds/Duration,0,1);}
    I Next()const{return Count(Samples);}
    Point Guide(float time)const;
    Point Error()const;
    float Height()const;
    GroundTrack Track(double arcKm)const;
    void Advance(float dt,Control cmd,bool aided);
    bool Valid()const;
};
struct Rover {
    I Frame=Badger,Cruise=0,Bump=0;
    float X=0,Y=0,Z=0,Bearing=0,Speed=0,TurnRate=0,LiftRate=0,Bank=0;
    float Yoke=0,Roll=0,Run=0,Age=0,Contact=0,Ping=0,Flush=0;
    template<class F> void Fields(F& v){
        v(Frame,Cruise,Bump,X,Y,Z,Bearing,Speed,TurnRate,LiftRate,Bank,
          Yoke,Roll,Run,Age,Contact,Ping,Flush);
    }
    float Distance(Point p)const{return Length(X-p.X,Y-p.Y);}
    float To(Point p)const{return Wrap(std::atan2(p.Y-Y,p.X-X)-Bearing);}
    float Limit()const{return Frame==Heron?56.f:Frame==Badger?26.f:34.f;}
    bool Valid()const;
    void Reset(I site,I frame);
    void Advance(I site,float dt,Control cmd,Point aim,bool agile);
};
// Compressed drawing of a real passage. A new set of instructions does not
// replace an established run until the operator actually reaches its endpoint.
struct Trail {
    static constexpr I Knots=24;
    I Size=0;
    float Travel=0;
    Point P[Knots]={};
    template<class F> void Fields(F& v){
        v(Size,Travel);
        for(auto& p:P)v(p.X,p.Y,p.Z);
    }
    void Plot(Point p,bool force=false);
    bool Valid()const;
    Point At(float ratio)const;
};
struct Network {
    // Wire format 705. Every bit in a geographic mask corresponds to Atlas[].
    I Stage=Dormant,Origin=0,First=0,Lina=0,Page=0,Build=0,Mods=0,Cargo=0;
    I Day=0,Site=0,Joined=0,Storm=0,Boost=0,Works=0,Reserve=0,Science=0;
    I Surveyed=0,Finds=0,Trust=0,Agenda=0,Pacts=0,Forecast=-1;
    I Convoy=-1,Repeating=0,Flag=0,Short=0,Took=0,Manually=0;
    I JointWorks=0;
    I Teaching=0,Charted=0,Rider=0; // One-based target knot, or zero for manual helm.
    // Running is the index of the cargo flight. A shortage suspends assembly
    // for that day, without cancelling the order or charging twice.
    I Running=-1,DurationLeft=0,Deployed=0,Launched=0;
    Trail Logbook[Sites*Fleet];
    Trail Course;
    Account Bank;
    Journey Hop;
    Rover Car;
    template<class F> void Fields(F& v){
        v(Stage,Origin,First,Lina,Page,Build,Mods,Cargo,Day,Site,Joined,Storm,Boost,
          Works,Reserve,Science,Surveyed,Finds,Trust,Agenda,Pacts,Forecast,
          Convoy,Repeating,Flag,Short,Took,Manually,Teaching,Charted,Rider,JointWorks,Running,DurationLeft,Deployed,Launched);
        for(auto& log:Logbook)log.Fields(v);
        Course.Fields(v);
        Bank.Fields(v);Hop.Fields(v);Car.Fields(v);
    }
    void Start(bool trek,I lead,bool lina,I metal,I rapport);
    bool Active()const{return Stage!=Dormant;}
    bool Valid()const;
    bool Driving()const{return Stage==Surface;}
    bool InPort()const{return Stage==Surface||Stage==Uplink;}
    bool OnMap()const{return Stage==Globe||Stage==Docket;}
    bool JoinedWork(I job)const{return (JointWorks&Bit(job))!=0;}
    I Peers(I site)const;
    I Online()const; // flood from station zero, ignore dark and isolated sites
    I FirstHop(I station)const;
    I Border()const; // sites with a surviving neighbour
    I Population()const;
    I Bandwidth()const;
    I Engaged()const;
    I Audience()const;
    I Lines(I station)const{return (Repeating>>(station*Fleet))&7;}
    I Reserved(I station)const;
    I Service(I station)const;
    const Trail& Path(I station,I frame)const{return Logbook[station*Fleet+frame];}
    Account Output(I station,I frame)const;
    I Economy(I frame)const;
    void Departure(I model);
    I StormTarget()const;
    I Beam(I offset=0)const;
    bool SecondLight()const{return JoinedWork(1)&&(Online()&Coasts[1].Mask())==Coasts[1].Mask();}
    I EclipsePhase(I offset=0)const{return (Day%6+Origin+offset%6+6)%6;}
    I Resolve()const;
    I Credit()const;
    bool IsReady()const;
    bool Requested(I station)const;
    bool Nearby(I station)const;
    bool Has(I tech)const{return (Science&Bit(tech))!=0;}
    I TripDays(I project)const;
    I Samples(I vehicle)const;
    bool Star(I project)const{return (Deployed&Bit(project))!=0;}
    bool Answered()const{return (Pacts&192)!=0;}
    bool Completed()const{return (Pacts&48)!=0;}
    I Answer(I item)const{return (Pacts>>(2*(item-1)))&3;}
    Account Flow()const;
    Account Price(I op,I arg=0)const;
    Reply Check(I op,I arg=0)const;
    Reply Apply(I op,I arg=0);
    I Channel(I index)const{return Bit(3*Site+index);}
    Finding Task()const;
    Point Aim()const;
    float Gap()const;
    bool NeedsEcho()const;
    float Clearance()const;
    Reply InRange()const;
    // Returns true only at a change that should be persisted.
    bool Update(float seconds,Control input,bool tap=false);
private:
    void Raise(I station);
    void NextDay();
    void Discuss();
    void FinishTask();
    void FollowRun(float dt);
    void Distribute();
};
} // namespace M11
