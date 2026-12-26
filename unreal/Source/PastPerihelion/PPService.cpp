#include "PPShip.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

void APPPilot::Inspect(int32 Which){
    if(HasMenu() || Rover || !Ready() || !Controller || !Camera)return;
    GetCharacterMovement()->StopMovementImmediately();
    Workstation=Which;ToolKey=0;ToolDuration=0;ToolTime=0;Lean=0;LeavingBench=false;
    ReturnView=Camera->GetComponentTransform();OldFov=Camera->FieldOfView;
    Camera->bUsePawnControlRotation=false;
    Menu(EPanel::Service);
    Cue(TEXT("Tap"),.39f,.86f);
}
void APPPilot::BenchKey(int32 Key){
    if(!CanAdjust())return;
    auto* S=Ship();if(!S)return;
    const auto& T=S->Trail;
    if(Key==0){LeavingBench=true;return;}
    if(Key<1||Key>4)return;
    if(Workstation==1 && ((T.Aux==0&&Key!=1)||(T.Aux!=0&&T.Aux!=2)))return;
    if(Workstation!=1 && Key>3)return;
    ToolKey=Key;ToolTime=0;Feedback.Reset();Focus=Key-1;
    if(Workstation==1){
        ToolDuration=T.Aux==0?.94f:Key==4?.82f:1.12f;
        Cue(T.Aux==0||Key==4?TEXT("Bypass"):TEXT("Tap"),.49f,Key==4?.87f:1.04f);
    }else if(Workstation==2){
        ToolDuration=Key==3?.49f:.68f;
        if(Key<3)Source(TEXT("VentBurst"),S->Aboard(343,193,134),.22f,Key==1?1.28f:.93f);
        else Cue(TEXT("Tap"));
    }else{
        ToolDuration=2.89f;Cue(TEXT("Scan"),.45f);
    }
}
void APPPilot::BenchStep(float Delta){
    auto* S=Ship(); if(!S||!Camera||!Controller)return;
    auto& T=S->Trail;
    Mix(Delta,*S);
    const bool Out=LeavingBench && !ToolKey;
    Lean=FMath::Clamp(Lean+(Out?-2.36f:1.88f)*Delta,0.f,1.f);
    if(Out && Lean<=0.f){
        Camera->SetRelativeLocationAndRotation(FVector(0,0,BaseEyeHeight),FRotator::ZeroRotator);
        Camera->bUsePawnControlRotation=true;Camera->SetFieldOfView(OldFov);
        S->BenchLamp->SetIntensity(1760.f);S->VentLamp->SetIntensity(2330.f);
        if(Workstation==3 && T.Drive==0)S->MoveCell(0.f);
        Workstation=0;LeavingBench=false;Menu(EPanel::None);return;
    }
    const float Weight=FMath::SmoothStep(0.f,1.f,Lean);
    const bool Vent=Workstation==2,Desk=Workstation==3;
    const FVector Eye=Desk?FVector(965,46,149):Vent?FVector(174,193,148):FVector(-40,-63,158);
    const FVector At=Desk?FVector(965,204,121):Vent?FVector(342,193,128):FVector(-40,-223,145);
    const FQuat Face=S->DeckFrame().GetRotation()*(At-Eye).Rotation().Quaternion();
    const FVector Location=FMath::Lerp(ReturnView.GetLocation(),S->GetActorLocation()+S->Deck(Eye),double(Weight));
    Camera->SetWorldLocationAndRotation(Location,FQuat::Slerp(ReturnView.GetRotation(),Face,double(Weight)));
    int W=0,H=0;if(auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
    const double Ratio=H>0?double(W)/H:16./9.;
    const double Width=FMath::Max(Desk?179.:Vent?191.:218.,Ratio*(Desk?122.:Vent?166.:135.));
    float CameraAngle=FMath::RadiansToDegrees(2.*FMath::Atan(Width/(2.*(Eye-At).Size())));
    Camera->SetFieldOfView(FMath::Lerp(OldFov,CameraAngle,Weight));
    S->BenchLamp->SetIntensity(FMath::Lerp(1760.f,3280.f,Weight));
    S->VentLamp->SetIntensity(FMath::Lerp(2330.f,3360.f,Weight));
    if(Desk && !T.Drive)S->MoveCell(Weight);
    if(!ToolKey)return;
    const float Prev=ToolTime;
    ToolTime=FMath::Min(ToolTime+Delta,ToolDuration);
    const float U=ToolTime/ToolDuration;
    const float Move=FMath::SmoothStep(.167f,.779f,U);
    if(Workstation==1){
        if(T.Aux==0 || ToolKey==4){
            const float Position=T.Aux==0?.51f*(1.f-Move):PPCold::Live(T.Links)?Move:.75f*FMath::Sin(PI*Move);
            S->PoseBreaker(Position);
            S->WorkHand(FMath::SmoothStep(0.f,.168f,U)*(1-FMath::SmoothStep(.78f,1.f,U)),Position);
        }else {
            const bool Disconnect=(T.Links&(1<<(ToolKey-1)))!=0;
            const float Grip=FMath::SmoothStep(0.f,.179f,U)*(1.f-FMath::SmoothStep(.777f,1.f,U));
            S->Wire(ToolKey-1,Disconnect?1.f-Move:Move,Grip);
        }
        if(Prev<ToolDuration*.72f && U>=.72f)Source(TEXT("Lock"),S->Aboard(-40,-222,144),.52f,T.Aux==0?.77f:1.14f);
    }
    if(Vent && ToolKey<=2){
        const int P=PPCold::Nudge(T.Pressure,ToolKey);
        const float Reading=FMath::Lerp(float(T.Pressure),float(P),Move)+.35f*FMath::Sin(12*U)*FMath::Sin(PI*U);
        S->Dial(Reading);S->WheelHand(FMath::SmoothStep(0.f,.16f,U)*(1-FMath::SmoothStep(.78f,1.f,U)),Reading);
    }
    if(ToolTime>=ToolDuration)FinishWork();
}
void APPPilot::FinishWork(){
    auto* S=Ship();if(!S)return;
    auto& T=S->Trail;
    const int Key=ToolKey;ToolKey=0;
    if(Workstation==1){
        if(T.Aux==0){
            T.Aux=1;S->DressBus();LeavingBench=true;
            Notify(PP_WORD("主线已隔离。原来的线束熔在一起了。休眠舱旁的橙色抽屉里有备用跨接线。","Main isolated. The wires melted together. Get a jumper from the orange drawer by the pod."));
        }else if(Key<=3){
            T.Links^=1<<(Key-1);
            S->DressBus();
            if(T.Links&PPCold::Heater)Feedback=PP_WORD("加热器单路就要 4 A。两只休眠舱还得保持低温。","The heater alone draws 4 A. Both pods still need cooling.");
            else if(PPCold::Live(T.Links))Feedback=PP_WORD("循环泵和门控均已接入。可以合闸。","Pump and door connected. Close the breaker.");
        }else{
            if(!PPCold::Live(T.Links)){
                Cue(TEXT("Jammed"),.39f,1.24f);
                Feedback=PPCold::Demand(T.Links)>PPCold::Capacity?PP_WORD("过载保护跳闸。先拔掉加热器。","Overload. Disconnect the heater first."):
                    !(T.Links&PPCold::Pump)?PP_WORD("缺少循环泵。低温回路不能中断。","The pump is missing. Keep coolant flowing."):PP_WORD("门锁没有供电，检查 C 口。","Door latch unpowered. Check socket C.");
                return;
            }
            S->BeginUse(1);S->UpdateUse(1,2.f);
            if(S->Stage()!=ERepairStage::Powered)return;
            Cue(TEXT("Reactor"),.59f,.95f);LeavingBench=true;
            Notify(PP_WORD("泵转起来了。门另一侧还有空气，调平压差就能进观测舱。","The pump is turning. There's air on the other side. Match pressure to enter observation."));
        }
    }else if(Workstation==2){
        if(Key<=2){
            const int Old=T.Pressure;
            T.Pressure=PPCold::Nudge(Old,Key);S->Dial(T.Pressure);
            if(T.Pressure==Old){Cue(TEXT("Caution"),.27f);Feedback=PP_WORD("调压阀到限位了。反方向试试。","Valve at its limit. Try the other direction.");return;}
            if(T.Pressure==PPCold::Target){Cue(TEXT("Accept"),.32f);Feedback=PP_WORD("压差归零。门锁可以打开。","Equalized. The latch can open.");}
        }else{
            if(T.Pressure!=PPCold::Target){
                Cue(TEXT("Caution"),.3f);
                Feedback=PP_FORMAT("联锁保护。两侧还差 %d kPa，继续调压。","Interlock active. Adjust another %d kPa.",FMath::Abs(T.Pressure-PPCold::Target));return;
            }
            S->BeginUse(2);S->UpdateUse(2,2.f);Cue(TEXT("Seal"),.64f);
            LeavingBench=true;Notify(PP_WORD("07 号门已解锁。穿过门洞，检查前方观测窗。","Hatch 07 unlocked. Check the window up ahead."));
        }
    }else if(Workstation==3){
        T.History=Key;T.Drive=1;SelectedLog=4;
        S->MoveCell(1.f);Cue(TEXT("Lock"),.55f,.86f);LeavingBench=true;
        Notify(Key==1?PP_WORD("保住了检修机的中继表。冷却管冻结，去 05 号舱手动接通旁路。","Relay plan saved. Coolant frozen. Open the bypass manually in bay 05."):
            Key==2?PP_WORD("找到了温室的保温曲线。冷却管冻结，去 05 号舱手动接通旁路。","Greenhouse heat data saved. Coolant frozen. Open the bypass in bay 05."):
                   PP_WORD("驾驶员留下了姿态修正表。冷却管冻结，去 05 号舱手动接通旁路。","Pilot's trim table saved. Coolant frozen. Open the bypass in bay 05."));
    }
    AutoSave();
}
