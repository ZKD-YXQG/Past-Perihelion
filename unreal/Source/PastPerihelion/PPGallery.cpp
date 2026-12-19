#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

// The gallery is part of the same tilted assembly. The engine room stays
// accessible after a restart. All dimensions and light positions are in cm.
void APPShip::BuildGallery(){
    auto Pressure=[&](FVector P,FVector Size,bool Floor=false){
        auto* Part=Shape(Cube,P,Size,FLinearColor(.12f,.18f,.23f),true);
        auto* Panel=UMaterialInstanceDynamic::Create(Floor?FloorMaterial.Get():WallMaterial.Get(),this);
        const float Span=Floor?168.f:194.f;
        Panel->SetVectorParameterValue(TEXT("Tile"),FLinearColor(
            FMath::Max(1,FMath::RoundToInt((Floor?Size.X:FMath::Max(Size.X,Size.Y))/Span)),
            FMath::Max(1,FMath::RoundToInt((Floor?Size.Y:Size.Z)/Span)),1,1));
        Part->SetMaterial(0,Panel);
        return Part;
    };
    auto Guard=[&](FVector P,FVector Size){
        auto* Part=Shape(Cube,P,Size,FLinearColor::Black,true);
        Part->SetVisibility(false);Part->SetCastShadow(false);
        return Part;
    };
    auto Shell=[&](const TCHAR* Name){
        auto* Part=MountModel(this,Name);
        if(Part)Part->AttachToComponent(DeckRoot,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        return Part;
    };
    const FLinearColor Cold(.54f,.82f,1.0f),Heat(1.f,.45f,.19f);
    // Trunk from the inner observation chamber.
    Pressure({798,806,-14},{288,852,28},true);
    Pressure({798,810,303},{288,902,36});
    for(int s:{-1,1})Pressure({798.+s*137,800,143},{29,898,321});
    PortDoor=Pressure({798,374,124},{226,31,267});
    Pressure({798,1221,404},{277,36,239});
    for(int y:{508,862,1169})GalleryLights.Add(Lamp({792,double(y),236},y==862?Heat:Cold,2500,513));
    // A 41.9 m long machine hall and two sealed side walls.
    Pressure({-785,1900,-14},{4210,1336,28},true);
    Pressure({-785,1900,535},{4210,1336,33});
    Pressure({-1108,1214,252},{3564,36,540});
    Pressure({1121,1214,252},{405,36,539});
    Pressure({-785,2585,252},{4210,35,539});
    for(int x:{-2908,1338})Pressure({double(x),1900,249},{36,1402,562});
    // Layout keeps a continuous walking lane from Y=1570 to 2040.
    Guard({834,2368,129},{832,262,293});
    Guard({783,2213,89},{203,143,194});
    Guard({-366,1422,64},{311,178,129});
    Guard({-17,1350,105},{155,162,231});
    Guard({-1344,2133,62},{153,109,131});
    Guard({-2159,2312,170},{1229,459,391});
    Guard({-2107,1379,98},{1143,194,248});
    Guard({-2679,1811,88},{159,235,204});
    // The bottom gap admits only the low chassis, even when approached diagonally.
    Pressure({-842,1435,264},{67,422,528});
    Pressure({-842,2284,264},{67,579,528});
    Pressure({-842,1819,418},{67,404,201});
    Rail=Guard({-841,1825,216},{67,397,215});
    Rotor=Shell(TEXT("SiteRotor"));
    if(Rotor)Rotor->SetRelativeLocation({-1555,2301,230});
    Shell(TEXT("SiteWorks"));RailPlate=Shell(TEXT("SiteBulk"));
    if(RailPlate)RailPlate->SetRelativeLocation({-841,1825,109});
    for(int X:{-2660,-1950,-1200,-472,264,1010}){
        GalleryLights.Add(Lamp({double(X),1530,349},Cold,5390,918));
        GalleryLights.Add(Lamp({double(X),2220,365},Heat,5640,944));
    }
    Alarm=Lamp({-512,1850,170},FLinearColor(1,.24f,.07f),2400,558);
    Lamp({671,1989,186},Heat,2800,478);
    Lamp({-2432,1780,244},Cold,3810,608);
    Lamp({-393,1398,241},Cold,1530,408);
    Lamp({-1363,1921,124},Heat,1700,391);
}
void APPShip::RestoreDrive(){
    if(Trail.Drive>=1){
        Inlet=1.f;PortDoor->SetRelativeLocation({798,374,434});PortDoor->SetVisibility(false);
    }
    if(Trail.Drive>=3)ValveIce.Clear();
    if(Trail.Drive>=4){
        Outlet=1.f;Rail->SetRelativeLocation({-841,1825,475});
        if(RailPlate)RailPlate->SetRelativeLocation({-841,1825,368});
    }
}
void APPShip::GalleryTick(float Delta){
    if(Flight)return;
    if(Rotor){
        RotorSpeed=FMath::FInterpTo(RotorSpeed,Trail.Drive==5?363.f:Trail.Drive>=2?9.f:0.f,Delta,1.4f);
        RotorPhase=FMath::Fmod(RotorPhase+RotorSpeed*Delta,360.f);
        Rotor->SetRelativeRotation(FRotator(0,0,RotorPhase));
    }
    if(Trail.Drive>=1&&Inlet<1.f){
        Inlet=FMath::Min(Inlet+Delta*.76f,1.f);
        PortDoor->SetRelativeLocation({798,374,124+310*FMath::SmoothStep(0.f,1.f,Inlet)});
        if(Inlet>=1)PortDoor->SetVisibility(false);
    }
    if(ValveIce.Fired){
        ValveIce.Advance(Delta);
        if(ValveIce.Age>9.f)ValveIce.Clear();
    }
    if(Trail.Drive>=4&&Outlet<1.f){
        Outlet=FMath::Min(Outlet+Delta*.56f,1.f);
        const float Lift=259*FMath::SmoothStep(0.f,1.f,Outlet);
        Rail->SetRelativeLocation({-841,1825,216+Lift});
        if(RailPlate)RailPlate->SetRelativeLocation({-841,1825,109+Lift});
    }
    if(Alarm){
        const auto Now=GetWorld()->GetTimeSeconds();
        Alarm->SetIntensity(Trail.Drive<4?2700+1670*FMath::Sin(Now*5.6):745.f);
    }
    for(int i=0;i<GalleryLights.Num();++i){
        auto* L=GalleryLights[i].Get();
        const float High=i<3?6950.f:17700.f;
        const float Target=High*(bMainPower?1.f:Trail.Drive==4?.88f:Trail.Drive==0?.087f:Trail.Drive==1?.43f:.65f);
        if(FMath::Abs(Target-L->Intensity)>2.f)L->SetIntensity(FMath::FInterpTo(L->Intensity,Target,Delta,5.f));
    }
}
