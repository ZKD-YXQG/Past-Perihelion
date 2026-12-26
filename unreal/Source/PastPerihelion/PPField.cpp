#include "PPShip.h"
#include "RiftMap.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

int32 APPShip::Landmark()const{
    if(Mission>=7)return FieldSite();
    if(!Trail.Uplink)return PPField::Uplink;
    if(!bSurveyed)return PPField::Recorder;
    if(Trail.Carrier<4)return PPField::Salvage;
    if(!Trail.Cell)return PPField::Transformer;
    if(!Trail.Shunt)return PPField::Refuge;
    if(Mission==1 || Mission==2)return PPField::WestPump+2*(Companion-1)+Mission-1;
    if(Mission==3 && !Trail.Mast)return PPField::Mast;
    if(Mission==3 && !Trail.Cache)return PPField::Cache;
    return INDEX_NONE;
}

void APPShip::BuildMarkers(){
    Pack=MountModel(this,TEXT("SitePack"));
    if(Pack)Pack->SetRelativeTransform(FTransform(DeckFrame().GetRotation(),Deck({621,296,0})));
    const TCHAR* Names[]={TEXT("SiteDownlink"),nullptr,TEXT("SiteColdStack"),TEXT("SiteDropSection"),TEXT("SiteCache"),TEXT("SiteFallenMast"),
        TEXT("SiteShearedValve"),TEXT("SiteShearedValve"),TEXT("SiteRocks"),TEXT("SiteRocks"),TEXT("SiteSpar"),TEXT("SiteSpar"),
        TEXT("SiteJournal"),TEXT("SiteJournal"),TEXT("SiteJournal"),TEXT("SiteJournal")};
    const double Alt[]={108,94,154,187,365,213,151,161,161,157,108,113,122,128,121,123};
    const double Turn[]={68,0,-42,0,18,-9,20,-40,0,110,53,-40,31,83,-59,-23};
    const double Width[]={175,0,231,128,176,167,178,184,182,188,83,83,66,66,66,66};
    static_assert(UE_ARRAY_COUNT(Names)==PPField::Kit && UE_ARRAY_COUNT(Alt)==PPField::Kit &&
        UE_ARRAY_COUNT(Width)==PPField::Kit && UE_ARRAY_COUNT(Turn)==PPField::Kit);
    auto Guard=[&](FVector P,FVector Size,double Yaw){
        auto* Wall=Shape(Cube,P,Size,FLinearColor::Black,true);
        Wall->SetVisibility(false);Wall->SetCastShadow(false);Wall->SetRelativeRotation(FRotator(0,Yaw,0));
    };
    for(int i=0;i<PPField::Kit;i++){
        FVector P=Station(i);
        const FRotator R(i==PPField::Cache?-19.:0.,Turn[i],i==PPField::Cache?9.:0.);
        if(i==PPField::Cache)P.Z-=36.;
        if(Names[i]){
            auto* Model=MountModel(this,Names[i]);
            if(Model)Model->SetRelativeLocationAndRotation(P,R);
            const double HeightCm=i>=PPField::LogA?100:i==PPField::High||i==PPField::Low?67:157;
            if(i!=PPField::Refuge)Guard(P+FVector(0,0,HeightCm*.5-14),{Width[i],Width[i]*.65,HeightCm+28},Turn[i]);
        }
        if(i==PPField::Refuge){
            for(int s:{-1,1})Guard(P+FVector(290*s,44,103),{48,403,248},-6.);
            Guard(P+FVector(0,238,101),{494,87,236},0.);
            for(int s:{-1,1})Guard(P+FVector(219*s,267,122),{201,82,301},0);
            Guard(P+FVector(0,42,319),{475,398,32},0);
            HeatLamp=Lamp(P+FVector(7,83,198),FLinearColor(1,.43f,.112f),8200,629);
        }
        FVector Top=P+FVector(0,0,Alt[i]);
        if(i==PPField::Refuge)Top+=FVector(34,158,0);
        if(i==PPField::Mast)Top+=R.RotateVector(FVector(72,-37,0));
        if(i==PPField::Cache)Top+=R.RotateVector(FVector(111,112,0));
        if(i==PPField::Transformer)Top+=R.RotateVector(FVector(57,-7,0));
        if(i>=PPField::LogA)Top+=R.RotateVector(FVector(25,42,0));
        if(i==PPField::Uplink)Top+=R.RotateVector(FVector(-12,-61,10));
        auto* Cap=Shape(Cube,Top,FVector(12,12,9),FLinearColor::White);
        auto* Glass=UMaterialInstanceDynamic::Create(Glow,this);
        Glass->SetVectorParameterValue(TEXT("Color"),i>=PPField::LogA?FLinearColor(.13f,3.65f,4.2f):FLinearColor(9,.75,.08f));
        Cap->SetMaterial(0,Glass);Beacons.Add(Cap);
    }
    // A warm search light makes the torn lip readable from the ice.
    Lamp(FVector(1291,-846,447),FLinearColor(.45f,.86f,1),16300,1110);
    Lamp(FVector(949,-663,234),FLinearColor(1,.32f,.08f),4470,500);
}
void APPShip::UpdateMarkers(float Delta){
    if(Flight)return;
    int Goal=Landmark();
    float Now=GetWorld()->GetTimeSeconds();
    if(HeatLamp)HeatLamp->SetIntensity(5780+670*FMath::Sin(Now*2.7));
    for(int i=0;i<Beacons.Num();i++){
        auto* Cap=Beacons[i].Get();
        bool Journal=i>=PPField::LogA && !(Trail.Records&(1<<(i-PPField::LogA)));
        bool Lit=Goal==i || Journal || (i==PPField::Uplink&&Allocation==2);
        const double Phase=FMath::Fmod(double(Now)+.23*i,1.88);
        Lit=Lit && ((Phase<.36) || (i==Goal && Phase>.52 && Phase<.78));
        if(Lit!=Cap->IsVisible())Cap->SetVisibility(Lit);
    }
    if(PackLight)PackLight->SetVisibility(!Trail.Suit);
    if(Pack)Pack->SetVisibility(!Trail.Suit);
    const float TargetStorm=Mission==12?.71f:Mission==13||Mission==14?.44f:bSurveyed && !bMainPower ? (Trail.Shunt?.56f:1.f) : Mission>0&&Mission<=3?.36f:.0f;
    Tempest=FMath::FInterpTo(Tempest,TargetStorm,Delta,.105f);
}
