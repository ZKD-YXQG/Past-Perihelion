// SPDX-License-Identifier: MIT
#include "MeridianStage.h"
#include "PPShip.h"
#include "PrismPorts.h"
#include "ZenithDock.h"

using namespace M11Art;
using namespace M11Ferry;
void FMeridianStage::Flight(){
    Liner=Q.Group();
    RescueDrive.Build(Q,Liner,&Models);
    Q.Ship->MountModel(Liner,TEXT("SiteRelay"));
    Q.Ship->MountModel(Liner,TEXT("SitePumpBreach"));
    Q.Ship->MountModel(Liner,TEXT("SiteRCS"));
    if(!Q.Handheld)Q.Ship->MountModel(Liner,TEXT("SiteTrim"));
    BuildRecoveryKit();
    for(int i=0;i<2;++i){
        const auto& port=PP7::Prop::Main[i];
        Boosters[i].Install(Q,Liner,V(port.X,port.Y,port.Z),V(-1,0,0),port.Radius,0);
    }
    static_assert(UE_ARRAY_COUNT(PP7::Prop::Trim)==UE_ARRAY_COUNT(Vernier));
    for(int i=0;i<int(UE_ARRAY_COUNT(Vernier));++i){
        const auto& port=PP7::Prop::Trim[i];
        Vernier[i].Install(Q,Liner,V(port.X,port.Y,port.Z),V(port.Ex,port.Ey,port.Ez),port.Radius,1);
    }
    for(int i=0;i<4;++i)Downdraft[i].Install(Q,Liner,Pads[i]+V(0,0,-18.2),V(0,0,-1),11.68,1);
    for(auto& plume:Hoist)plume.Install(Q,Liner,{},V(0,0,-1),7.54,1);
    Rime=Q.Triangles(Liner,Cloud);
}
void FMeridianStage::LiftFX(float burn,float ground){
    CoastBatch spray;
    for(int i=0;i<2;++i){
        Boosters[i].Fire(Q.LastEye,burn,1.24+12.7*FMath::Sqrt(burn),Time,3.667f*i);
    }
    const auto& n=Q.J.Planet;
    const auto& leg=n.Hop;
    const float t=n.Stage==M11::Transfer?leg.Seconds:0.f;
    // Paired ports at both ends form a couple. A positive yaw needs exhaust
    // to port at the bow and starboard aft. Fire the opposite pair to arrest it.
    const float armed=Blend(t,3.16f,6.5f)*(1.f-Blend(t,43.4f,47.1f));
    const auto error=leg.Error();
    const float steering=FMath::Clamp((leg.Auto?error.X*3.73f:leg.Drift*1.42f)-.027f*leg.Roll,-1.f,1.f);
    const float tilt=FMath::Clamp((leg.Auto?error.Y*3.73f:leg.Sink*1.42f)-.14f*leg.Vertical,-1.f,1.f);
    for(int i=0;i<int(UE_ARRAY_COUNT(Vernier));++i){
        const auto& port=PP7::Prop::Trim[i];
        const double arm=port.X>0.?1.:-1.;
        const float throttle=float(FMath::Max(0.,-arm*(port.Ey*steering+port.Ez*tilt)));
        const float pulse=armed*Blend(throttle,.046f,.48f);
        Vernier[i].Fire(Q.LastEye,pulse,4.31+9.29*pulse,Time,i*.847f);
    }
    // Magnetic lips on the lift pods deflect their efflux in the direction
    // of travel for braking. Level the field before the shoes take weight.
    const float reverse=Blend(t,32.6f,40.6f)*(1.f-Blend(t,45.79f,49.4f));
    for(int i=0;i<4;++i){
        const float side=i%2?1.f:-1.f;
        const float trim=1.f+FMath::Clamp(.0061f*leg.Roll*side+(i/2?-1.f:1.f)*.123f*leg.Vertical,-.15f,.15f);
        const float power=FMath::Clamp(ground*trim,0.f,1.f);
        const V axis=V(.422*reverse-.071*Blend(t,3.f,6.f)*(1.f-Blend(t,8.f,13.f)),
            -.097*leg.Drift*armed,-1).GetSafeNormal();
        Downdraft[i].Shell->SetRelativeRotation(axis.ToOrientationQuat());
        const double span=FMath::Min(3.61+3.76*power,2.63+leg.Height()/11.68);
        Downdraft[i].Fire(Q.LastEye,power,span,Time,1.079f*i);
        if(ground<=.001f)continue;
        const V plume=Pads[i]+V(0,0,-18.);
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
    int slot=0;
    for(auto* ship:Tugs){
        const V anchor=ship->GetRelativeLocation()*.01;
        for(int i:{-1,1})for(int side:{-1,1}){
            V engine=anchor+V(i*13.6,side*22.1,-5.19)*1.747;
            Hoist[slot].SetCentre(engine);
            Hoist[slot].Fire(Q.LastEye,ship->IsVisible()?.617f:0.f,6.77,Time,slot*.381f);
            ++slot;
        }
    }
    spray.Send(Rime,false,true);
}
void FMeridianStage::ResetClock(){
    for(auto* layer:{Firmament,CloudDeck})layer->SetVectorParameterValue(TEXT("Leg"),RGB(0,0,0));
    const int id=FMath::Max(0,Region);
    const auto& n=Q.J.Planet;
    const bool storm=(n.Storm&M11::Bit(id))!=0;
    const float azimuth=-.58f+id*.677f+.027f*n.Day;
    // Local apparent sun at the six landing longitudes, from low amber
    // light over Cinder to the high, dry sky of the orbital receiver.
    constexpr float angles[]={.544f,.958f,.655f,.391f,.197f,.28f};
    constexpr float cloud[]={.296f,.082f,.897f,.636f,.207f,.492f};
    constexpr float rain[]={.097f,.041f,.312f,.216f,.157f,.461f};
    const float elevation=angles[id]+.054f*FMath::Sin(.63f*n.Day+id);
    const float dusk=1.f-Blend(elevation,.174f,.596f);
    V sun(-FMath::Cos(azimuth),FMath::Sin(azimuth),elevation);
    Lighting(sun,storm?2.5f:5.127f-.74f*dusk-.472f*cloud[id],
        storm?RGB(.69f,.812f,1.f):RGB(1,.888f-.226f*dusk,.739f-.374f*dusk));
    for(auto* layer:{Firmament,CloudDeck})layer->SetVectorParameterValue(TEXT("SkyData"),RGB(cloud[id],0,storm?.96f:rain[id]));
    const float beta=id*.58f+.217f;
    for(auto* layer:{Firmament,CloudDeck})layer->SetVectorParameterValue(TEXT("Planet"),RGB(.886f*FMath::Cos(beta),.884f*FMath::Sin(beta)+.087f,.168f));
    Liner->SetActorLocationAndRotation(V(RestX,RestY,Plane)*100.,Rot::ZeroRotator);
    RigStep(true,54.f,1.f);
    RescueDrive.ClearTransient();
    RescueDrive.Advance(0.f,{0,0,0,0,0,0},false,1.f,Skylight);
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
    const float unpack=refit?Q.FitSequence==0?Blend(Q.FittingProgress(),.421f,.971f):1.f:flying?1.f:0.f;
    const float warmup=flying?Blend(t,.23f,1.26f):0;
    const float ground=warmup*(1.-Blend(t,49.9f,53.76f));
    const float jets=flying?Blend(t,3.f,6.24f)*(1.f-Blend(t,24.91f,32.61f)):0.f;
    const float forward=Blend(t,1,9.7f)*(1-Blend(t,39.41f,51.f));
    const float a=Blend(t,0,18.f)*(1-Blend(t,36.f,50.f));
    const float height=flying?n.Hop.Height():0;
    const bool coast=t>28.f;
    const double dz=FMath::Min(7995.,double(height));
    V ship(RestX,RestY,M11::Mix(-1.6f,float(Plane),unpack)+dz);
    // The voyage spans thousands of kilometres. Close to the ground, translate the
    // model and the lens in metres; at height the nadir moves on the sphere.
    const auto impact=Q.J.Impact();
    const auto path=n.Hop.Track(MeridianText::LengthKm(impact.north/60.f,impact.east/60.f));
    if(flying)ship.X+=path.Local;
    ship.Y+=n.Hop.Deviation*41.f*(1.-Blend(t,46.f,51.f));
    const double gearClear=Blend(t,2.1f,5.4f)*(1.f-Blend(t,46.6f,51.02f));
    const double brake=Blend(t,28.f,35.9f)*(1.-Blend(t,40.8f,47.4f));
    const Rot attitude(-5.6*(1.-unpack)+gearClear*(forward*(5.8-9.9*Blend(t,24.f,31.f))+brake*13.12+n.Hop.Vertical*3.6),
                       gearClear*n.Hop.Deviation*7.72,5.1*(1.-unpack)+gearClear*n.Hop.Roll*.57);
    Liner->SetActorLocationAndRotation(ship*100.,attitude);
    RigStep(false,t,unpack);
    const auto coords=MeridianText::Course(impact.north/60.f,impact.east/60.f,path.Fraction);
    for(auto* layer:{Firmament,CloudDeck})layer->SetVectorParameterValue(TEXT("Leg"),RGB(height,float(Radians(coords.X)),float(Radians(coords.Y))));
    for(auto* layer:{Firmament,CloudDeck})layer->SetVectorParameterValue(TEXT("SkyData"),RGB(.27f,1.f-Blend(t,22,38),.51f*(1-a)));
    for(auto* layer:{Firmament,CloudDeck})layer->SetVectorParameterValue(TEXT("Planet"),flying?RGB(.89f,.19f,.336f):RGB(-.521f,.811f,.176f));
    Ocean->SetVectorParameterValue(TEXT("Wake"),RGB(0,0,0));
    Earth->SetVectorParameterValue(TEXT("Cabin"),RGB(-8000,-8000,0));
    Lighting(V(-.672,.843,.601),4.97f-.91f*a,RGB(1.f,.846f,.721f),height>55000.);
    const float drive=jets*n.Hop.Engine;
    RescueDrive.Advance(dt,{drive,drive,0,0,0,0},false,1.f-Blend(height,3200.f,58000.f),Skylight);
    if(!flying){
        WorkshopView(dt,ship);LiftFX(0,0);return;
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
        View(ship+eye,ship+aim,FMath::Clamp(82.f*Q.Dolly,48.f,101.f),n.Hop.Roll*.827f);
    }else{
        const double orbit=eye.Size()*Q.Dolly;
        Rot axis=eye.Rotation();
        axis.Pitch=FMath::Clamp(axis.Pitch-Q.EyeTilt,-39.,72.);
        eye=turn.RotateVector(axis.Vector()*orbit);
        const double floor=M11Landscape::Contact(coast?0:-1,ship.X+eye.X,ship.Y+eye.Y);
        eye.Z=FMath::Max(eye.Z,62.+floor-ship.Z);
        View(ship+eye,ship+aim,62,n.Hop.Roll*.123f);
    }
    const float cushion=1.f-Blend(height,2891.f,59609.f);
    LiftFX(drive,ground*cushion*(.907f+.03f*n.Hop.Engine));
}
