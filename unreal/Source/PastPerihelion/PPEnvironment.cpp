#include "PPShip.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/LightComponentBase.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace {
const FLinearColor Hull(.12f,.18f,.23f), Steel(.29f,.38f,.41f), Deck(.16f,.22f,.25f);
const FLinearColor Standby(.95f,.21f,.038f), Supply(.28f,.83f,.96f), Go(.18f,1.f,.57f);
}

APPShip::APPShip() {
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("HullRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> WallAsset(TEXT("/Game/FirstLight/MF_Hull.MF_Hull"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> FloorAsset(TEXT("/Game/FirstLight/MF_Deck.MF_Deck"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> RockAsset(TEXT("/Game/FirstLight/M_Basalt.M_Basalt"));
    WallMaterial=WallAsset.Object;FloorMaterial=FloorAsset.Object;RockMaterial=RockAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> AlloyAsset(TEXT("/Game/FirstLight/MF_Alloy.MF_Alloy")); Alloy=AlloyAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SnowAsset(TEXT("/Game/FirstLight/MF_Glacier.MF_Glacier")); Snow=SnowAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowAsset(TEXT("/Game/FirstLight/MF_Glow.MF_Glow")); Glow=GlowAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SkyAsset(TEXT("/Game/FirstLight/MF_Sky.MF_Sky")); Sky=SkyAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GiantAsset(TEXT("/Game/FirstLight/M_Jovian.M_Jovian"));
    Jovian=GiantAsset.Object;
    Cube=Box.Object; Sphere=Ball.Object; Surface=Mat.Object;
}

void APPShip::Tint(UStaticMeshComponent* Part,FLinearColor Color) {
    if(!Part || !Surface) return;
    auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
    if(!Mat){Mat=UMaterialInstanceDynamic::Create(Surface,this);Part->SetMaterial(0,Mat);}
    if(Mat) Mat->SetVectorParameterValue(TEXT("Color"),Color);
}

UStaticMeshComponent* APPShip::Shape(UStaticMesh* Mesh,FVector P,FVector D,FLinearColor Color,bool Solid) {
    auto* Part=NewObject<UStaticMeshComponent>(this); AddInstanceComponent(Part);
    Part->SetMobility(EComponentMobility::Movable); Part->SetupAttachment(RootComponent);
    Part->SetStaticMesh(Mesh); Part->SetRelativeLocation(P); Part->SetRelativeScale3D(D/100.);
    Part->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    if(Solid) Part->SetCollisionResponseToAllChannels(ECR_Block);
    Part->SetGenerateOverlapEvents(false); Part->SetCastShadow(Solid);
    if(Color==Steel||Color==Hull||Color==Standby||Color==Supply){
        const bool Lit=Color==Standby||Color==Supply;
        auto* M=UMaterialInstanceDynamic::Create(Lit?Glow.Get():Alloy.Get(),this);
        M->SetVectorParameterValue(TEXT("Color"),Lit?Color*2.1f:Color*5.6f);
        Part->SetMaterial(0,M);
    }else Tint(Part,Color); Part->RegisterComponent(); return Part;
}

UPointLightComponent* APPShip::Lamp(FVector P,FLinearColor Color,float Power,float Reach) {
    auto* L=NewObject<UPointLightComponent>(this);AddInstanceComponent(L);
    L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetRelativeLocation(P);
    L->SetLightColor(Color); L->SetIntensity(Power*2.3f); L->SetAttenuationRadius(Reach);
    L->SetCastShadows(false);L->RegisterComponent();return L;
}

void APPShip::BeginPlay() {
    Super::BeginPlay();
    auto Box=[this](double X,double Y,double Z,double W,double D,double H,FLinearColor C,bool S=false) {
        auto* Part=Shape(Cube,FVector(X,Y,Z),FVector(W,D,H),C,S);
        const bool Floor=C==Deck;
        if(Floor || ((C==Hull || C==Steel) && S && H>=155 && FMath::Max(W,D)>120)){
            auto* Base=Floor?FloorMaterial.Get():WallMaterial.Get();
            if(Base){
                const double Size=Floor?134.:206.;
                auto* Tile=UMaterialInstanceDynamic::Create(Base,this);
                const double Width=FMath::Max(W,D);
                const double Height=Floor?D:H;
                Tile->SetVectorParameterValue(TEXT("Tile"),FLinearColor(FMath::Max(1,FMath::RoundToInt(Width/Size)),FMath::Max(1,FMath::RoundToInt(Height/Size)),1,1));
                Part->SetMaterial(0,Tile);
            }
        }
        return Part;
    };
    // Two sealed compartments. Only the hydraulic hatch breaks the centre partition.
    Box(330,0,-15,2020,760,30,Deck,true); Box(330,0,329,2020,760,18,Hull,true);
    Box(-672,0,154,26,760,340,Hull,true); Box(1330,0,154,26,760,340,Hull,true);
    Box(330,368,154,2020,24,340,Hull,true);
    Box(-127,-368,154,1090,24,340,Hull,true);
    // Forward wall has a real observation opening but the invisible collision guard seals it.
    Box(778,-368,40,714,24,80,Hull,true); Box(875,-368,286,908,24,112,Hull,true);
    Box(515,-368,154,192,24,160,Hull,true);Box(1321,-368,112,28,24,224,Hull,true);
    OuterDoor=Box(1221,-370,115,174,20,230,Steel,true);
    for(int X:{1142,1302})Box(X,-350,115,9,10,230,Supply);
    Box(1221,-349,239,178,14,8,Supply);
    Lamp(FVector(1200,-225,213),Supply,770,314);
    auto* Screen=Box(870,-369,155,525,12,150,Steel,true);Screen->SetVisibility(false);
    Box(870,-353,81,530,12,6,Supply);Box(870,-353,231,530,12,6,Supply);
    // View out of the second compartment: tidally lit planet, small moon, starfield.
    Firmament=NewObject<USceneComponent>(this);AddInstanceComponent(Firmament);
    Firmament->SetupAttachment(RootComponent);Firmament->RegisterComponent();
    BuildGiant();BuildSurface();BuildWreck();
    // Repeating ship frames, deck inlays and utility conduit bring physical scale.
    for(int X=-560;X<1310;X+=240){
        Box(X,346,155,15,17,317,Steel); if(X<400)Box(X,-346,155,15,17,317,Steel);
        Box(X,0,312,15,704,12,Steel);Box(X,0,1,3,685,1,Hull);
    }
    Box(322,338,235,1960,6,7,Steel);Box(322,338,250,1960,6,5,Steel);
    for(int X=-485;X<1240;X+=245){
        Strips.Add(Box(X,315,27,105,6,5,Standby));Box(X,322,26,118,12,13,Hull);
        Strips.Add(Box(X,-316,27,105,6,5,Standby));
    }
    BuildPods();
    for(int X=-525;X<1250;X+=240){
        for(int Side:{-1,1}){
            Box(X,Side*195,307,187,31,12,Hull);
            Box(X,Side*195,300,168,13,2,Supply);
            for(int Z:{277,289})Box(X,Side*321,Z,240,6,7,Steel);
            auto* Brace=Box(X-35,Side*309,276,16,19,101,Steel);
            Brace->SetRelativeRotation(FRotator(0,0,-Side*45));
            Box(X,Side*151,1,228,5,1,Hull);
            for(int Mark=0;Mark<5;Mark++)Box(X+Mark*14,Side*157,1.1,7,5,1,Standby);
        }
    }
    for(int J=0;J<2;J++){
        const int Side=J?1:-1;
        Box(357,Side*143,129,17,15,254,Hull);
        Box(347,Side*143,152,3,6,143,Standby);
        for(int Z=28;Z<247;Z+=41)Box(344,Side*145,Z,7,20,5,Steel);
    }
    Box(363,0,262,29,301,16,Hull);
    Box(345,0,263,6,124,5,Supply);
    Lamp(FVector(-60,27,265),FLinearColor(.56f,.74f,1),2050,543)->SetCastShadows(true);
    for(int i=0;i<3;i++) Box(-340+i*183,292,113,122,132,226,Hull,true)->SetVisibility(false);
    Lamp(FVector(-113,145,198),Supply,3800,475);
    // Canopy and control console on the left when facing the hatch.
    Box(-40,-263,48,150,91,96,Steel,true);Box(-40,-260,101,154,95,10,Hull,true);
    GeneratorTarget=Box(-40,-255,124,86,56,38,Standby,true);
    GeneratorTarget->SetVisibility(false);
    for(int i=0;i<4;i++)Box(-92+i*29,-212,86,17,7,8,i%2==0?Standby:Hull);
    for(int j=0;j<3;j++)Box(-98+j*49,-306,140,14,20,73,Steel);
    Lamp(FVector(-40,-163,189),Standby,3500,475);
    // Door jambs, a sliding leaf and separate service pad next to the opening.
    Box(400,-250,154,34,242,328,Hull,true); Box(400,250,154,34,242,328,Hull,true);
    Box(400,0,292,34,264,64,Steel,true);
    Box(378,-133,129,20,12,258,Steel,true);Box(378,133,129,20,12,258,Steel,true);
    Hatch=Box(404,0,130,25,260,260,Steel,true);
    Box(366,193,126,18,80,96,Hull,true);
    HatchTarget=Box(352,193,128,12,58,56,Standby,true);
    HatchTarget->SetVisibility(false);
    Box(965,220,40,110,96,80,Hull,true);Box(965,220,84,118,101,8,Steel,true);
    Box(965,238,119,104,24,64,Hull,true);
    for(int i=0;i<7;i++)Box(926+13*i,224,120,8,5,20+i*3,Supply);
    Box(965,222,95,86,4,4,Standby);
    Lamp(FVector(965,155,153),Supply,950,330);
    Lamp(FVector(1221,-605,205),Supply,980,390);
    for(int X: {-430,80,555,1050})BusLamps.Add(Lamp(FVector(X,80,245),Standby,1100,740));
    Lamp(FVector(-410,-70,215),FLinearColor(.61f,.70f,.83f),1550,645);
    Lamp(FVector(430,-130,210),FLinearColor(.62f,.71f,.76f),700,520);
    Lamp(FVector(-355,135,158),FLinearColor(.77f,.72f,.62f),2750,910);
    Lamp(FVector(20,-90,235),FLinearColor(1.f,.64f,.30f),3100,880);
    Effects();
    UE_LOG(LogTemp,Display,TEXT("PP_SLICE_READY: First Light scene built. Entry phase=Dark."));
}

void APPShip::Effects() {
    const bool On=Loop.Stage!=ERepairStage::Dark;
    const bool Open=Loop.Stage==ERepairStage::HatchOpen || Loop.Stage==ERepairStage::Safe;
    for(auto& L:BusLamps) {L->SetLightColor(On?FLinearColor(.64f,.83f,1.f):Standby);L->SetIntensity(bMainPower?10300.f:On?5800.f:2200.f);}
    for(auto& S:Strips) Tint(S,On?Supply:Standby);
    Tint(GeneratorTarget,On?Go:Standby);Tint(HatchTarget,Open?Go:(On?Supply:Standby));
}
void APPShip::Tick(float Delta) {
    Super::Tick(Delta);
    if(bAirlock && OuterDoor && OuterLift<1.f){
        OuterLift=FMath::Min(1.f,OuterLift+Delta*.85f);
        OuterDoor->SetRelativeLocation(FVector(1221,-370,115+245*FMath::SmoothStep(0.f,1.f,OuterLift)));
        if(OuterLift>=1.f)OuterDoor->SetVisibility(false);
    }
    if(Hatch && (Loop.Stage==ERepairStage::HatchOpen||Loop.Stage==ERepairStage::Safe) && DoorLift<1) {
        DoorLift=FMath::Min(1.f, DoorLift+Delta*.68f);
        Hatch->SetRelativeLocation(FVector(404,0,130+275*FMath::SmoothStep(0.f,1.f,DoorLift)));
    }
}

int32 APPShip::Target(const FVector& Eye,const FVector& Aim) const {
    // A close aim inside a forgiving cone still requires a clear line to the actual device.
    int32 Best=0; double BestDot=.923;
    for(int32 Id=1;Id<=2;Id++){
        UStaticMeshComponent* Part=Id==1?GeneratorTarget.Get():HatchTarget.Get(); if(!Part) continue;
        const FVector V=Part->GetComponentLocation()-Eye;const double Dist=V.Size();
        if(Dist>285 || Dist<1)continue;
        const double Dot=FVector::DotProduct(Aim,V/Dist);if(Dot<BestDot)continue;
        FHitResult Hit; FCollisionQueryParams Params(SCENE_QUERY_STAT(PPConsoleSight),false);
        if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,Part->GetComponentLocation(),ECC_Visibility,Params) && Hit.GetComponent()!=Part)continue;
        BestDot=Dot;Best=Id;
    }
    return Best;
}
const TCHAR* APPShip::Objective() const {
    switch(Loop.Stage){
    case ERepairStage::Dark:return TEXT("恢复供电：找到左侧 01 号配电台");
    case ERepairStage::Powered:return TEXT("应急电源已接通 · 校准右侧门控");
    case ERepairStage::HatchOpen:return TEXT("穿过舱门，进入前方观测舱");
    default:return TEXT("三人存活 · 通往对方的走廊已塌陷");
    }
}
const TCHAR* APPShip::Hint(int32 Id) const {
    if(Id==1)return Loop.Stage==ERepairStage::Dark?TEXT("接通应急回路"):TEXT("配电台：电压稳定");

    if(Id==2)return Loop.Stage==ERepairStage::Dark?TEXT("舱门无电：先接通配电台"):(Loop.Stage==ERepairStage::Powered?TEXT("校准舱门"):TEXT("通路已打开"));
    return TEXT("");
}
void APPShip::Announce(const TCHAR* Text){Message=Text;MessageUntil=GetWorld()->GetTimeSeconds()+3.2f;}
void APPShip::StopUse(){Working=0;Work=0;}
void APPShip::BeginUse(int32 Id){
    StopUse();
    if(Id==2 && Loop.Stage==ERepairStage::Dark){Announce(TEXT("联锁未解除：配电台还没有供电。"));return;}
    if((Id==1&&Loop.Stage==ERepairStage::Dark)||(Id==2&&Loop.Stage==ERepairStage::Powered))Working=Id;
}
void APPShip::UpdateUse(int32 Id,float Delta){
    if(!Working)return;if(Working!=Id){StopUse();return;}
    Work=FMath::Min(1.f,Work+Delta/(Working==1?1.15f:1.65f));if(Work<1)return;
    const int32 Device=Working;StopUse();
    if(Loop.Apply(Device==1?ERepairAction::Generator:ERepairAction::Hatch)==ERepairResult::Changed){
        Effects();Announce(Device==1?TEXT("舰载 AI   /   应急回路已接通。其余两舱维持低温。"):TEXT("气压已平衡。前方通路已打开。"));
    }
}
void APPShip::CheckCrossing(const FVector& P){
    const FVector L=P-GetActorLocation();
    if(Firmament)Firmament->SetRelativeLocation(L+FVector(0,0,66));
    if(bAirlock){
        if(!bOutside && L.Y < -808){bOutside=true;Announce(TEXT("已出舱。沿冰面上的撞痕寻找橙色信标。"));}
        if(bOutside && L.Y > -320 && L.Y < 332 && L.X>400 && L.X<1315){bOutside=false;Announce(TEXT("已返回观测舱。"));}
    }
    if(DoorLift>=.87 && L.X>640 && L.X<1300 && FMath::Abs(L.Y)<344 && L.Z>15 && L.Z<305 &&
        Loop.Apply(ERepairAction::Enter)==ERepairResult::Changed){Effects();Announce(TEXT("舰载 AI   /   出舱回收记录器中的主电源密钥。"));}
}







void APPShip::CycleAirlock(){
    if(Stage()!=ERepairStage::Safe || bAirlock)return;
    bAirlock=true;
    Announce(TEXT("压差归零。外门开启，返舱时认准蓝灯。"));
}

void APPShip::RestoreMain(){
    if(!bSurveyed||bOutside||bMainPower)return;
    bMainPower=true;Effects();
    Announce(TEXT("主供电恢复。热交换器仅能再复苏一人。"));
}
