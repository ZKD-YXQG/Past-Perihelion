#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInterface.h"

#include "RiftMap.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
double SquarePulse(double X){return FMath::Exp(-X*X);}
// CPU height queries and rendered terrain use exactly the same bilinear sample.
struct FDivide {
    static constexpr int Edge=2049;
    TArray<uint8> Bytes;
    FDivide(){
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Geometry/Vigil.topo")))||Bytes.Num()!=Edge*Edge*2){
            Bytes.Empty();UE_LOG(LogTemp,Error,TEXT("Missing or truncated rescue basin"));
        }
    }
    double At(int i)const{return ((uint32(Bytes[i*2+1])<<8)+Bytes[i*2])*2.5-16000.;}
    double Read(double X,double Y,double Fallback)const{
        if(Bytes.IsEmpty())return Fallback;
        const double x=FMath::Clamp(1024.+X/250.,0.,2047.999);
        const double y=FMath::Clamp(1024.+Y/250.,0.,2047.999);
        const int i=int(x)+int(y)*Edge;
        return FMath::Lerp(FMath::Lerp(At(i),At(i+1),x-int(x)),
            FMath::Lerp(At(i+Edge),At(i+1+Edge),x-int(x)),y-int(y));
    }
};
double Shelf(double X,double Y){
    auto Noise=[&](double D){return double(FMath::PerlinNoise2D(FVector2D(X+351.73,Y-789.49)/D));};
    const double R=FMath::Sqrt(X*X+Y*Y);
    const double Axis=Y-4370-198*FMath::Sin(.0008*X);
    // Keep approach routes rolling but walkable; the outer moraine changes scale
    // beyond the foreground. The ice traces the entire stern skid, not just the exit.
    const double Distance=FMath::SmoothStep(3600.,23700.,R);
    const double Outer=FMath::SmoothStep(17300.,39000.,R);
    const double Skyline=FMath::SmoothStep(33200.,76000.,R);
    double Z=388*Noise(6700)+160*Noise(2320)+67*Noise(1120);
    const double Scar=FMath::SmoothStep(-38600.,-23800.,X)*(1.-FMath::SmoothStep(-12800.,5700.,X));
    Z+=Scar*(359*SquarePulse((FMath::Abs(Axis)-4200)/880.)-288*SquarePulse(Axis/3300.));
    const double Drift=SquarePulse((X-14000)/8180.)*SquarePulse((Axis+372)/4300.);
    Z+=2840*Drift;
    Z+=721*SquarePulse((X+5740)/4340.)*SquarePulse((Y+80)/1160.);
    Z+=405*SquarePulse((X-4000)/1620.)*SquarePulse((Y-67)/876.);
    Z+=159*SquarePulse((X+11360)/4600.)*SquarePulse((Y+11260)/342.);
    const double Dunes=Y+.27*X+417*Noise(2750)+145*Noise(652);
    const double Size=.42+.58*Noise(1619.);
    const double Furrows=16*FMath::Sin(Dunes*.00765)+12*FMath::Sin(.013*Dunes+1.2*Noise(550.));
    Z+=(Furrows*Size*(.46+.58*Distance)+6*FMath::Sin(Dunes*.029)*Noise(204.))*(1.-Outer);
    Z+=Outer*(312.*Noise(4460)+246.*Noise(2390));
    Z+=380*SquarePulse((X+12850)/6600.)*SquarePulse((Y+13450)/2860.);
    Z+=570*SquarePulse((X-9260)/4250.)*SquarePulse((Y+16960)/8110.);
    const double Ridges=1.-FMath::Abs(Noise(29500))*.72-.27*FMath::Abs(Noise(12300))-.11*FMath::Abs(Noise(4450));
    const double Crest=FMath::Clamp(Ridges,.08,1.);
    const double Range=FMath::Square(Crest);
    Z+=Outer*(1370*Range-560)+Skyline*(Range*7250+480+1520*Noise(20700))+Outer*(Noise(1300)*394+Noise(560)*196);
    if(R>20900.){
        static const FDivide Basin;
        const double Relief=Basin.Read(X,Y,Z);
        Z=FMath::Lerp(Z,Relief+95*Noise(756)+21*Noise(284),FMath::SmoothStep(20900.,40600.,R));
    }
    return Z;
}
}
double APPShip::Rift(double X,double Y,FVector2D* Profile){
    const double Zig=123*FMath::Sin(X*.0047)+39*FMath::Sin(X*.019)+14*FMath::Sin(X*.071);
    const double North=FMath::Max(FMath::Abs(Y+4130+.23*X+Zig),FMath::Abs(X-2820)-5220.);
    const double West=FMath::Max(FMath::Abs(Y+12220+.29*X-Zig),FMath::Abs(X+9270)-7700.);
    const double East=FMath::Max(FMath::Abs(Y+18940-.53*X+Zig),FMath::Abs(X-12550)-7200.);
    const double South=FMath::Abs(Y+26040+.23*X+Zig*2.);
    const double distance=FMath::Min(FMath::Min(North,West),FMath::Min(East,South));
    if(Profile){
        // A distance with a sign interpolates through zero on the coarse
        // map mesh. The second component fades both ends and distant ice.
        const double signedY=distance==North?Y+4130+.23*X+Zig:distance==West?Y+12220+.29*X-Zig:
            distance==East?Y+18940-.53*X+Zig:Y+26040+.23*X+Zig*2.;
        const double dx=distance==North?FMath::Abs(X-2820)-5220.:distance==West?FMath::Abs(X+9270)-7700.:
            distance==East?FMath::Abs(X-12550)-7200.:FMath::Abs(X)-35500.;
        const double fade=(1.-FMath::SmoothStep(-1160.,0.,dx))*(1.-FMath::SmoothStep(800.,1690.,distance));
        *Profile={FMath::Clamp(signedY*.01,-20.,20.),fade};
    }
    return distance;
}
double APPShip::Height(double X,double Y){
    double Z=Shelf(X,Y);
    const double Gap=Rift(X,Y);
    const double Range=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
    if(Range<37000){
        // Wind-packed snow over fissures carries the player; open branches cut deeper.
        const double Route=PPField::Exposure(X,Y);
        const double Cover=FMath::SmoothStep(295.,680.,PPField::Nearest(X,Y));
        const double Fracture=43*SquarePulse((Gap-207)/132.)-143*SquarePulse(Gap/88.);
        const double Spur=Y+2470-.48*X+62*FMath::Sin(X/202.);
        Z+=Cover*((.08+.92*Route)*Fracture+13*FMath::PerlinNoise2D(FVector2D(X,Y)/135.)+
            (61*SquarePulse((FMath::Abs(Spur)-363)/215.)-75*SquarePulse(Spur/265.))*SquarePulse((X+4930)/6230.));
        Z+=181*SquarePulse((X+910)/574.)*SquarePulse((Y+680)/661.);
        // The collapsed outer lock descends 3.6 m diagonally onto the ice.
        const double GapToSill=FMath::Max(FMath::Abs(X-1221)-250,FMath::Abs(Y+1120)-692);
        Z=FMath::Lerp(-31.,Z,FMath::SmoothStep(0.,760.,GapToSill));
        const double Bay=FMath::Max(FMath::Abs(X-788)-1736,FMath::Abs(Y)-458);
        Z=FMath::Lerp(7.,Z,FMath::SmoothStep(0.,420.,Bay));
        const double Ward=FMath::Max(FMath::Abs(X-2855)-1660,FMath::Abs(Y-1310)-1690);
        if(Ward<409.)Z=FMath::Lerp(FMath::Min(-97.,Z),Z,FMath::SmoothStep(0.,409.,Ward));
    }
    // A wind-packed plane under the detached gallery, feathered outwards.
    const FVector2D Offset=FVector2D(X,Y)-PPField::XY[PPField::Salvage];
    const double Edge=FMath::Max(FMath::Abs(Offset.X)-367.,FMath::Abs(Offset.Y)-1120.);
    if(Edge<490.){
        const FVector Up=PPField::TubeRotation().GetUpVector();
        const double Plane=Shelf(PPField::XY[PPField::Salvage].X,PPField::XY[PPField::Salvage].Y)-(Up.X*Offset.X+Up.Y*Offset.Y)/Up.Z;
        Z=FMath::Lerp(Plane,Z,FMath::SmoothStep(0.,490.,Edge));
    }
    return Z;
}
bool APPShip::Inside(FVector L)const{
    const FVector P=ToDeck(L);
    return InGallery(P) || InWard(P) || (P.Z>0 && P.Z<345 && P.X>-681 && P.X<2355 && FMath::Abs(P.Y)<(P.X<1350?375:160));
}
void APPShip::BuildSurface(){
    auto NewMesh=[this](){
        auto* Mesh=NewObject<UProceduralMeshComponent>(this);
        AddInstanceComponent(Mesh);Mesh->SetupAttachment(RootComponent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Mesh;
    };
    auto* Land=NewMesh();GroundCover=Land;
    #if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    constexpr int W=408,H=408;
#else
    constexpr int W=688,H=688;
#endif
    auto Axis=[](double T){return T*(14170+FMath::Pow(T,4.)*42700+FMath::Pow(T,10.)*183000);};
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<int32> Tri;
    TArray<FColor> Climate;
    for(int J=0;J<=H;++J){
        const double T=double(J)/H;
        const double D=Axis(2*T-1);
        for(int I=0;I<=W;++I){
            const double X=Axis(2.*I/W-1.);
            const double R=FMath::Sqrt(X*X+D*D);
            const double Z=Height(X,-D);
            V.Add(FVector(X,-D,Z));
            UV.Add(FVector2D(X,D)/218.);
            const double E=FMath::Clamp(R*.0028,15.,1070.);
            const FVector Normal(Height(X-E,-D)-Height(X+E,-D),Height(X,-D-E)-Height(X,-D+E),2*E);
            N.Add(Normal.GetSafeNormal());
            const double Scrape=FMath::Exp(-FMath::Square((-D+2470-.48*X)/365.)-FMath::Square((X+4930)/6410.));
            const double Gap=Rift(X,-D);
            const double Slope=1.-FMath::SmoothStep(.69,.96,N.Last().Z);
            const double Frost=.5+.5*FMath::PerlinNoise2D(FVector2D(X,D)/2217.);
            const double Gravel=FMath::SmoothStep(.71,.91,Frost)*FMath::SmoothStep(711.,2530.,R);
            const double Rock=FMath::Max3(FMath::Max(Slope,Gravel*.68),Scrape,(1.-FMath::SmoothStep(-315.,-77.,Z))*.68);
            const double Mist=.37*FMath::SmoothStep(15700.,117300.,R);
            const double Blue=(1.-FMath::SmoothStep(54.,246.,Gap))*(1.-FMath::SmoothStep(29000.,44000.,R));
            Climate.Add(FColor(uint8(Rock*255),uint8(Mist*255),uint8(Blue*255),255));
            if(I&&J){
                const int K=V.Num()-W-3;

                Tri.Append({K,K+1,K+W+1,K+1,K+W+2,K+W+1});
            }
        }
    }
    Land->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Land->SetCollisionResponseToAllChannels(ECR_Block);
    Land->bUseComplexAsSimpleCollision=true;
    Land->CreateMeshSection(0,V,Tri,N,UV,Climate,{},true);
    Land->SetMaterial(0,Snowfield);
    Land->SetLightingChannels(true,true,false);
    Land->RegisterComponent();
    Scatter();
    RimLight=NewObject<UDirectionalLightComponent>(this);
    AddInstanceComponent(RimLight);RimLight->SetupAttachment(RootComponent);
    RimLight->SetRelativeRotation(FRotator(-52,-115,0));RimLight->SetLightColor(FLinearColor(.49f,.69f,1.));
    RimLight->SetLightingChannels(false,true,false);RimLight->SetIntensity(1.38f);RimLight->SetCastShadows(false);RimLight->RegisterComponent();
    auto* Bounce=NewObject<UDirectionalLightComponent>(this);
    AddInstanceComponent(Bounce);Bounce->SetupAttachment(RootComponent);
    Bounce->SetRelativeRotation(FRotator(49,111,0));Bounce->SetLightColor(FLinearColor(.34f,.54f,.78f));
    Bounce->SetLightingChannels(false,true,false);Bounce->SetIntensity(.84f);Bounce->SetCastShadows(false);Bounce->RegisterComponent();
    auto* Horizon=NewMesh();
    Horizon->SetCastShadow(false);
    TArray<FVector> Back;
    TArray<int32> Faces;
    TArray<FColor> Colors;
    Horizon->SetupAttachment(Firmament);
    constexpr int Slices=128,Bands=64;
    for(int J=0;J<=Bands;++J){
        const double A=UE_DOUBLE_PI*(double(J)/Bands-.5);
        for(int I=0;I<=Slices;++I){
            const double B=2*UE_DOUBLE_PI*I/Slices;
            const FVector Ray(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A));
            Back.Add(Ray*350000.);
            Colors.Add(FColor::White);
            if(I&&J){const int K=Back.Num()-Slices-3;Faces.Append({K,K+1,K+Slices+1,K+1,K+Slices+2,K+Slices+1});}
        }
    }
    Horizon->CreateMeshSection(0,Back,Faces,{}, {},Colors,{},false);
    Dome=UMaterialInstanceDynamic::Create(Atmosphere,this);
    Horizon->SetMaterial(0,Dome);Horizon->RegisterComponent();
    KeyLight=NewObject<UDirectionalLightComponent>(this);
    AddInstanceComponent(KeyLight);KeyLight->SetupAttachment(RootComponent);
    KeyLight->SetRelativeRotation(FVector(.796,.428,-.298).Rotation());
    KeyLight->SetLightColor(FLinearColor(1.f,.784f,.567f));
    KeyLight->SetAtmosphereSunLight(true);KeyLight->SetLightSourceAngle(1.57f);
    KeyLight->SetDynamicShadowDistanceMovableLight(48600.f);KeyLight->SetCascadeDistributionExponent(3.5f);
    KeyLight->SetCascadeTransitionFraction(.16f);KeyLight->SetShadowBias(.4f);
    KeyLight->SetIntensity(6.1f);KeyLight->SetCastShadows(true);KeyLight->RegisterComponent();
    Haze=NewObject<UExponentialHeightFogComponent>(this);AddInstanceComponent(Haze);Haze->SetupAttachment(RootComponent);
    Haze->SetRelativeLocation(FVector(0,0,510));Haze->SetFogHeightFalloff(.16f);
    Haze->SetFogInscatteringColor(FLinearColor(.32f,.446f,.60f));Haze->SetFogMaxOpacity(.89f);
    Haze->SetDirectionalInscatteringColor(FLinearColor(.62f,.31f,.132f));
    Haze->SetDirectionalInscatteringExponent(12.f);Haze->SetDirectionalInscatteringStartDistance(1590);
    Haze->SetStartDistance(526);Haze->SetFogCutoffDistance(312000);
    Haze->SetSecondFogHeightOffset(-475.f);
    Haze->SetSecondFogHeightFalloff(1.25f);
#if PLATFORM_WINDOWS
    Haze->SetVolumetricFog(true);
    Haze->SetVolumetricFogDistance(27300.f);
    Haze->SetVolumetricFogStartDistance(189.f);
    Haze->SetVolumetricFogNearFadeInDistance(348.f);
    Haze->SetVolumetricFogScatteringDistribution(.427f);
    Haze->SetVolumetricFogExtinctionScale(.63f);
    Haze->SetVolumetricFogAlbedo(FColor(204,224,242));
    KeyLight->SetVolumetricScatteringIntensity(1.37f);
    RimLight->SetVolumetricScatteringIntensity(.4f);
#endif
    Haze->RegisterComponent();
    SetAir(0.f,.2f);
    UE_LOG(LogTemp,Display,TEXT("FROST_SURFACE triangles=%d"),Tri.Num()/3);
}

void APPShip::SetAir(float Altitude,float Wind){
    if(!Dome||!Haze)return;
    Dome->SetScalarParameterValue(TEXT("High"),Altitude);
    Dome->SetScalarParameterValue(TEXT("Squall"),Wind);
    KeyLight->SetIntensity((5.04f-3.43f*Wind)*(1.f+Altitude*.18f));
    KeyLight->SetLightColor(FMath::Lerp(FLinearColor(1.f,.784f,.585f),FLinearColor(.84f,.91f,1.f),Altitude));
    RimLight->SetIntensity(1.13f+Wind*1.04f-.76f*Altitude);
    const float Opacity=(1.f-Altitude)*(bOutside?1.f:.54f);
    Haze->SetFogDensity((.0052f+.0321f*Wind*Wind)*Opacity);
    Haze->SetSecondFogDensity((.0032f+.0231f*Wind)*Opacity);
}
