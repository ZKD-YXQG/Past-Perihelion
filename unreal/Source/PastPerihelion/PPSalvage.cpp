#include "PPShip.h"
#include "RiftMap.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

FTransform APPShip::TubeFrame(){
    return FTransform(PPField::TubeRotation(),Station(PPField::Salvage)+FVector(0,0,9));
}

void APPShip::BuildSalvage(){
    const auto Frame=TubeFrame();
    const auto Q=Frame.GetRotation();
    auto Guard=[&](FVector Local,FVector Size){
        auto* Part=Shape(Cube,Frame.TransformPosition(Local),Size,FLinearColor::Black,true);
        Part->SetRelativeRotation(Q);Part->SetVisibility(false);Part->SetCastShadow(false);
        return Part;
    };
    auto Mount=[&](const TCHAR* File,FVector Local){
        auto* Piece=MountModel(this,File);
        if(Piece)Piece->SetRelativeLocationAndRotation(Frame.TransformPosition(Local),Q);
        return Piece;
    };
    Mount(TEXT("SiteSevered"),FVector::ZeroVector);
    Mount(TEXT("SiteSeveredBanks"),FVector::ZeroVector);
    SalvageLift=Mount(TEXT("SiteShearedLift"),{0,97,173});
    CarrierCase=Mount(TEXT("SiteColdCarrier"),{0,-827,83});
    Guard({0,-4,-13},{449,2026,28});
    Guard({0,-10,328},{475,2023,68});
    Guard({0,-982,134},{444,61,346});
    Guard({0,-828,42},{146,89,86});
    Guard({-145,-263,50},{85,127,102});
    for(int Side:{-1,1}){
        Guard({211.*Side,0,140},{89,2020,380});
        Guard({158.*Side,95,147},{95,96,325});
        auto* Bulb=Shape(Cube,AtTube({146.*Side,167,83}),{10,5,10},{.28f,.83f,.96f});
        Bulb->SetRelativeRotation(Q);SurveyPins.Add(Bulb);
    }
    Guard({0,87,288},{226,100,74});
    LiftBlock=Guard({0,98,173},{224,52,146});
    TubeMarker=Shape(Cube,AtTube({0,1036,291}),{125,6,3},{.95f,.21f,.038f});
    TubeMarker->SetRelativeRotation(Q);
    TubePower=Lamp(AtTube({-66,314,189}),FLinearColor(.98f,.46f,.169f),2700,529);
    Lamp(AtTube({11,-628,195}),FLinearColor(.46f,.91f,1.f),3470,619);
    Lamp(AtTube({12,974,297}),FLinearColor(.38f,.82f,1.f),4040,867);
    // The ice grips the upper rail. Keep the lower service aperture clear.
    FrostLock.Form(*this,TEXT("Track"),FTransform(Q*FRotator(0,0,-90).Quaternion(),GetActorLocation()+AtTube({0,151,189})),
        FVector2D(104,52),14,17,7107,true,false);
}

void APPShip::SetLift(float Value){
    LiftTravel=Value;
    const float Opening=FMath::SmoothStep(.08f,.98f,Value);
    const FVector Centre=AtTube({0,97,173.+135.*Opening});
    if(SalvageLift)SalvageLift->SetRelativeLocation(Centre);
    if(LiftBlock)LiftBlock->SetRelativeLocation(Centre);
}

void APPShip::RestoreSalvage(){
    if(Trail.Carrier>=3){FrostLock.Clear();SetLift(1.f);}
    if(CarrierCase)CarrierCase->SetVisibility(Trail.Carrier<4);
}

void APPShip::TickSalvage(float Dt){
    if(Flight || !TubeMarker)return;
    if(FrostLock.Fired){
        FrostLock.Advance(Dt);
        if(FrostLock.Age>8.f)FrostLock.Clear();
    }
    if(Trail.Carrier>=3&&LiftTravel<1.f)SetLift(FMath::Min(1.f,LiftTravel+Dt*.53f));
    if(CarrierCase && Trail.Carrier<4){
        const float Pull=FMath::SmoothStep(.15f,1.f,PickupTime);
        CarrierCase->SetRelativeLocationAndRotation(AtTube({0,-827.+Pull*97,83.+Pull*27}),
            PPField::TubeRotation()*FRotator(0,8.*Pull,-11.*Pull).Quaternion());
    }
    const bool Lit=bSurveyed&&Trail.Carrier<4;
    const float Beat=FMath::Frac(GetWorld()->GetTimeSeconds()*.76f);
    TubeMarker->SetVisibility(Lit && (Beat<.38f || (Beat>.56f&&Beat<.67f)));
    for(int i=0;i<SurveyPins.Num();i++){
        const bool Tick=Trail.Carrier==(i?1:0)||(Trail.Carrier==2&&!i);
        SurveyPins[i]->SetVisibility(Lit && Trail.Carrier<3 && (!Tick||Beat<.64f));
    }
    TubePower->SetIntensity(Trail.Carrier>=3?8300:5910+1540*FMath::Sin(Beat*2.f*PI));
}

