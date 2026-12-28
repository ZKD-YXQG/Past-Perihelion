// SPDX-License-Identifier: MIT
#pragma once
#include "PrismPorts.h"
#include <algorithm>
#include <cmath>

// SI internally. Socket normals point out of the nozzles. Ship local axes
// map to UE X forward, Y starboard, Z up. Positive pitch is rotation about
// -Y. Gyroscopic terms use the ordinary algebraic cross product, not the
// FRotator sign convention.
namespace PP7::Prop {
constexpr double D2R=0.017453292519943295769;
constexpr int Count=sizeof(Trim)/sizeof(Trim[0]);
static_assert(Count==12);
struct V3 {
    double X=0,Y=0,Z=0;
    V3 operator+(V3 b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    V3 operator-(V3 b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    V3 operator*(double a)const{return {X*a,Y*a,Z*a};}
    V3 Cross(V3 b)const{return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    double Norm()const{return std::sqrt(X*X+Y*Y+Z*Z);}
    bool Good(double bound)const{return std::isfinite(X)&&std::isfinite(Y)&&std::isfinite(Z)&&Norm()<bound;}
};
struct Loads {
    V3 Force{},Moment{};
    void Add(const Socket& p,double fraction){
        const V3 arm{p.X-Cog,p.Y,p.Z};
        const V3 push=V3{p.Ex,p.Ey,p.Ez}*(-fraction*p.Force);
        Force=Force+push;
        Moment=Moment+arm.Cross(push);
    }
};

constexpr double Arm=Trim[0].X-Trim[6].X;
constexpr double MaxYaw=Trim[0].Force*Arm/Izz/D2R;
constexpr double MaxPitch=2.*Trim[2].Force*Arm/Iyy/D2R;
constexpr double MaxRoll=4.*Trim[2].Force*Trim[3].Y/Ixx/D2R;
inline double Bound(double x,double limit){return std::clamp(x,-limit,limit);}
inline double SafeRate(double angle,double brake){
    return std::copysign(std::min(1.48*std::abs(angle),std::sqrt(1.56*brake*std::abs(angle))),angle);
}
inline double SetRate(double input,double angle,double edge,double error,double limit,double brake,bool assist,bool trim){
    // Valves take time to empty. Start braking before the mechanical end stop.
    double demand=input*limit;
    if(assist)demand=Bound(SafeRate(error,brake)+.37*demand,limit);
    else if(trim&&std::abs(input)<.022)demand=Bound(error*.68,1.2);
    const double room=edge-(demand>0?1.:-1.)*angle;
    const double ahead=std::max(0.,room);
    return Bound(demand,std::sqrt(1.12*brake*ahead));
}
// Seconds since the failed shield transfer. Cooling and fuel pressure
// collapse separately on each main feed. Keep M1 until the last instant.
// Socket order is that of the flight mesh, not the order of the strikes.
inline constexpr double TripAt[6]={35.,14.02,9.28,3.51,1.24,5.87};
inline double Output(int i,double age,double limit=35.){
    if(age<0.)return 1.;
    const double cutoff=i?TripAt[i]:limit;
    const double x=std::clamp((age-cutoff+.196)/.196,0.,1.);
    return 1.-x*x*(3.-2.*x);
}
struct Motion {
    // Translation is accumulated in the local orbital frame in metres.
    V3 Position{},Velocity{};
    float RollSpeed=0.f;
    float Valve[Count]={};
    template<class F> void Fields(F& f){
        f(Position.X,Position.Y,Position.Z,Velocity.X,Velocity.Y,Velocity.Z,RollSpeed);
        for(auto& v:Valve)f(v);
    }
    bool Valid()const{
        if(!Position.Good(1.e12)||!Velocity.Good(1.e7)||!std::isfinite(RollSpeed)||std::abs(RollSpeed)>30)return false;
        for(float v:Valve)if(!std::isfinite(v)||v<0||v>1.00001f)return false;
        return true;
    }
    Loads Read(double throttle,double age=-1.,double limit=35.)const{
        Loads all;
        for(int i=0;i<6;++i)all.Add(Main[i],throttle*Output(i,age,limit));
        for(int j=0;j<Count;++j)all.Add(Trim[j],Valve[j]);
        return all;
    }
    static double Authority(bool emergency){return emergency?.71:1.;}
    static double Stop(double speed,double acceleration){
        return speed*(.138+.5*std::abs(speed)/acceleration);
    }
    void Feed(double yaw,double pitch,double roll,double available,double step){
        // Combined pitch & differential roll share four pairs. Yaw is
        // independent. Matching duty at opposite ends cancels translation.
        const double budget=std::max(1.,(std::abs(pitch)+std::abs(roll))/available);
        yaw=Bound(yaw,available);pitch/=budget;roll/=budget;
        const double open=1.-std::exp(-step/.121);
        // One shuttle per pair. The exhaust crosses zero during reversal:
        // the feed cannot open two opposing valves on the same pod.
        for(int j:{0,2,3,6,8,9}){
            const auto& p=Trim[j];
            const int opposite=j+(p.Ey?1:2);
            const double forward=(p.X>Cog)?1.:-1.;
            const double command=-p.Ey*forward*yaw-p.Ez*(forward*pitch+(p.Y>0?1.:-1.)*roll);
            const double raw=Valve[j]-Valve[opposite];
            const float flow=float(raw+(command-raw)*open);
            Valve[j]=flow>.00001f?flow:0.f;
            Valve[opposite]=flow<-.00001f?-flow:0.f;
        }
    }
    void Tick(double h,double x,double y,bool boost,bool assist,bool emergency,bool inside,
              double yawTarget,double pitchTarget,float& yaw,float& pitch,float& bank,
              float& yawRate,float& pitchRate,float& throttle,double age=-1.,double deadline=35.){
        const double available=Authority(emergency);
        const double cy=std::cos(yaw*D2R),sy=std::sin(yaw*D2R);
        const double cp=std::cos(pitch*D2R),sp=std::sin(pitch*D2R);
        const double cb=std::cos(bank*D2R),sb=std::sin(bank*D2R);
        const V3 forward{cy*cp,sy*cp,sp}, right{-sy,cy,0}, up{-cy*sp,-sy*sp,cp};
        const V3 w=V3{sp*yawRate-RollSpeed,-cp*sb*yawRate-cb*pitchRate,
                          cp*cb*yawRate-sb*pitchRate}*D2R;
        const double ax=MaxYaw*available,ay=MaxPitch*available;
        const double yawGoal=SetRate(x,yaw,28.5,yawTarget-yaw,
                                     emergency?3.18:3.86,ax,assist,inside);
        const double pitchGoal=SetRate(y,pitch,20.3,pitchTarget-pitch,
                                       emergency?2.81:3.46,ay,assist,inside);
        const auto soften=[](double desired,double current,double pos,double low,double high,double a){
            // A feed-forward brake prevents even sustained input from walking
            // the integrated orientation past the flight envelope.
            if(current>0&&high-pos<=std::abs(Stop(current,a))+.16)return std::min(desired,0.);
            if(current<0&&pos-low<=std::abs(Stop(current,a))+.16)return std::max(desired,0.);
            return desired;
        };
        const double yCmd=Bound((soften(yawGoal,yawRate,yaw,-28.5,28.5,ax)-yawRate)*3.45,ax);
        const double pCmd=Bound((soften(pitchGoal,pitchRate,pitch,-20.3,20.3,ay)-pitchRate)*3.45,ay);
        const double rCmd=Bound(-bank*2.7-RollSpeed*2.55,1.9);
        const V3 gyro=w.Cross({Ixx*w.X,Iyy*w.Y,Izz*w.Z});
        // Express desired Euler accelerations in the ship's local axes.
        const double localZ=cp*cb*yCmd-sb*pCmd+D2R*(-sp*cb*yawRate*pitchRate-cp*sb*yawRate*RollSpeed-cb*pitchRate*RollSpeed);
        const double localY=-cp*sb*yCmd-cb*pCmd+D2R*(sp*sb*yawRate*pitchRate-cp*cb*yawRate*RollSpeed+sb*pitchRate*RollSpeed);
        const double localX=sp*yCmd-rCmd+D2R*cp*yawRate*pitchRate;
        // Feed-forward demand goes to the same rate-limited attitude valves.
        // A cascading engine loss produces an actual transient yaw/pitch kick.
        Loads residual;
        if(emergency)for(int i=0;i<6;++i)residual.Add(Main[i],throttle*Output(i,age,deadline));
        Feed((localZ+(gyro.Z-residual.Moment.Z)/Izz/D2R)/MaxYaw,-(localY+(gyro.Y-residual.Moment.Y)/Iyy/D2R)/MaxPitch,
             (localX+gyro.X/Ixx/D2R)/MaxRoll,available,h);
        const double drive=boost?(emergency?.72:1.):0.;
        throttle=float(throttle+(drive-throttle)*(1.-std::exp(-h/(drive>throttle?.69:.42))));
        if(throttle<.00005f&&drive==0.)throttle=0;
        const Loads now=Read(throttle,emergency?age:-1.,deadline);
        const V3 force=forward*now.Force.X+(right*cb-up*sb)*now.Force.Y+(up*cb+right*sb)*now.Force.Z;
        Position=Position+Velocity*h+force*(.5*h*h/Mass);
        Velocity=Velocity+force*(h/Mass);
        const V3 moment=now.Moment-gyro;
        const V3 a{moment.X/Ixx,moment.Y/Iyy,moment.Z/Izz};
        // Invert the rate transform, including its derivative. All accelerations
        // come from the realised wrench, never the steering command.
        const double wdy=a.Y/D2R-D2R*(sp*sb*yawRate*pitchRate-cp*cb*yawRate*RollSpeed+sb*pitchRate*RollSpeed);
        const double wdz=a.Z/D2R-D2R*(-sp*cb*yawRate*pitchRate-cp*sb*yawRate*RollSpeed-cb*pitchRate*RollSpeed);
        const double dYaw=(wdz*cb-wdy*sb)/cp;
        const double dPitch=-wdy*cb-wdz*sb;
        const double dBank=sp*dYaw+D2R*cp*yawRate*pitchRate-a.X/D2R;
        yaw+=float((yawRate+.5*h*dYaw)*h);
        pitch+=float((pitchRate+.5*h*dPitch)*h);
        bank+=float((RollSpeed+.5*h*dBank)*h);
        yawRate+=float(dYaw*h);pitchRate+=float(dPitch*h);RollSpeed+=float(dBank*h);
    }
};
}
