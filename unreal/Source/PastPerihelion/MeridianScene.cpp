// SPDX-License-Identifier: MIT
#include "MeridianStage.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"

using namespace M11Art;

void APrismPawn::MeridianScene(float dt){
    if(!J.Planet.Active())return;
    if(!MeridianArt){
        MeridianArt=MakeShared<FMeridianStage>(*this);
        MeridianArt->Setup();
    }
    if(MeridianArt->Ready)MeridianArt->Drawing(Page?0:dt);
}
void APrismPawn::ClearMeridian(){
    if(MeridianArt){MeridianArt->Destroy();MeridianArt.Reset();}
    MeridianPaint.Reset();
}
void FMeridianStage::Retire(AActor*& root){
    if(!root)return;
    Q.StageObjects.Remove(root);
    root->Destroy();root=nullptr;
}
void FMeridianStage::Destroy(){
    Retire(Platform);Retire(Port);Retire(Liner);Retire(Sky);
}
Ink* FMeridianStage::Make(const TCHAR* key){
    Ink* paint=Q.Mat7(key);
    checkf(paint,TEXT("Required Meridian paint %s is missing"),key);
    Q.MeridianPaint.Add(paint);return paint;
}
void FMeridianStage::Setup(){
    if(!Models.Load()){
        Q.Tell(PP_WORD("缺失载具模型，请校验运行包。","Coastal geometry missing. Verify the build."),true,30.f);
        UE_LOG(LogTemp,Error,TEXT("MERIDIAN_MESH_MISSING Flotilla.m11"));return;
    }
    Sky=Q.Group();
    CloudDeck=Make(TEXT("M11Overcast"));
    Firmament=Make(TEXT("M11Firmament"));Survey=Make(TEXT("M11Survey"));
    Evergreen=Make(TEXT("M11Fir"));Leaf=Make(TEXT("M11Leaf"));Rush=Make(TEXT("M11Reed"));
    Paint=Make(TEXT("M11Craft"));Earth=Make(TEXT("M11Coast"));Ocean=Make(TEXT("M11Tide"));
#if WITH_EDITOR
    for(auto& item:Q.Materials)if(item.Key.ToString().StartsWith(TEXT("M11"))&&item.Value)
        item.Value->EnsureIsComplete();
#endif
    auto fx=[&](float mode,RGB color){
        auto* m=Make(TEXT("M11Mist"));m->SetScalarParameterValue(TEXT("Mode"),mode);
        m->SetVectorParameterValue(TEXT("Colour"),color);return m;
    };
    Exhaust=fx(0,RGB(.071f,.56f,1.928f));Lift=fx(0,RGB(.337f,.72f,1.281f));
    Cloud=fx(4,RGB(.972f,.893f,.775f));Signal=fx(3,RGB(1.18f,.733f,.112f));
    Powder=fx(1,RGB(.507f,.471f,.361f));Ring=fx(2,RGB(.384f,.906f,1.1f));
    Heaven=Q.Solid(Sky,{},V(6700000.),Firmament,true);
    Heaven->SetCastShadow(false);
    Cirrus=Q.Solid(Sky,{},V(243000.),CloudDeck,true);
    Cirrus->SetCastShadow(false);Cirrus->SetVisibility(false);
    Cirrus->SetTranslucentSortPriority(-5);
    auto beam=[&](bool shadow){
        auto* l=NewObject<UDirectionalLightComponent>(Sky);
        Sky->AddInstanceComponent(l);l->SetupAttachment(Sky->GetRootComponent());
        l->SetCastShadows(shadow);
        if(shadow)l->SetDynamicShadowDistanceMovableLight(Q.Handheld?16200:84710);
        l->RegisterComponent();
        return l;
    };
    Key=beam(true);SkyLight=beam(false);
    Flight();
    Ready=true;
}
void FMeridianStage::Lighting(V sun,float power,const RGB& hue,bool space){
    Skylight=sun.GetSafeNormal();
    Key->SetWorldRotation((-Skylight).Rotation());Key->SetLightColor(hue);Key->SetIntensity(power);
    SkyLight->SetWorldRotation((Skylight*.58-V(0,0,.78)).Rotation());
    SkyLight->SetLightColor({.415f,.633f,.963f});SkyLight->SetIntensity(space?.63f:1.7f);
    for(auto* m:{Firmament,Paint,Ocean})m->SetVectorParameterValue(TEXT("Sun"),Color(Skylight));
}
void FMeridianStage::View(V eye,V aim,double fov,float roll){
    CameraOrigin=eye;
    float cx=1600,cy=900;
    if(Q.GetWorld()&&Q.GetWorld()->GetGameViewport()){
        FVector2D area(0,0);
        Q.GetWorld()->GetGameViewport()->GetViewportSize(area);
        if(area.X>10&&area.Y>10){cx=float(area.X);cy=float(area.Y);}
    }
    const double extra=FMath::Max(1.,double(cx/cy)*.5625);
    const double adjusted=2.*Degrees(FMath::Atan(FMath::Tan(Radians(fov*.5))*extra));
    Fov=adjusted;
    Q.Look(100.*eye,100.*aim,float(adjusted),roll);
    LookAt=Q.Lens->GetComponentRotation();
    Heaven->SetWorldLocation(eye*100.);Cirrus->SetWorldLocation(eye*100.);
}
void FMeridianStage::Globe(float dt){
    auto& net=Q.J.Planet;
    if(Q.AimDistrict>=0&&Q.AimDistrict<M11::Sites){
        const auto& station=M11::Atlas[Q.AimDistrict];
        const float to=station.Longitude-11.f;
        float delta=FMath::FindDeltaAngleDegrees(Q.MapYaw,to);
        Q.MapYaw=FMath::UnwindDegrees(Q.MapYaw+delta*(1.f-FMath::Exp(-5.12f*dt)));
        Q.MapTilt=FMath::FInterpTo(Q.MapTilt,station.Latitude*.87f,dt,5.f);
    }
    Q.MapScale=FMath::FInterpTo(Q.MapScale,Q.MapRange,dt,4.3f);
    const V north=Normal(Q.MapTilt,Q.MapYaw);
    const V right=FVector::CrossProduct(north,V::UpVector).GetSafeNormal();
    const float distance=3.78f*Q.MapScale;
    const V observer=distance*north;
    const V focus=right*(distance*.1624);
    View(observer*100.,focus*100.,64.);
    Survey->SetVectorParameterValue(TEXT("Origin"),Color(observer));
    Survey->SetScalarParameterValue(TEXT("Online"),float(net.Online()));
    Survey->SetScalarParameterValue(TEXT("Day"),float(net.Day));
    Project();
}
void FMeridianStage::Project(){
    // Pin coordinates are in the same 1600x900 design space as the type.
    // Re-project every frame so map dragging and the far-side mask agree.
    const V observer=CameraOrigin/100.;
    for(int i=0;i<M11::Sites;++i){
        const V unit=Normal(i);
        Q.PinDepth[i]=float((observer-unit).GetSafeNormal()|unit);
        V axis=LookAt.UnrotateVector(unit-observer);
        const double ratio=1280./FMath::Max(.001,axis.X);
        Q.ScreenPins[i]={axis.Y*ratio,-axis.Z*ratio};
    }
}
void FMeridianStage::Drawing(float dt){
    Time+=dt;
    const auto& n=Q.J.Planet;
    for(auto& m:Q.MeridianPaint)if(m&&m!=Earth)m->SetScalarParameterValue(TEXT("Epoch"),Time);
    const bool globe=n.OnMap();
    const float cloudHeight=n.Hop.Height();
    bool passing=n.Stage==M11::Transfer&&cloudHeight>188.f&&cloudHeight<19137.f;
    Cirrus->SetVisibility(passing);
    if(passing){
        CloudDeck->SetVectorParameterValue(TEXT("Flight"),RGB(cloudHeight,n.Hop.Seconds,0));
        CloudDeck->SetVectorParameterValue(TEXT("Sun"),Color(Skylight));
    }
    if(Last!=n.Stage)Heaven->SetMaterial(0,globe?Survey:Firmament);
    if(globe){
        if(Last!=n.Stage){
            Liner->SetActorHiddenInGame(true);
            if(Platform)Platform->SetActorHiddenInGame(true);
            if(Port)Port->SetActorHiddenInGame(true);
            Key->SetVisibility(false);SkyLight->SetVisibility(false);
        }
        Globe(dt);
    }else{
        const int world=n.InPort()?n.Site:n.Stage==M11::Transfer&&n.Hop.Seconds>28.f?0:-1;
        if(Region!=world)Site(world);
        const bool journey=n.Stage==M11::Transfer;
        const bool high=journey&&n.Hop.Height()>4800.f;
        if(Last!=n.Stage){Key->SetVisibility(true);SkyLight->SetVisibility(true);}
        if(Port->IsHidden()!=high)Port->SetActorHiddenInGame(high);
        if(!high){
            if(Runner&&Runner->IsVisible()){
                const float azimuth=Time*64.81f;
                Runner->SetRelativeRotation(Rot(0,azimuth,0));
            }
            for(int i=0;i<Turbines.Num();++i)Turbines[i]->SetRelativeRotation(Rot(0,0,Time*47.6+37.92*i));
            for(auto& point:Beacons){
                V location=point.Value;
                if(location.Z<.35f)point.Key->SetRelativeLocationAndRotation(
                    V(location.X,location.Y,M11::Geo::Tide(Region,float(location.X),float(location.Y),Time))*100.,
                    Rot(FMath::Sin(Time*.83)*3.1,0,FMath::Cos(Time*1.42)*4.1));
            }
        }
        if(n.InPort()){
            if(n.Car.Frame!=Vehicle||!Platform)Occupy(n.Car.Frame);
            Platform->SetActorHiddenInGame(false);
            Liner->SetActorHiddenInGame(Region!=0);
            if(Last!=n.Stage||Order!=n.Site)ResetClock();
            Order=n.Site;
            VehicleScene(dt);
        }else{
            if(Platform)Platform->SetActorHiddenInGame(true);
            Liner->SetActorHiddenInGame(false);
            Transport(dt);
            Order=-1;
        }
    }
    Last=n.Stage;
}