int32 APPPilot::SalvageAction()const{
    const auto* S=Ship();const auto Ref=S->InTube(ViewPosition()-S->GetActorLocation());
    if(FMath::Abs(Ref.X)>181 || Ref.Z<0 || Ref.Z>230 || Ref.Y<=-944 || Ref.Y>1022)return 0;
    const int N=S->Trail.Carrier;
    if(N==3 && !Rover && Ref.Y<-581 && FMath::Abs(Ref.X)<128)return 45;
    if(Wake==EWake::Male && N==0 && Rover && !bDrone && Ref.Y<4 &&
        FVector::Dist2D(Ref,FVector(-126,-216,0))<232)return 41;
    if(Wake==EWake::Female && N<3 && !Rover && bScanning && Ref.Y>156 && Ref.Y<374){
        if(N==1)return Ref.X>32?43:0;
        if(N==0)return Ref.X<-32?42:0;
        if(FMath::Abs(Ref.X)>32)return 44;
    }
    return 0;
}

void APPPilot::SalvageUse(int32 Id){
    auto* S=Ship();auto& T=S->Trail;
    if(Id==42||Id==43){
        T.Carrier=Id-41;Cue(TEXT("Scan"),.6f,Id==42?1.18f:.86f);
        Notify(Id==42?PP_WORD("左侧冰楔厚 3.2 厘米。右侧回波里还有一层，再测一次。","Left wedge 3.2 cm. I see another layer in the right echo. Scan again."):
            PP_WORD("右侧厚 8.7 厘米，里面夹着钢筋。把探针对准薄的一侧，试一次短脉冲。","Right wedge 8.7 cm, with rebar inside. Send a short pulse into the thinner side."));return;
    }
    if(Id==44&&S->InTube(GetActorLocation()-S->GetActorLocation()).X>0){
        Cue(TEXT("Caution"),.29f);
        Notify(PP_WORD("探针读到金属。打在这里会伤到承重梁，换到另一侧。","The probe sees metal. A pulse here would hurt the beam. Try the other side."));return;
    }
    if(Id==41||Id==44){
        T.Carrier=3;bScanning=false;
        const auto Hit=S->GetActorLocation()+S->AtTube({-64,151,181});
        S->FrostLock.Strike(Hit,{0,39,0},{-.1,.83,.11},471,1040);
        Source(TEXT("BeamCreak"),Hit,.69f,.76f);
        Source(TEXT("Lock"),Hit,.94f);
        Notify(Id==41?PP_WORD("R-01   /   绞盘已经咬合。收回小车，沿地上的黄线取回保温箱。","R-01   /   Winch engaged. Recall the rover. Follow the yellow line to the insulated case."):
            PP_WORD("冰缝沿着旧焊缝裂开了。穿过隔板，去尽头取下橙色保温箱。","The ice split along an old weld. Go through the partition for the orange case at the end."));return;
    }
    if(Id==45){
        T.Carrier=4;S->PickupTime=0;
        if(S->CarrierCase)S->CarrierCase->SetVisibility(false);
        Cue(TEXT("Lock"),.67f,.89f);
        Notify(PP_WORD("箱盖还贴着那张出航清单。沿原路走出断廊，再去三联储能罐拆下电芯。","Our launch checklist is still on the lid. Head back out. Get the cell from the three tanks."));
    }
}

void APPPilot::SalvageGuide(FString& Task,FVector& Goal,FString& Detail)const{
    auto* S=Ship();
    const auto Ref=S->InTube(ViewPosition()-S->GetActorLocation());
    const int N=S->Trail.Carrier;
    const bool Entry=Ref.Y>1040 || FMath::Abs(Ref.X)>199 || Ref.Y<-960 || Ref.Z>284;
    if(Entry){
        Goal=S->AtTube({0,1195,73});Task=PP_WORD("沿撞痕找到 07 号断廊","Find Tube 07 in the crash scar");Detail=PP_WORD("朝橙灯走   /   找电芯保温箱","Amber light   /   Find the insulated case");return;
    }
    if(N==3){
        Goal=S->AtTube({0,-795,113});
        Task=Rover?PP_WORD("收回检修机，亲自进断廊","Recall the rover and enter on foot"):PP_WORD("取回电芯保温箱","Retrieve the insulated case");
        Detail=Rover?PP_WORD("按 Q 回到本人视角","Q   Return to helmet view"):PP_WORD("黄线尽头   /   橙色箱体","Orange case at the yellow line's end");return;
    }
    if(Wake==EWake::Male){
        Goal=S->AtTube(Ref.Y>140?FVector(0,103,48):FVector(-129,-184,75));
        Task=Rover?PP_WORD("钻过隔板，反转左侧绞盘","Go under and reverse the winch"):PP_WORD("用检修机进入断廊深处","Drive into the broken tube");
        Detail=Rover?PP_WORD("低处缝隙仅容小车通过","Only the rover fits underneath"):PP_WORD("按 Q 部署   /   对准门下开口","Q   Deploy   /   Aim under the door");return;
    }
    Goal=S->AtTube({N==1?146.:-146.,167,83});
    Task=N==2?PP_WORD("对较薄的冰楔施加脉冲","Pulse the thinner ice wedge"):N==1?PP_WORD("测右侧冰楔，比较厚度","Scan the right wedge and compare"):PP_WORD("用探针测量左侧冰楔","Scan the left ice wedge");
    Detail=!bScanning?PP_WORD("按 Q 打开地质探针","Q   Geological probe"):N==2?PP_WORD("选择承重梁以外的薄层","Pick thin ice clear of the beam"):PP_WORD("移到蓝色测点附近，长按 F","Near the blue marker, hold F");
}
