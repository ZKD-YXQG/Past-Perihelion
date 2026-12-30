// SPDX-License-Identifier: MIT
#include "MeridianStage.h"
#include "PPShip.h"
#include "PrismPorts.h"

using namespace M11Art;

namespace M11Ferry {
constexpr double Plane=62.64;
const FVector Pads[]={{-115,-72,-16},{-115,72,-16},{98,-72,-16},{98,72,-16}};
constexpr double RestX=-129., RestY=-497.;
void Flame(Hull& out,V centre,V axis,double width,double length,float density){
    V a,b;
    axis.FindBestAxisVectors(a,b);
    const V here=centre*100.;
    for(int i=0;i<4;++i){
        double t=i*UE_DOUBLE_PI*.25;
        V tip=(a*FMath::Cos(t)+b*FMath::Sin(t))*width*100.;
        V end=here+axis*length*100.;
        out.Quad(here-tip,here+tip,end+tip*1.86,end-tip*1.86,density,float(i)*.146f);
    }
}
}
using namespace M11Ferry;
void FMeridianStage::Flight(){
    Liner=Q.Group();
    Q.Ship->MountModel(Liner,TEXT("SiteRelay"));
    Q.Ship->MountModel(Liner,TEXT("SitePumpBreach"));
    Q.Ship->MountModel(Liner,TEXT("SiteRCS"));
    if(!Q.Handheld)Q.Ship->MountModel(Liner,TEXT("SiteTrim"));
    for(int i=0;i<4;++i){
        const Rot heading(0,i%2?0.:180.,0);
        Prop[i]=Place(Liner,TEXT("Lifter"),Pads[i],heading);
        Stand[i]=Place(Liner,TEXT("Foot"),Pads[i],heading);
    }
    for(int i=0;i<2;++i){
        const Rot side(0,i?0.:180.,0);
        Heat[i]=Place(Liner,TEXT("Armour"),V(39,i?51:-51,0),side);
        Splice[i]=Place(Liner,TEXT("AuxFeed"),V(-77,i?53:-53,1),side);
    }
    auto* rope=Q.Mat7(TEXT("Facet"),RGB(.116f,.093f,.07f));
    for(int i=0;i<2;++i){
        Tugs[i]=Place(Liner,TEXT("Rescue"),{},Rot::ZeroRotator,V(1.747));
        for(int j=0;j<4;++j)Ropes[i*4+j]=Q.Solid(Liner,{},V(1),rope,false);
    }
    SkyPlumes=Q.Triangles(Liner,Exhaust);Flare=Q.Triangles(Liner,Lift);
    Rime=Q.Triangles(Liner,Cloud);
}
void FMeridianStage::LiftFX(float burn,float ground){
    Hull jets,fans,spray;
    if(burn>.002f){
        for(int i=0;i<2;++i){
            const auto& socket=PP7::Prop::Main[i];
            const V plume=V(socket.X,socket.Y,socket.Z);
            const double size=socket.Radius;
            M11Ferry::Flame(jets,plume,V(-1,0,0),size*.84,
                26.+burn*size*(8.1+.271*FMath::Cos(Time*31+i)),.74f*burn);
        }
    }
    if(ground>.001f)for(int i=0;i<4;++i){
        const V plume=Pads[i]+V(0,0,-18.);
        const double height=38.+ground*(36.+1.93*FMath::Sin(Time*27+i));
        M11Ferry::Flame(fans,plume,V(0,0,-1),12.,height,ground*.59f);
        const auto& n=Q.J.Planet;
        if(n.Hop.Height()<110.f){
            for(int j=0;j<17;++j){
                const float u=FMath::Frac(Time*.362f+j*.63141f);
                const float a=j*39.407f+i*.571f;
                const V across(FMath::Cos(a),FMath::Sin(a),0);
                const V p=(plume+across*(18.+109.*u)+V(0,0,-21.8+u*11.-n.Hop.Height()))*100.;
                const V b=across*(1173.+u*3518.);
                const V h(0,0,582.+u*1186.);
                float w=Blend(u,0,.28f)*(1.f-Blend(u,.33f,1.f))*ground*(1.f-Blend(n.Hop.Height(),12,97));
                spray.Quad(p-b-h,p-b+h,p+b+h,p+b-h,.52f*w,a);
            }
        }
    }
    for(auto* ship:Tugs)if(ship->IsVisible()){
        const V anchor=ship->GetRelativeLocation()*.01;
        for(int i:{-1,1})for(int side:{-1,1}){
            V engine=anchor+V(i*13.6,side*22.1,-5.19)*1.747;
            M11Ferry::Flame(fans,engine,V(0,0,-1),7.9,41.+FMath::Cos(Time*26+i)*3.2,.324f);
        }
    }
    jets.Send(SkyPlumes,false,true);fans.Send(Flare,false,true);spray.Send(Rime,false,true);
}
void FMeridianStage::ResetClock(){
    Firmament->SetVectorParameterValue(TEXT("Leg"),RGB(0,0,0));
    const int id=FMath::Max(0,Region);
    const auto& n=Q.J.Planet;
    const bool storm=(n.Storm&M11::Bit(id))!=0;
    const float azimuth=-.58f+id*.677f+.027f*n.Day;
    const float elevation=id==4?.351f:id==1?.716f:.48f;
    V sun(-FMath::Cos(azimuth),FMath::Sin(azimuth),elevation);
    Lighting(sun,storm?2.5f:4.571f,storm?RGB(.69f,.812f,1.f):RGB(1,.835f,.648f));
    Firmament->SetVectorParameterValue(TEXT("SkyData"),RGB(id==2?.87f:.37f,0,storm?.96f:.083f));
    const float beta=id*.58f+.217f;
    Firmament->SetVectorParameterValue(TEXT("Planet"),RGB(.886f*FMath::Cos(beta),.884f*FMath::Sin(beta)+.087f,.168f));
    Liner->SetActorLocationAndRotation(V(RestX,RestY,Plane)*100.,Rot::ZeroRotator);
    for(int i=0;i<4;++i){
        Prop[i]->SetVisibility(true);Stand[i]->SetVisibility(true);
        Prop[i]->SetRelativeLocation(Pads[i]*100.);
        Stand[i]->SetRelativeLocation(Pads[i]*100.);
    }
    for(int i=0;i<2;++i){
        Heat[i]->SetVisibility(true);Splice[i]->SetVisibility(true);
        Heat[i]->SetRelativeLocation(V(39,i?51:-51,0)*100.);
        Splice[i]->SetRelativeLocation(V(-77,i?53:-53,1)*100.);
    }
    for(auto* tug:Tugs)tug->SetVisibility(false);
    for(auto* rope:Ropes)rope->SetVisibility(false);
    LiftFX(0,0);
    const bool open=n.JoinedWork(M11::Alliance(id));
    if(Civic)Civic->SetVisibility(open);
    if(Runner)Runner->SetVisibility(open);
    for(auto& j:Rigging)j.Value->SetVisibility((n.Works&M11::Bit(j.Key))!=0);
}
void FMeridianStage::Transport(float dt){
    auto& n=Q.J.Planet;
    const bool flying=n.Stage==M11::Transfer;
    const bool refit=n.Stage==M11::Workshop;
    const float t=flying?n.Hop.Seconds:0.f;
    const float age=Q.PlanetAge;
    const float unpack=refit?Blend(age,.03f,3.867f):flying?1.f:0.f;
    const float warmup=flying?Blend(t,.23f,1.26f):0;
    const float ground=warmup*(1.-Blend(t,49.9f,53.76f));
    const float jets=flying?Blend(t,3.f,6.24f)*(1.f-Blend(t,39.51f,46.71f)):0.f;
    const float forward=Blend(t,1,9.7f)*(1-Blend(t,39.41f,51.f));
    const float a=Blend(t,0,18.f)*(1-Blend(t,36.f,50.f));
    const float height=flying?n.Hop.Height():0;
    const bool coast=t>28.f;
    const double dz=FMath::Min(7995.,double(height));
    V ship(RestX,RestY,M11::Mix(-1.6f,float(Plane),unpack)+dz);
    // The voyage spans thousands of kilometres. Close to the ground, translate the
    // model and the lens in metres; at height the nadir moves on the sphere.
    if(flying)ship.X+=coast?-1477.*(1.-Blend(t,41.2f,51.6f)):1281.*Blend(t,2.2f,8.2f);
    ship.Y+=n.Hop.Deviation*41.f;
    const Rot attitude(-5.6*(1-unpack)+forward*(coast?-4.1:5.8)+n.Hop.Vertical*3.6,
                       n.Hop.Deviation*7.72,5.1*(1-unpack)+n.Hop.Roll*.57);
    Liner->SetActorLocationAndRotation(ship*100.,attitude);
    auto attached=[&](int step){
        if(n.Build<=step)return 0.f;
        return n.Build>step+1||flying?1.f:Blend(Q.SwitchAge,0,1.14f);
    };
    // Both airframes heave on the same cable plan. On release, gather the
    // winches first and clear the vehicles before pitching the liner up.
    const bool lifters=(refit||flying||n.Page>=2)&&t<3.9f;
    const float slack=flying?Blend(t,.0f,.74f):0.f;
    const double aside=Blend(t,.62f,3.81f);
    for(int k=0;k<2;++k){
        const double x=k?116.:-115.;
        const double bob=1.828*FMath::Sin(Time*1.18+k*2.1);
        const V centre(x+aside*(k?336.:-314.),(k?1.:-1.)*aside*484.,
            86.21+46.*(1.-unpack)+bob+aside*244.);
        Tugs[k]->SetVisibility(lifters);
        Tugs[k]->SetRelativeLocation(centre*100.);
        for(int j=0;j<4;++j){
            auto* cable=Ropes[k*4+j];
            cable->SetVisibility(lifters&&slack<.999);
            V top=centre+V((j/2?1:-1)*2.682,(j%2?1:-1)*18.65,-8.437);
            V bottom(x+(j/2?17.6:-17.6),(j%2?1:-1)*23.,k?18.:22.);
            V end=FMath::Lerp(bottom,top,double(slack));
            cable->SetRelativeLocationAndRotation((top+end)*50.,(top-end).Rotation());
            cable->SetRelativeScale3D(V(FMath::Max(.01,(top-end).Size()),.608,.608));
        }
    }
    const float legs=1.-Blend(t,3,6.3f)+Blend(t,46.5f,50.1f);
    for(int i=0;i<4;++i){
        const float power=attached(1);
        const double spare=102.*(1-power)*(i%2?1.:-1.);
        Prop[i]->SetVisibility(n.Build>1);
        Stand[i]->SetVisibility(n.Build>1&&legs>.02f);
        Prop[i]->SetRelativeLocation((Pads[i]+V(0,spare,0))*100.);
        Stand[i]->SetRelativeLocation((Pads[i]+V(0,spare,(1.-legs)*21.))*100.);
        double deck=6.8;
        if(!coast){
            const auto foot=ship+Pads[i];
            double ab=FMath::Abs(foot.Y+496.+.067*(foot.X+126.));
            deck=5.94+M11::Geo::Relief(float(.0041*foot.X),float(.0041*foot.Y))*2.7-
                6.99*FMath::Exp(-FMath::Square(ab/73.))+9.52*FMath::Exp(-FMath::Square((ab-96.)/34.));
        }
        Stand[i]->SetRelativeScale3D(V(1,1,FMath::Clamp((Plane-16.-deck+2.45)/39.85,.797,1.194)));
    }
    for(int i=0;i<2;++i){
        Heat[i]->SetVisibility(n.Build>0);
        Splice[i]->SetVisibility(n.Build>2);
        Heat[i]->SetRelativeLocation(V(39,(i?1.:-1.)*(51.+52.*(1.-attached(0))),0)*100.);
        Splice[i]->SetRelativeLocation(V(-77,(i?1.:-1.)*(53.+44.*(1.-attached(2))),1)*100.);
    }
    const auto impact=Q.J.Impact();
    const auto coords=MeridianText::Course(impact.north/60.f,impact.east/60.f,n.Hop.Fraction());
    Firmament->SetVectorParameterValue(TEXT("Leg"),RGB(height,float(Radians(coords.X)),float(Radians(coords.Y))));
    Firmament->SetVectorParameterValue(TEXT("SkyData"),RGB(.27f,1.f-Blend(t,22,38),.51f*(1-a)));
    Firmament->SetVectorParameterValue(TEXT("Planet"),flying?RGB(.89f,.19f,.336f):RGB(-.521f,.811f,.176f));
    Ocean->SetVectorParameterValue(TEXT("Wake"),RGB(0,0,0));
    Earth->SetVectorParameterValue(TEXT("Cabin"),RGB(-8000,-8000,0));
    Lighting(V(-.672,.843,.601),4.97f-.91f*a,RGB(1.f,.846f,.721f),height>55000.);
    LiftFX(jets*n.Hop.Engine,ground*(.914f-.91f*a));
    if(!flying){
        double angle=FMath::Sin(age*.057)*.218;
        const bool yard=refit&&n.Build!=3;
        V off=V(354+angle*431.,-570.+83.*angle,106.+44.*angle);
        if(yard)off=V(91+67.*angle,-492.+angle*198.,93.);
        if(refit&&n.Build==2)off=V(-159.+57.*angle,-373.,61.);
        if(refit&&n.Build==3)off=V(-512.,-465.+angle*98.,128.);
        V left=V(off.Y,-off.X,0).GetSafeNormal();
        V point=ship+left*(yard?79.:125.);
        if(yard)point+=V(16,0,24);else point.Z+=24.;
        View(ship+off,point,refit?59:62);return;
    }
    const float track=Blend(t,1,10.f);
    V eye=FMath::Lerp(V(-501.,-442.,161.),V(-808.,-137.,156.),double(track));
    eye.Y+=FMath::Sin(t*.096f)*69.;
    eye.Z+=a*74.;
    if(t>39.7f)eye=FMath::Lerp(eye,V(-548.,-374.,228.),double(Blend(t,39.7f,52.5f)));
    if(coast)eye.Z=FMath::Max(eye.Z,162.+M11::Geo::Grade(0,float(ship.X+eye.X),float(ship.Y+eye.Y))-ship.Z);
    Rot turn(0,Q.EyeOffset,0);
    V aim(19,0,-36);
    if(Q.MeridianSeat){
        eye=attitude.RotateVector(V(161,0,58.7));
        aim=eye+Rot(Q.EyeTilt-6.f+n.Hop.Vertical*7.f,Q.EyeOffset+attitude.Yaw,0).Vector()*446.;
        View(ship+eye,ship+aim,82,n.Hop.Roll*.827f);
    }else{
        eye=turn.RotateVector(eye);
        aim.Z+=Q.EyeTilt*6.;
        View(ship+eye,ship+aim,62,n.Hop.Roll*.123f);
    }
}
