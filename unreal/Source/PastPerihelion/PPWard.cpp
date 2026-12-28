#include "PPShip.h"
#include "VigilCrew.h"
#include "RiftMap.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void APPShip::BuildWard(){
    auto Wall=[this](FVector P,FVector D,bool Floor=false){
        auto* Part=Shape(Cube,P,D,FLinearColor(.133f,.191f,.22f),true);
        auto* Material=UMaterialInstanceDynamic::Create(Floor?FloorMaterial.Get():WallMaterial.Get(),this);
        Material->SetVectorParameterValue(TEXT("Tile"),FLinearColor(FMath::Max(1.,FMath::Max(D.X,D.Y)/188.),
            FMath::Max(1.,(Floor?FMath::Min(D.X,D.Y):D.Z)/183.),1,1));
        Part->SetMaterial(0,Material);return Part;
    };
    auto Mount=[this](const TCHAR* Label,FVector P,double Angle=0.){
        auto* Piece=MountModel(this,Label);
        if(Piece){
            Piece->AttachToComponent(DeckRoot,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            Piece->SetRelativeLocationAndRotation(P,FRotator(0,Angle,0));
        }
        return Piece;
    };
    auto Guard=[this](FVector P,FVector D){
        auto* Part=Shape(Cube,P,D,FLinearColor::Black,true);
        Part->SetVisibility(false);Part->SetCastShadow(false);
    };
    Wall({2147,573,-13},{329,932,26},true);Wall({2147,561,311},{332,925,32});
    for(int x:{1993,2298})Wall({double(x),565,148},{20,907,307});
    WardDoor=Wall({2147,157,131},{280,27,282});
    WardTrim=Mount(TEXT("SiteGate"),{2147,129,1});
    Wall({2865,1974,-15},{2967,2010,30},true);
    Wall({2865,1974,495},{2967,2010,39});
    for(int x:{1398,4338})Wall({double(x),1974,239},{24,2012,484});
    Wall({2865,2955,237},{2954,21,492});
    Wall({1698,980,235},{601,22,479});
    Wall({3315,980,235},{2058,22,479});
    Wall({2147,980,389},{302,23,201});
    Mount(TEXT("SiteWard"),FVector::ZeroVector);
    // Three stations are geometry exports of the actual cassette used by the prologue.
    for(int x:{2300,2830,3360}){
        Mount(TEXT("SiteCradle"),{double(x),2697,3},90);
        Guard({double(x),2697,164},{159,170,321});
        Lamp({double(x),2520,261},FLinearColor(.46f,.73f,.88f),3530,533);
    }
    Mount(TEXT("SiteCleaner"),{1774,2804,0},-88.);
    Guard({1774,2804,43},{101,115,86});
    Heart=Lamp({2830,2579,117},FLinearColor(.98f,.23f,.057f),1100,317);
    BedLight=Mount(TEXT("SiteMedic"),{2827,2511,0});
    Guard({2827,2514,86},{155,96,184});
    for(double X:{1658.,4010.}){
        Mount(TEXT("SiteMedic"),{X,1900,0},X>3000?-90.:90.);
        Guard({X,1900,88},{97,173,176});
    }
    Mount(TEXT("SiteNursery"),{3305,1103,1},180.);
    Sprouts=Mount(TEXT("SiteGrowth"),{3305,1103,1},180.);
    if(Sprouts){
        Sprouts->SetVisibility(false,true);
        auto* Leaf=UMaterialInstanceDynamic::Create(WatchLayer,this);
        Leaf->SetVectorParameterValue(TEXT("Pigment"),FLinearColor(.145f,.361f,.072f));
        Leaf->SetScalarParameterValue(TEXT("Rough"),.518f);Sprouts->SetMaterial(2,Leaf);
    }
    Guard({3305,1102,149},{361,171,298});
    WardLight=Lamp({3305,1234,199},FLinearColor(.517f,1,.47f),0,615);
    for(int y:{440,878})Lamp({2147,double(y),231},FLinearColor(.51f,.717f,.841f),2890,563);
    for(double x:{1738.,2392.,3084.,3894.}){
        auto* L=Lamp({x,1904,383},FLinearColor(.51f,.715f,.864f),10420,803);L->SetCastShadows(x==3084.);
    }
    Lamp({1658,1760,184},FLinearColor(1,.402f,.131f),3614,437);
    Lamp({3877,1834,121},FLinearColor(.216f,.687f,1),4470,539);
}
void APPShip::BuildRescue(){
    using namespace PPField;
    for(int i=Kit;i<Salvage;++i){
        const auto P=Station(i);
        const bool Tube=i>=DriveHead;
        auto* Section=MountModel(this,Tube?TEXT("SiteColdHead"):i>=Mech?TEXT("SiteProbeCase"):TEXT("SiteShearedValve"));
        const double Angle=(i*137%34)-13.;
        if(Section)Section->SetRelativeLocationAndRotation(P+FVector(0.,0.,-7.*(i%3)),FRotator(i%2?7.:-4.,Angle,i%2?-7.:12.));
        auto* Guard=Shape(Cube,P+FVector(0,0,101),{Tube?224.:180.,Tube?143.:117.,232},FLinearColor::Black,true);
        Guard->SetVisibility(false);Guard->SetCastShadow(false);
        auto* GuideLamp=Shape(Cube,P+FVector(0,0,Tube?146:i>=Mech?148:139),{14,9,10},FLinearColor::White);
        auto* Em=UMaterialInstanceDynamic::Create(Glow,this);
        Em->SetVectorParameterValue(TEXT("Color"),FLinearColor(9.f,1.638f,.167f));
        GuideLamp->SetMaterial(0,Em);ThermalNodes.Add(GuideLamp);
    }
    TaskLamp=Lamp(Station(Kit),FLinearColor(1,.38f,.136f),0.f,953);
    // The final allocation powers the antenna recovered in Chapter 1.
    RelayLight=Lamp(Station(Uplink)+FVector(20,-27,119),FLinearColor(.072f,.574f,1.f),0.f,761);
}
int APPShip::FieldSite()const{
    using namespace PPField;
    if(Mission==10)return Kit;
    if(Mission==11)return Feed;
    if(Mission==12)return Valve;
    if(Mission==13)return Mech+Companion-1;
    if(Mission==14||Mission==15)return DriveHead+Companion-1;
    return INDEX_NONE;
}
FVector APPShip::Rendezvous()const{
    if(Mission==9)return Deck({1658,1900,137});
    if(Mission==12)return Station(PPField::Feed)+FVector(0,0,103);
    if(Mission==14)return Station(PPField::Mech+Companion-1)+FVector(0,0,118);
    return Deck({2830,2511,131});
}
FVector APPShip::OperateAt()const{
    if(Mission==9)return Deck({1770,1900,97});
    // The player approaches each field valve from the +Y side. Use the
    // unobstructed shoulder of the valve rather than driving through the hub.
    int i=Mission==12?PPField::Feed:PPField::Mech+Companion-1;
    return Station(i)+FVector(0,132,100);
}
bool APPShip::CanWork()const{return Partner && Partner->IsWorking;}
bool APPShip::PairReady(double Range)const{
    const auto* Player=UGameplayStatics::GetPlayerCharacter(this,0);
    return Partner && Player && !Partner->Stationed && FVector::Dist(Partner->GetActorLocation(),Player->GetActorLocation())<=Range;
}
void APPShip::WatchTick(float Delta){
    if(Flight)return;
    const float Time=GetWorld()->GetTimeSeconds();
    const int Current=FieldSite();
    for(int i=0;i<ThermalNodes.Num();i++){
        auto* Bulb=ThermalNodes[i].Get();
        Bulb->SetVisibility(Current==i+PPField::Kit && FMath::Frac(Time*.844f)<.66f);
    }
    if(TaskLamp){
        TaskLamp->SetIntensity(Current<0?0.f:7110.f+2000.f*FMath::Sin(5*Time));
        if(Current>=0)TaskLamp->SetRelativeLocation(Station(Current)+FVector(0,156,213));
    }
    if(Heart){
        const bool Warm=Mission>=17;Heart->SetLightColor(Warm?FLinearColor(.149f,.862f,.614f):FLinearColor(.983f,.24f,.034f));
        Heart->SetIntensity((Warm?2630:3630)*(.37f+.63f*FMath::Square(FMath::Sin(Time*(Warm?1.86f:3.47f)))));
    }
    if(Sprouts)Sprouts->SetVisibility(Allocation==1);
    if(RelayLight)RelayLight->SetIntensity(Allocation==2?6200.f+1710.f*FMath::Sin(Time*2.4f):0.f);
    if(WardLight)WardLight->SetIntensity(Allocation==1?8660.f:0.f);
    if(!Partner||Mission<6)return;
    if(Mission>=7&&WardLift<1.f){
        WardLift=FMath::Min(1.f,WardLift+Delta*.59f);
        WardDoor->SetRelativeLocation({2147,157,131+282*FMath::SmoothStep(0.f,1.f,WardLift)});
    }
    auto* Player=Cast<APPPilot>(UGameplayStatics::GetPlayerCharacter(this,0));
    if(BraceLift>.83f&&Player)Partner->Escort(Player,Delta);
    if(Mission==14){
        if(CanWork()&&FieldJob<8.f){
            FieldJob=FMath::Min(8.f,FieldJob+Delta);
            if(FieldJob>=8.f && Player){
                Report(Companion==3?PP_WORD("驾驶员   /   锁定回收索。探头旁那块红色盖板可以打开了。","Pilot   /   Recovery line locked. You can open the red cover next to the probe."):
                    Companion==2?PP_WORD("地质学家   /   裂隙下有温水。别凿那层盐壳，沿钻杆放下探头。","Geologist   /   Warm water below. Leave the salt crust intact. Lower the probe along the shaft."):
                    PP_WORD("机械师   /   我短接了加热器。到红灯那儿，用你的探针读一下水温。","Mechanic   /   Heater bypassed. Take your probe to the red light. Get me a water temperature."));
                Player->AutoSave();
            }
        }
        if(Companion!=2&&FieldJob>0){
            const bool Air=Companion==3;
            if(!SurveyDevice){
                SurveyDevice=MountModel(this,Air?TEXT("Skiff"):TEXT("RollingTub"));
                if(!Air&&SurveyDevice)for(int j=0;j<6;j++)SurveyWheels.Add(MountModel(this,j<3?TEXT("WheelL"):TEXT("WheelR")));
            }
            // Trapezoidal speed profile. Position and wheel phase depend only
            // on the saved work clock, even on a mid-operation reload.
            const double U=FMath::Clamp((FieldJob-.64)/7.,0.,1.);
            const double Ramp=.14;
            const double Phase=U<Ramp?U*U/(2.*Ramp*(1.-Ramp)):U>1.-Ramp?1.-FMath::Square(1.-U)/(2.*Ramp*(1.-Ramp)):(U-.5*Ramp)/(1.-Ramp);
            const FVector Start=OperateAt()+FVector(Air?148.:-182.,0,-45);
            const FVector End=Station(Current)+FVector(131,147,0);
            const FVector Ahead=(End-Start).GetSafeNormal2D();
            const FVector Right(-Ahead.Y,Ahead.X,0.);
            auto P=FMath::Lerp(Start,End,Phase);
            const double Yaw=Ahead.Rotation().Yaw;
            if(Air){
                P.Z=Height(P.X,P.Y)+169+1048*FMath::Sin(Phase*UE_DOUBLE_PI)+7*FMath::Sin(Time*3);
                if(SurveyDevice)SurveyDevice->SetRelativeLocationAndRotation(P,FRotator(0,Yaw,0));
            }else if(SurveyDevice&&SurveyWheels.Num()==6){
                const double Roll=-FMath::RadiansToDegrees(Phase*FVector::Dist2D(Start,End)/12.18);
                double Contact[6]={},Sum=0.;
                for(int j=0;j<6;j++){
                    FVector Hub=P+Ahead*(27.*(j%3-1))+Right*(j<3?-29.:29.);
                    Contact[j]=Height(Hub.X,Hub.Y);
                    Sum+=Contact[j];
                    Hub.Z=Contact[j]+12.18;
                    if(SurveyWheels[j])SurveyWheels[j]->SetRelativeLocationAndRotation(Hub,FRotator(Roll,Yaw,0));
                }
                P.Z=Sum/6.+32.18;
                const double Slope=FMath::RadiansToDegrees(FMath::Atan2(Contact[2]+Contact[5]-Contact[0]-Contact[3],108.));
                const double Bank=FMath::RadiansToDegrees(FMath::Atan2(Contact[1]-Contact[4],58.));
                SurveyDevice->SetRelativeLocationAndRotation(P,FRotator(Slope,Yaw,Bank));
            }
        }
    }else if(SurveyDevice){
        for(auto& Hub:SurveyWheels)if(Hub)Hub->DestroyComponent();
        SurveyWheels.Reset();SurveyDevice->DestroyComponent();SurveyDevice=nullptr;
    }
}
