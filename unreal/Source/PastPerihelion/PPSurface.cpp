#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInterface.h"

namespace {
double FrostHeight(double X,double D){
    const FVector2D P(X+3479.2,D-1717.4);
    auto Noise=[&](double Scale){return double(FMath::PerlinNoise2D(P/Scale));};
    const double Near=16*Noise(140)+5*Noise(43)+1.4*Noise(13);
    double Ridge=0;
    for(double Scale:{1670.,827.,384.,170.,79.,34.})
        Ridge+=Scale*(.45-FMath::Abs(Noise(Scale)));
    const double Foot=FMath::SmoothStep(790.,3250.,D);
    const double Far=FMath::SmoothStep(4200.,9500.,D);
    const double Drift=49*FMath::Exp(-FMath::Square((D-615)/170.))*(1+Noise(230));
    const double Valley=FMath::Exp(-FMath::Square((X-870-.46*D)/(450+.27*D)));
    return 17+Near+Drift+Foot*(.21*Ridge-130)+Far*(.48*Ridge+40-610*Valley);
}
}
double APPShip::Rift(double X,double Y){
    const double Zig=105*FMath::Sin(X*.006)+42*FMath::Sin(X*.021)+14*FMath::Sin(X*.071);
    const double First=FMath::Max(FMath::Abs(Y+3960+.31*X+Zig),FMath::Abs(X-2400)-3480.);
    const double Second=FMath::Max(FMath::Abs(Y-4350-.42*X-Zig),FMath::Abs(X+1000)-7000.);
    const double Branch=FMath::Max(FMath::Abs(Y+4940-.87*X+Zig*.45),FMath::Abs(X+700)-1500.);
    return FMath::Min3(First,Second,Branch);
}
double APPShip::Height(double X,double Y){
    const double R=FMath::Sqrt(X*X+Y*Y);
    const double Base=FrostHeight(X,-Y);
    const double Inner=8*FMath::PerlinNoise2D(FVector2D(X,Y)/95.)+27*FMath::PerlinNoise2D(FVector2D(X,Y)/390.);
    double Z=FMath::Lerp(Inner,Base,FMath::SmoothStep(5300.,12900.,R));
    const double Axis=Y-1190-95*FMath::Sin(X/825.);
    const double Drift=FMath::Exp(-FMath::Square((X-2640)/2160.)-FMath::Square(Axis/1170.));
    Z+=520*Drift;
    const double Trail=FMath::SmoothStep(-8400.,-5900.,X)*(1.-FMath::SmoothStep(-2800.,1400.,X));
    Z+=Trail*(163*FMath::Exp(-FMath::Square((FMath::Abs(Axis)-960)/287.))-128*FMath::Exp(-FMath::Square(Axis/580.)));
    const double Spur=Y+1460-.62*X+32*FMath::Sin(X/202.);
    Z+=(51*FMath::Exp(-FMath::Square((FMath::Abs(Spur)-278)/135.))-87*FMath::Exp(-FMath::Square(Spur/187.)))*FMath::Exp(-FMath::Square((X+1280)/2360.));
    Z+=125*FMath::Exp(-FMath::Square((X+850)/650.)-FMath::Square((Y+880)/240.));
    const double Gap=Rift(X,Y);
    Z+=39*FMath::Exp(-FMath::Square((Gap-172)/107.))-127*FMath::Exp(-FMath::Square(Gap/73.));
    if(FMath::Abs(X-1221)<225 && Y< -390 && Y> -1090)Z=FMath::Min(Z,-17.);
    const double Cabin=FMath::Max(FMath::Abs(X-330)-1040,FMath::Abs(Y)-390);
    return FMath::Lerp(-12.,Z,FMath::SmoothStep(0.,590.,Cabin));
}
void APPShip::BuildSurface(){
    auto NewMesh=[this](){
        auto* Mesh=NewObject<UProceduralMeshComponent>(this);
        AddInstanceComponent(Mesh);Mesh->SetupAttachment(RootComponent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Mesh;
    };
    auto* Land=NewMesh();
    constexpr int W=480,H=480;
    auto Axis=[](double T){return T*10100+FMath::Pow(T,10.)*T*23300;};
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
            const double E=15.;
            const FVector Normal(Height(X-E,-D)-Height(X+E,-D),Height(X,-D-E)-Height(X,-D+E),2*E);
            N.Add(Normal.GetSafeNormal());
            const double Scrape=FMath::Exp(-FMath::Square((-D+1460-.62*X)/185.)-FMath::Square((X+1300)/2800.));
            const double Rock=FMath::Max(FMath::Max(Scrape,1.-FMath::SmoothStep(25.,110.,Rift(X,-D))),FMath::Max(1.-FMath::SmoothStep(.67,.94,N.Last().Z),1.-FMath::SmoothStep(-51.,-17.,Z)));
            const double Mist=.75*FMath::SmoothStep(5000.,19900.,R);
            Climate.Add(FColor(uint8(Rock*255),uint8(Mist*255),0,255));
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
    Land->SetMaterial(0,Snow);
    Land->SetLightingChannels(true,true,false);
    Land->RegisterComponent();
    Scatter();
    auto* Fill=NewObject<UDirectionalLightComponent>(this);
    AddInstanceComponent(Fill);Fill->SetupAttachment(RootComponent);
    Fill->SetRelativeRotation(FRotator(-73,-130,0));Fill->SetLightColor(FLinearColor(.4f,.66f,1.f));
    Fill->SetLightingChannels(false,true,false);Fill->SetIntensity(1.24f);Fill->SetCastShadows(false);Fill->RegisterComponent();
    auto* Horizon=NewMesh();
    Horizon->SetCastShadow(false);
    TArray<FVector> Back;
    TArray<int32> Faces;
    TArray<FColor> Colors;
    Horizon->SetupAttachment(Firmament);
    constexpr int Slices=640,Bands=288;
    for(int J=0;J<=Bands;++J){
        const double A=UE_DOUBLE_PI*(double(J)/Bands-.5);
        for(int I=0;I<=Slices;++I){
            const double B=2*UE_DOUBLE_PI*I/Slices;
            const FVector Ray(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A));
            Back.Add(Ray*350000.);
            const float Fade=FMath::Exp(-FMath::Max(float(Ray.Z),0.f)*5.f);
            FLinearColor C=FMath::Lerp(FLinearColor(.009f,.023f,.069f),FLinearColor(.26f,.49f,.78f),Fade);
            const float Light=FMath::Max(0.f,float(FVector::DotProduct(Ray,FVector(-.754,-.528,.39).GetSafeNormal())));
            C+=FLinearColor(.54f,.43f,.32f)*FMath::Pow(Light,43.f);
            const FVector CloudCoord=Ray*FVector(3.5,3.5,10)+FVector(1.8,2.1,4.3);
            const float MistBand=FMath::Clamp((FMath::PerlinNoise3D(CloudCoord)+.44f*FMath::PerlinNoise3D(2.6*CloudCoord)+.18f*FMath::PerlinNoise3D(7.*CloudCoord))*.29f+.018f,0.f,.17f);
            C=FMath::Lerp(C,FLinearColor(.6f,.74f,.87f),MistBand);
            Colors.Add(C.ToFColor(false));
            if(I&&J){const int K=Back.Num()-Slices-3;Faces.Append({K,K+1,K+Slices+1,K+1,K+Slices+2,K+Slices+1});}
        }
    }
    Horizon->CreateMeshSection(0,Back,Faces,{}, {},Colors,{},false);
    Horizon->SetMaterial(0,Sky);Horizon->RegisterComponent();
    auto* Sun=NewObject<UDirectionalLightComponent>(this);
    AddInstanceComponent(Sun);Sun->SetupAttachment(RootComponent);
    Sun->SetRelativeRotation(FRotator(-23,35,0));Sun->SetLightColor(FLinearColor(.84f,.91f,1.f));
    Sun->SetIntensity(3.4f);Sun->SetCastShadows(true);Sun->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("FROST_SURFACE triangles=%d"),Tri.Num()/3);
}






