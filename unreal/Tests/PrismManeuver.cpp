// SPDX-License-Identifier: MIT
#include "PrismJourney.h"
#define assert(c) do{if(!(c)){std::fprintf(stderr,"Motion test %d: %s\n",__LINE__,#c);std::exit(1);}}while(0)
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
using namespace PP7;
using namespace PP7::Prop;

static bool near(double a,double b,double epsilon=1.e-5){return std::abs(a-b)<epsilon;}
static void run(Journey& j,int count,double hz,float x,float y,bool main=false){
    for(int i=0;i<count;i++){
        j.Steer(float(1./hz),x,y,main,false);
        if(!j.Valid()){std::fprintf(stderr,"angle %.3f pitch %.3f rate %.3f / %.3f bank %.4f\n",
            j.Yaw,j.Pitch,j.YawSpeed,j.PitchSpeed,j.Bank);std::exit(1);}
        const auto load=j.Rigid.Read(j.Throttle);
        assert(std::abs(load.Force.Y)<.36&&std::abs(load.Force.Z)<.36);
        for(int k:{0,2,3,6,8,9})assert(!j.Rigid.Valve[k]||!j.Rigid.Valve[k+(Trim[k].Ey?1:2)]);
    }
}
int main(){
    Motion still;
    const auto main=still.Read(1.);
    assert(near(main.Force.X,1.204e9)&&main.Moment.Norm()<.0001);
    for(int n=0;n<Count;++n){
        Loads isolated;
        isolated.Add(Trim[n],1.);
        assert(near(isolated.Force.Norm(),Trim[n].Force));
        assert(near(isolated.Force.Y,-Trim[n].Force*Trim[n].Ey));
        assert(near(isolated.Force.Z,-Trim[n].Force*Trim[n].Ez));
    }
    for(int hz:{12,24,30,60,90,120,144,240}){
        Journey right,left,up,down;
        for(auto q:{&right,&left,&up,&down})q->Change(Pilotage);
        run(right,hz,hz,1,0);run(left,hz,hz,-1,0);run(up,hz,hz,0,1);run(down,hz,hz,0,-1);
        assert(near(right.Yaw,-left.Yaw)&&near(right.Pitch,0)&&right.Yaw<.9&&right.Yaw>.6);
        assert(near(up.Pitch,-down.Pitch)&&up.Pitch>.7&&near(up.Yaw,0));
        for(int j:{0,7})assert(right.Rigid.Valve[j]>.999f);
        for(int j:{1,6})assert(left.Rigid.Valve[j]>.999f);
        for(int j:{4,5,8,9})assert(up.Rigid.Valve[j]>.999f);
        for(int j:{2,3,10,11})assert(down.Rigid.Valve[j]>.999f);
        assert(right.Rigid.Read(0).Moment.Z>0&&up.Rigid.Read(0).Moment.Y<0);
        run(right,hz*2,hz,1,0);
        float heading=right.Yaw,speed=right.YawSpeed,stop=right.StopYaw();
        assert(speed>3.67f&&speed<4.f);
        run(right,hz/3,hz,0,0);
        assert(right.Yaw>heading&&right.YawSpeed>0&&right.YawSpeed<speed);
        assert(right.Rigid.Valve[6]>.8f&&right.Rigid.Valve[1]>.8f&&!right.Rigid.Valve[7]);
        assert(right.Rigid.Read(0).Moment.Z<0);
        Journey resume;
        std::vector<double> values;
        auto save=[&](auto&...v){(values.push_back(double(v)),...);};right.Fields(save);
        size_t index=0;
        auto read=[&](auto&...v){((v=static_cast<std::remove_reference_t<decltype(v)>>(values.at(index++))),...);};resume.Fields(read);
        run(right,hz*5,hz,0,0);run(resume,hz*5,hz,0,0);
        assert(near(right.Yaw,resume.Yaw)&&near(right.YawSpeed,resume.YawSpeed));
        assert(right.Rigid.Position.Norm()<1.e-6&&right.Rigid.Velocity.Norm()<1.e-6);
        assert(std::abs(right.YawSpeed)<.01&&near(stop,right.Yaw,.22)&&near(right.Yaw,11.58,.08));
        run(right,hz*2,hz,0,0,true);
        assert(right.Rigid.Position.X>4.&&right.Rigid.Position.Y>.7);
        assert(std::abs(right.Pitch)<.01);
        std::printf("%3d Hz: 3 s to %.3f deg, %.3f deg/s; predicted %.3f final %.3f\n",hz,heading,speed,stop,right.Yaw);
    }
    // The pilot is holding a lever when the emergency budget expires.
    // The retry panel cannot leave a live plume or a spinning valve.
    Journey exhausted;exhausted.Change(LastBurn);
    exhausted.Seconds=exhausted.Deadline()-.25f;
    run(exhausted,12,60,1,0,true);
    assert(exhausted.Throttle>0&&exhausted.Rigid.Valve[0]>0);
    run(exhausted,12,60,1,0,true);
    assert(exhausted.Attempt==1&&exhausted.Throttle==0&&exhausted.Rigid.Read(0).Moment.Norm()==0);
    for(auto f:exhausted.Rigid.Valve)assert(f==0);
    Journey flight;flight.Change(Pilotage);
    run(flight,217,60,0,0,true);
    const double drift=flight.Rigid.Velocity.X;
    run(flight,420,60,0,0);
    const double v=flight.Rigid.Velocity.X,d=flight.Rigid.Position.X;
    run(flight,120,60,0,0);
    assert(drift>0&&v>=drift&&near(v,flight.Rigid.Velocity.X)&&near(flight.Rigid.Position.X,d+v*2.,.001));
    Motion isolated;isolated.Feed(0,0,.726,1.,.21);
    const auto roll=isolated.Read(0);
    assert(roll.Force.Norm()<1.e-5&&roll.Moment.X>0&&std::abs(roll.Moment.Y)<.0001&&std::abs(roll.Moment.Z)<.0001);
    std::mt19937 rng(576);
    for(int hz:{12,24,60,144}){
        Journey j;j.Change(Pilotage);
        for(int i=0;i<124;++i)run(j,1+rng()%(hz*9),hz,float(int(rng()%3)-1),float(int(rng()%3)-1));
        assert(j.Rigid.Position.Norm()<.00001&&std::abs(j.Bank)<1.2f);
    }
    std::puts("TORQUE_OK 6 mains, 12 nozzles, 8 update rates, timed reversal, off-axis acceleration and restore");
}
