#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace {
constexpr double BoardX=-40, YFace=-239, BoardZ=145;
double SocketCenter(int32 I){return BoardX-36+26*I;}
const FLinearColor Dormant(.045f,.06f,.07f), AmberLamp(2.6f,.47f,.04f), GreenLamp(.19f,2.41f,1.26f);

// One flexible lead. Endpoints follow the two backshells. Find the bow which
// conserves cable length rather than stretching the tube when the plug moves.
void RouteLead(UProceduralMeshComponent& Cable,FVector A,FVector B,int32 Lane){
    constexpr int32 Steps=24,Radial=9;
    const FVector Sag=FVector((Lane-1)*.12,1.,-.27).GetSafeNormal();
    auto Vertex=[&](double T,double Bow){
        const FVector Offset=Sag*Bow;
        const double U=1.-T;
        return A*(U*U*U)+(A+Offset)*(3*U*U*T)+(B+Offset)*(3*T*T*U)+B*(T*T*T);
    };
    double Low=0,High=32;
    for(int k=0;k<12;++k){
        double Test=(Low+High)*.5;
        double Length=0;
        FVector Prev=A;
        for(int j=1;j<=Steps;++j){
            const auto P=Vertex(double(j)/Steps,Test);
            Length+=(P-Prev).Size();Prev=P;
        }
        if(Length<44.5)Low=Test;else High=Test;
    }
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;TArray<int32> Tri;
    Points.Reserve((Steps+1)*Radial); Normals.Reserve((Steps+1)*Radial);
    UV.Reserve((Steps+1)*Radial);Tri.Reserve(Steps*Radial*6);
    for(int i=0;i<=Steps;++i){
        const double T=double(i)/Steps;
        const auto Center=Vertex(T,High);
        const auto Tangent=(Vertex(T+.0001,High)-Vertex(T-.0001,High)).GetSafeNormal();
        const auto Side=FVector::CrossProduct(Tangent,FVector::ForwardVector).GetSafeNormal();
        const auto Up=FVector::CrossProduct(Side,Tangent);
        for(int j=0;j<Radial;++j){
            const double Phase=2.*PI*j/Radial;
            const auto Normal=Up*FMath::Cos(Phase)+Side*FMath::Sin(Phase);
            Points.Add(Center+Normal*1.126);Normals.Add(Normal);UV.Add({T,double(j)/Radial});
            if(i>0){
                int32 C=i*Radial+j,D=i*Radial+(j+1)%Radial;
                Tri.Append({C-Radial,C,D,D,D-Radial,C-Radial});
            }
        }
    }
    if(Cable.GetNumSections())Cable.UpdateMeshSection(0,Points,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>());
    else Cable.CreateMeshSection(0,Points,Tri,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
}
}

