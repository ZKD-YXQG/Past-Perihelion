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
const FLinearColor Hull(.12f,.18f,.23f), Steel(.29f,.38f,.41f), DeckTint(.16f,.22f,.25f);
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
#if WITH_EDITOR
    // Release the generated materials while the authoring commandlet replaces their graphs.
    if(FParse::Param(FCommandLine::Get(),TEXT("RiftAuthor")))return;
#endif
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> CabinAsset(TEXT("/Game/Prism/M_Stillwater.M_Stillwater"));
    CabinSkin=CabinAsset.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> WatchMat(TEXT("/Game/FirstLight/M_Watch.M_Watch"));WatchLayer=WatchMat.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Plate(TEXT("/Game/FirstLight/M_RiftHull.M_RiftHull"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glaze(TEXT("/Game/FirstLight/M_RiftIce.M_RiftIce"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Powder(TEXT("/Game/FirstLight/M_RiftSnow.M_RiftSnow"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Fluff(TEXT("/Game/FirstLight/M_RiftFX.M_RiftFX"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> AirMat(TEXT("/Game/FirstLight/M_RiftSky.M_RiftSky"));
    HullSkin=Plate.Object;Ice=Glaze.Object;Snowfield=Powder.Object;Puff=Fluff.Object;Atmosphere=AirMat.Object;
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
    Part->SetMobility(EComponentMobility::Movable); Part->SetupAttachment(Fitting?DeckRoot.Get():GetRootComponent());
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
    L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Fitting?DeckRoot.Get():GetRootComponent());L->SetRelativeLocation(P);
    L->SetLightColor(Color); L->SetIntensity(Power*2.3f); L->SetAttenuationRadius(Reach);
    L->SetCastShadows(false);L->RegisterComponent();return L;
}

void APPShip::BeginPlay() {
    Super::BeginPlay();
    Firmament=NewObject<USceneComponent>(this);AddInstanceComponent(Firmament);
    Firmament->SetupAttachment(RootComponent);Firmament->RegisterComponent();
    BuildGiant();BuildSurface();BuildWreck();
    if(bSurveyOnly){
        SetActorTickEnabled(false);
        UE_LOG(LogTemp,Display,TEXT("PRISM_WRECK_SURVEY"));
        return;
    }
    DeckRoot=NewObject<USceneComponent>(this);AddInstanceComponent(DeckRoot);
    DeckRoot->SetupAttachment(RootComponent);DeckRoot->RegisterComponent();
    Fitting=true;
    auto Box=[this](double X,double Y,double Z,double W,double D,double H,FLinearColor C,bool S=false) {
        auto* Part=Shape(Cube,FVector(X,Y,Z),FVector(W,D,H),C,S);
        const bool Floor=C==DeckTint;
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
    Box(330,0,-15,2020,760,30,DeckTint,true); Box(330,0,329,2020,760,18,Hull,true);
    Box(-672,0,154,26,760,340,Hull,true); for(int Side:{-1,1})Box(1330,Side*246,154,26,268,340,Hull,true);
    Box(1330,0,285,26,224,90,Hull,true);
    BuildPassage();
    Box(2,368,154,1364,24,340,Hull,true);
    Box(1123,368,154,434,24,340,Hull,true);
    Box(795,368,291,225,24,65,Hull,true);
    Box(-127,-368,154,1090,24,340,Hull,true);
    // Forward wall has a real observation opening but the invisible collision guard seals it.
    Box(778,-368,40,714,24,80,Hull,true); Box(816,-368,286,793,24,112,Hull,true);
    Box(515,-368,154,192,24,160,Hull,true);Box(1321,-368,112,28,24,224,Hull,true);
    OuterDoor=Box(1221,-370,115,184,26,244,Steel,true);
    // Spalled liner. The outer pressure tube is gone. Only a buckled internal shutter remains.
    for(int j=0;j<8;++j){
        int side=j%2?1:-1;
        auto* Bent=Box(1221+side*(104+j),-349,35+j/2*56,26,49,62,j%3?Steel:Hull);
        Bent->SetRelativeRotation(FRotator(side*(6+2*j),5,0));
    }
    Box(1117,-327,112,7,8,29,Standby);
    OuterDoor->SetRelativeRotation(FRotator(-5.5,0,0));
    Box(1221,-362,294,209,41,86,Hull,true);
    for(int i=0;i<6;i++){
        auto* Rib=Box(1160+23*i,-342,233+i*2,17,13,7,i==0||i==4?Standby:Steel);
        Rib->SetRelativeRotation(FRotator(-13,0,0));
    }
    Lamp(FVector(1200,-225,213),Supply,1400,430);
    Lamp(FVector(660,-192,188),FLinearColor(1,.68f,.29f),2360,458);
    Lamp(FVector(905,26,215),FLinearColor(.73f,.83f,1.),3550,720);
    Lamp(FVector(590,147,219),FLinearColor(.99f,.79f,.60f),3110,490);
    Lamp(FVector(-430,33,104),FLinearColor(.45f,.71f,.94f),2470,580);
    Lamp(FVector(1221,-270,101),FLinearColor(.92f,.47f,.18f),910,313);
    Box(621,309,98,118,59,205,Hull,true);
    for(int side:{-1,1}){
        Box(621+side*60,290,99,7,79,210,Steel,true);
        Box(621+side*56,256,88,9,8,87,Standby);
    }
    PackLight=Box(621,239,211,75,6,4,Standby);
    // The surviving door is an inner shutter. Its racked and missing ribs
    // rise with the motor, while the separate exterior seal bursts outward.
    for(int j=0;j<5;++j){
        auto* Clasp=Box(1144+32*j,-350,50+11*j,17,13,117+j*13,j==1||j==4?Standby:Hull);
        Clasp->SetRelativeRotation(FRotator(j*5-18,0,-3));
        Clasp->AttachToComponent(OuterDoor,FAttachmentTransformRules::KeepWorldTransform);
    }
    for(int i=0;i<6;++i){
        auto* Streak=Box(1174+i*19,-352,160+i*5,7,8,53-i*4,Steel);
        Streak->SetRelativeRotation(FRotator(52-i*4,7,0));
        Streak->AttachToComponent(OuterDoor,FAttachmentTransformRules::KeepWorldTransform);
    }
    auto* Screen=Box(870,-369,155,525,12,150,Steel,true);Screen->SetVisibility(false);
    Box(870,-353,81,530,12,6,Supply);Box(870,-353,231,530,12,6,Supply);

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
    Hatch->SetVisibility(false);Hatch->SetCastShadow(false);
    Box(366,193,126,18,80,96,Hull,true);
    HatchTarget=Box(352,193,128,12,58,56,Standby,true);
    HatchTarget->SetVisibility(false);
    Box(965,220,40,110,96,80,Hull,true);Box(965,220,84,118,101,8,Steel,true);
    Box(965,238,119,104,24,64,Hull,true)->SetVisibility(false);
    BuildColdStore();
    Lamp(FVector(965,155,153),Supply,950,330);
    FaultLight=Lamp(FVector(1171,-525,197),Standby,660,395);
    Box(545,-345,121,92,17,98,Steel);
    Bleed=Box(545,-324,121,68,14,12,Standby);
    Bleed->SetRelativeRotation(FRotator(-44,0,0));
    for(int i=0;i<2;i++)Box(844,-341,44+i*18,632,10,10,i?Steel:Standby);
    for(int i=0;i<9;i++)Box(604+i*64,-333,52,8,15,43,Hull);
    for(int i=0;i<5;i++){
        auto* Splinter=Box(1149+i*34,-341,267,29,15,53+i*6,i%2?Steel:Hull);
        Splinter->SetRelativeRotation(FRotator(-19+i*9,0,0));
    }
    for(int X: {-430,80,555,1050})BusLamps.Add(Lamp(FVector(X,80,245),Standby,1100,740));
    Lamp(FVector(-410,-70,215),FLinearColor(.61f,.70f,.83f),1550,645);
    Lamp(FVector(430,-130,210),FLinearColor(.62f,.71f,.76f),700,520);
    Lamp(FVector(-355,135,158),FLinearColor(.77f,.72f,.62f),2750,910);
    Lamp(FVector(20,-90,235),FLinearColor(1.f,.64f,.30f),3100,880);
    BuildGallery();BuildWard();
    DeckRoot->SetRelativeTransform(DeckFrame());
    Fitting=false;
    BuildMarkers();BuildRescue();BuildSalvage();
    const FQuat ShieldQ=DeckFrame().GetRotation()*FRotator(0,0,-90).Quaternion();
    const FQuat RailQ=DeckFrame().GetRotation()*FRotator(0,90,90).Quaternion();
    ValveIce.Form(*this,TEXT("Coupler"),FTransform(RailQ,Aboard(-826,1825,58)),FVector2D(184,57),24,18,971,true,true);
    Seal.Form(*this,TEXT("Plug"),FTransform(ShieldQ,Aboard(1221,-423,116)),FVector2D(104,123),19,21,730,true,true);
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
    if(bSurveyOnly)return;
    if(Mission>=5 && GateLift<1.f){
        GateLift=FMath::Min(1.f,GateLift+Delta*.73f);
        PassageDrive();
    }
    if(Mission>=6 && BraceLift<1.f){
        BraceLift=FMath::Min(1.f,BraceLift+Delta*.54f);
        PassageDrive();
        if(BraceLift>.83f && Guest)Guest->SetVisibility(true,true);
    }
    UpdateMarkers(Delta);WatchTick(Delta);
    GalleryTick(Delta);UpdateColdStore(Delta);TickSalvage(Delta);
    if(Seal.Fired){
        Seal.Advance(Delta);
        if(Seal.Age>12.f)Seal.Clear();
    }
    if(FaultLight)FaultLight->SetIntensity(bAirlock?395.f:Jam==1?1350.f+880.f*FMath::Sin(GetWorld()->GetTimeSeconds()*9):780.f);
    if(Bleed && Jam==2)ValvePose(1.f);
    if(Jam && !bAirlock){
        OuterLift=FMath::Min(.18f,OuterLift+Delta*.51f);
        OuterDoor->SetRelativeLocation(FVector(1221,-370,115+OuterLift*187));
        OuterDoor->SetRelativeRotation(FRotator(-5.5-OuterLift*17,0,0));
    }
    if(bAirlock && OuterDoor && OuterLift<1.f){
        OuterLift=FMath::Min(1.f,OuterLift+Delta*.85f);
        OuterDoor->SetRelativeLocation(FVector(1221,-370,115+302*OuterLift));
        if(OuterLift>=1.f)OuterDoor->SetVisibility(false,true);
    }
    if(Hatch && (Loop.Stage==ERepairStage::HatchOpen||Loop.Stage==ERepairStage::Safe) && DoorLift<1) {
        DoorLift=FMath::Min(1.f, DoorLift+Delta*.68f);
        DoorTrack(DoorLift);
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
    case ERepairStage::Dark:return PP_WORD("检查 01 号配电台","Check power panel 01");
    case ERepairStage::Powered:return PP_WORD("平衡 07 号门两侧舱压","Equalize hatch 07");
    case ERepairStage::HatchOpen:return PP_WORD("穿过舱门，进入前方观测舱","Enter the observation bay");
    default:return PP_WORD("三人存活 · 通往对方的走廊已塌陷","Three alive   ·   Corridor collapsed");
    }
}
const TCHAR* APPShip::Hint(int32 Id) const {
    if(Id==1)return Loop.Stage==ERepairStage::Dark?PP_WORD("检查备用母线","Check reserve bus"):PP_WORD("配电台：电压稳定","Voltage stable");

    if(Id==2)return Loop.Stage==ERepairStage::Dark?PP_WORD("舱门无电：先接通配电台","Restore hatch power first"):(Loop.Stage==ERepairStage::Powered?PP_WORD("校准舱门","Calibrate hatch"):PP_WORD("通路已打开","Passage open"));
    return TEXT("");
}
void APPShip::Announce(const TCHAR* Text){Message=Text;MessageUntil=GetWorld()->GetTimeSeconds()+3.2f;}
void APPShip::StopUse(){Working=0;Work=0;}
void APPShip::BeginUse(int32 Id){
    StopUse();
    if(Id==2 && Loop.Stage==ERepairStage::Dark){Announce(PP_WORD("联锁未解除：配电台还没有供电。","Safety lock engaged. The panel has no power."));return;}
    if((Id==1&&Loop.Stage==ERepairStage::Dark)||(Id==2&&Loop.Stage==ERepairStage::Powered))Working=Id;
}
void APPShip::UpdateUse(int32 Id,float Delta){
    if(!Working)return;
    if(Working!=Id || (Id==1 && (Trail.Aux!=2 || !PPCold::Live(Trail.Links))) ||
        (Id==2 && (Trail.Aux!=3 || Trail.Pressure!=PPCold::Target))){StopUse();return;}
    Work=FMath::Min(1.f,Work+Delta/(Working==1?1.15f:1.65f));if(Work<1)return;
    const int32 Device=Working;StopUse();
    if(Loop.Apply(Device==1?ERepairAction::Generator:ERepairAction::Hatch)==ERepairResult::Changed){
        if(Device==1)Trail.Aux=3;
        Effects();DressBus();Announce(Device==1?PP_WORD("舰载 AI   /   应急回路已接通。其余两舱维持低温。","Ship AI   /   Reserve circuit live. Two pods remain in stasis."):PP_WORD("气压已平衡。前方通路已打开。","Pressure equalized. The way ahead is clear."));
    }
}
void APPShip::CheckCrossing(const FVector& P){
    const FVector L=ToDeck(P-GetActorLocation());
    if(Firmament)Firmament->SetRelativeLocation(P-GetActorLocation()+FVector(0,0,66));
    if(bAirlock){
        if(!bOutside && L.Y < -565){bOutside=true;
            if(!bSurveyed)Announce(PP_WORD("已出舱。沿撞痕寻找橙灯。蓝色信号来自散落的存储匣。","Outside. Follow the crash scar to the amber light. Blue signals mark lost logs."));
            else if(Mission==1||Mission==2){
                if(MessageUntil<GetWorld()->GetTimeSeconds())Announce(Companion==3?PP_WORD("已出舱。按 E 接入驾驶员的无人机。","Outside. Press E for the pilot's drone."):
                    Companion==2?PP_WORD("已出舱。按 E 接入地质探针。","Outside. Press E for the geological probe."):PP_WORD("已出舱。按 E 接入远程检修机。","Outside. Press E for remote rover control."));
            }}
        if(bOutside && L.Y > -317 && L.Y < 338 && L.X>400 && L.X<1315 && L.Z>30 && L.Z<287){bOutside=false;Announce(PP_WORD("已返回观测舱。","Back in the observation bay."));}
    }
    if(DoorLift>=.87 && L.X>640 && L.X<1300 && FMath::Abs(L.Y)<344 && L.Z>15 && L.Z<305 &&
        Loop.Apply(ERepairAction::Enter)==ERepairResult::Changed){Effects();Announce(PP_WORD("舰载 AI   /   前方外环失压。请在右侧取下生命保障背包。","Ship AI   /   Outer ring depressurized. Take the life support pack on your right."));}
}







void APPShip::CycleAirlock(){
    if(Stage()!=ERepairStage::Safe || bAirlock || Jam!=2)return;
    bAirlock=true;
    Seal.Strike(Aboard(1202,-422,117),FVector(0,-129,0),FVector(.08,-1,.13),315,1540);
    Shock=0;
    Announce(PP_WORD("压差归零。内盾脱扣，先检查脚下的断板。","Pressure equalized. Inner shield released. Check the broken ramp below."));
}

void APPShip::RestoreMain(){
    if(Trail.Drive!=5||!Trail.Shunt||!bSurveyed||bOutside||bMainPower)return;
    bMainPower=true;Effects();
    Announce(PP_WORD("主供电恢复。热交换器仅能再复苏一人。","Main power restored. The exchanger can wake one more person."));
}