void APPShip::BuildColdStore(){
    auto Mount=[&](const TCHAR* Label,FVector At,double Yaw=0.){
        auto* Piece=MountModel(this,Label);
        if(Piece){
            Piece->AttachToComponent(DeckRoot,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            Piece->SetRelativeLocationAndRotation(At,FRotator(0,Yaw,0));
        }
        return Piece;
    };
    const FLinearColor Orange(.98f,.224f,.043f);
    Mount(TEXT("RelayBench"),{BoardX,YFace,BoardZ});
    Breaker=Mount(TEXT("RelayLever"),{6,-221,145});
    Glove=Mount(TEXT("RelayGlove"),{-76,-210,154});
    if(Glove)Glove->SetVisibility(false);
    BreakerGlove=Mount(TEXT("RelayGrip"),{6,-206,145});
    if(BreakerGlove)BreakerGlove->SetVisibility(false);
    for(int32 i=0;i<3;i++){
        const double X=SocketCenter(i);
        Jacks.Add(Mount(TEXT("RelayJack"),{X,-223,154}));
        Jacks.Add(Mount(TEXT("RelayJack"),{X,-223,128}));
        auto* WireMesh=NewObject<UProceduralMeshComponent>(this);
        AddInstanceComponent(WireMesh);WireMesh->SetupAttachment(DeckRoot);
        WireMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        WireMesh->SetGenerateOverlapEvents(false); WireMesh->SetCastShadow(true);
        WireMesh->RegisterComponent();
        auto* Rubber=UMaterialInstanceDynamic::Create(Alloy,this);
        Rubber->SetVectorParameterValue(TEXT("Color"),i==0?Orange*4.f:i==1?FLinearColor(.432f,.57f,.62f):FLinearColor(.13f,2.11f,2.07f));
        Rubber->SetScalarParameterValue(TEXT("Metal"),.094f);
        Rubber->SetScalarParameterValue(TEXT("Rough"),.51f);
        WireMesh->SetMaterial(0,Rubber);Leads.Add(WireMesh);
        TestLights.Add(Shape(Cube,{X,-224.63,139.18},{9.8,.361,1.12},{.28f,.83f,.96f}));
    }
    const FVector Bay(-526,303,129);
    Mount(TEXT("RelayLocker"),Bay,180);
    Tray=Mount(TEXT("RelayTray"),Bay,180);
    Loom=Mount(TEXT("RelayKit"),Bay,180);
    auto* Guard=Shape(Cube,{-526,301,108},{109,67,216},FLinearColor::Black,true);
    Guard->SetVisibility(false);Guard->SetCastShadow(false);
    SpareLight=Shape(Cube,{-526,269,160},{42,2,1.69},{.95f,.21f,.038f});
    Mount(TEXT("RelayPressure"),{352,193,129},90);
    Needle=Mount(TEXT("RelayNeedle"),{338.41,193,135},90);
    Wheel=Mount(TEXT("RelayWheel"),{334,193,99},90);
    LeftLeaf=Mount(TEXT("RelayPort"),{404,0,0},90);
    RightLeaf=Mount(TEXT("RelayStarboard"),{404,0,0},90);
    Mount(TEXT("RelayDock"),{965,221,122},180);
    Primary=Mount(TEXT("RelayCell"),{965,202,116},180);
    BenchLamp=Lamp({-41,-159,219},FLinearColor(.68f,.84f,.92f),765,272);
    VentLamp=Lamp({244,158,191},FLinearColor(.63f,.82f,1),1014,303);
    Lamp({-514,151,204},FLinearColor(.64f,.79f,.92f),1197,303);
    RestoreColdStore();
}
void APPShip::Wire(int32 I,float Travel,float Grip){
    if(!Leads.IsValidIndex(I)||!Jacks.IsValidIndex(I*2+1))return;
    const bool Visible=Trail.Aux>=2;
    for(int j=0;j<2;++j)if(Jacks[I*2+j])Jacks[I*2+j]->SetVisibility(Visible);
    auto* Cable=Leads[I].Get();Cable->SetVisibility(Visible);
    if(Glove)Glove->SetVisibility(Visible&&Grip>.0001f);
    if(!Visible)return;
    const double X=SocketCenter(I);
    const double Reach=FMath::SmoothStep(0.,1.,double(Travel));
    const double Lift=FMath::SmoothStep(.075,.79,double(Travel));
    const double Bow=FMath::Sin(Reach*PI);
    // Pull out of the insulated parking clip, loop clear of the sockets, seat axially.
    const FVector Tip(X+8.25*(1-Lift)+2.17*Bow,-223.+2.76*(1-Reach)+9.9*Bow,119.+35.*Lift);
    if(Jacks[I*2])Jacks[I*2]->SetRelativeLocation(Tip);
    if(Glove && Grip>.0001f){
        Glove->SetRelativeLocationAndRotation(Tip+FVector(0,2.7,0)+FVector(13.,30.,-63.)*(1.-Grip),FRotator(0,-5.*Bow,12.*Bow));
    }
    RouteLead(*Cable,{X,-210.6,128},Tip+FVector(0,12.39,0),I);
}
void APPShip::PoseBreaker(float Fraction){
    if(Breaker)Breaker->SetRelativeRotation(FQuat(FVector::ForwardVector,FMath::Lerp(-.86,.86,double(Fraction))));
}
void APPShip::WorkHand(float Amount,float Handle){
    if(!BreakerGlove)return;
    BreakerGlove->SetVisibility(Amount>.0001f);
    const double Alpha=FMath::Lerp(-.86,.86,double(Handle));
    const auto Q=FQuat(FVector::ForwardVector,Alpha);
    const FVector P=FVector(6,-221,145)+Q.RotateVector({0,16.7,0})+FVector(22,39,-77)*(1.-Amount);
    BreakerGlove->SetRelativeLocationAndRotation(P,FQuat(FVector::ForwardVector,Alpha*.134));
}
void APPShip::WheelHand(float Amount,float Reading){
    if(!Glove)return;
    Glove->SetVisibility(Amount>.0001f);
    const auto Basis=FRotator(0.,90.,0.).Quaternion();
    const double Angle=FMath::DegreesToRadians((Reading-86.)*15.6);
    FVector P=FVector(334,193,99)+Basis.RotateVector({10.*FMath::Cos(Angle),2.,-10.*FMath::Sin(Angle)});
    Glove->SetRelativeLocationAndRotation(P+FVector(-56,29,-48)*(1.-Amount),Basis*FQuat(FVector::RightVector,Angle*.08));
}
void APPShip::Dial(float Reading){
    const auto Basis=FRotator(0,90,0).Quaternion();
    if(Needle)Needle->SetRelativeRotation(Basis*FQuat(FVector::RightVector,FMath::DegreesToRadians(-119.+(double(Reading)-74.)*238./36.)));
    if(Wheel)Wheel->SetRelativeRotation(Basis*FQuat(FVector::RightVector,FMath::DegreesToRadians((Reading-86.)*15.6)));
}
void APPShip::DrawTray(float Fraction){
    TrayOpen=Fraction;
    const FVector Bay(-526,303-34.*FMath::SmoothStep(0.f,.71f,Fraction),129);
    if(Tray)Tray->SetRelativeLocation(Bay);
    if(Loom){
        Loom->SetRelativeLocation(Bay+FVector(0,-18,18)*FMath::SmoothStep(.63f,1.f,Fraction));
        Loom->SetVisibility(Trail.Aux<2);
    }
}
void APPShip::ValvePose(float T){
    ValveTurn=T;
    if(Bleed)Bleed->SetRelativeRotation(FRotator(-44.+82.*FMath::SmoothStep(.11f,.91f,T),0,0));
}
void APPShip::MoveCell(float T){
    if(!Primary)return;
    Primary->SetVisibility(T>0.f);
    const float Lift=FMath::SmoothStep(0.f,.6f,T),Push=FMath::SmoothStep(.53f,.94f,T);
    Primary->SetRelativeLocationAndRotation({965+22.*(1-Lift),202-36.*(1-Push),116-32.*(1-Lift)},FRotator(0,180+19*(1-Lift),-17*(1-Lift)));
}
void APPShip::DressBus(){
    for(int i=0;i<TestLights.Num();i++){
        const bool Linked=(Trail.Links&(1<<i))!=0;
        Tint(TestLights[i],Linked?(Trail.Aux==3?GreenLamp:AmberLamp):Dormant);
    }
    Tint(SpareLight,Trail.Aux==1?AmberLamp:Dormant);
}
void APPShip::DoorTrack(float Amount){
    const float Travel=FMath::SmoothStep(.11f,.96f,Amount);
    const double Depth=404+3.4*FMath::SmoothStep(0.f,.126f,Amount);
    if(LeftLeaf)LeftLeaf->SetRelativeLocation({Depth,-132.*Travel,0});
    if(RightLeaf)RightLeaf->SetRelativeLocation({Depth,132.*Travel,0});
    // Keep a solid blocker until the opening has cleared a standing crew member.
    if(Hatch)Hatch->SetRelativeLocation({404,0,Amount>=.87f?405.:130.});
}
void APPShip::RestoreColdStore(){
    DrawTray(0);MoveCell(Trail.Drive>0?1.f:0.f);
    ValvePose(Jam==2?1.f:0.f);
    Dial(float(Trail.Pressure));PoseBreaker(Trail.Aux==0?.51f:Trail.Aux==3?1.f:0.f);
    for(int i=0;i<3;i++)Wire(i,(Trail.Links&(1<<i))?1.f:0.f);
    DressBus();
}
void APPShip::UpdateColdStore(float Dt){
    if(Flight)return;
    if(TrayOpen>0.f && Trail.Aux>=2)DrawTray(FMath::Max(0.f,TrayOpen-Dt*1.43f));
    if(Trail.Aux==1&&SpareLight){
        const float Intensity=1.45f+.75f*FMath::Sin(GetWorld()->GetTimeSeconds()*4.f);
        Tint(SpareLight,AmberLamp*Intensity);
    }
}
