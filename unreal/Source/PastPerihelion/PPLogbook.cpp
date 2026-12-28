#include "PPShip.h"
#include "VigilCrew.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"

namespace {
FString SlotName(int32 Index){
    const TCHAR* Prefix=TEXT("PerihelionEquator");
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("EquatorCheck")))Prefix=TEXT("PPMotionQA");
    if(FParse::Param(FCommandLine::Get(),TEXT("BenchRecord")))Prefix=TEXT("PPColdQA");
    if(FParse::Param(FCommandLine::Get(),TEXT("SignalCheck")))Prefix=TEXT("VigilQA004");
    if(FParse::Param(FCommandLine::Get(),TEXT("TraverseCheck")))Prefix=TEXT("VigilWalkQA");
    if(FParse::Param(FCommandLine::Get(),TEXT("VigilRecord")))Prefix=TEXT("VigilRecordQA");
    if(FParse::Param(FCommandLine::Get(),TEXT("WatchLens"))||FParse::Param(FCommandLine::Get(),TEXT("FilmCheck")))Prefix=TEXT("VigilPreviewQA");
#endif
    return FString::Printf(TEXT("%s_%d"),Prefix,Index);
}
UPPLogbook* ReadRecord(int32 Index){
    if(Index<0||Index>3)return nullptr;
    FString Slot=SlotName(Index);
    if(!UGameplayStatics::DoesSaveGameExist(Slot,0)){
#if WITH_EDITOR
        if(Slot.StartsWith(TEXT("VigilRecordQA_")))Slot=FString::Printf(TEXT("VigilLegacyQA_%d"),Index);
        else
#endif
        {
            if(!Slot.StartsWith(TEXT("PerihelionEquator_")))return nullptr;
            Slot=FString::Printf(TEXT("PerihelionColdStart_%d"),Index);
            if(!UGameplayStatics::DoesSaveGameExist(Slot,0))Slot=FString::Printf(TEXT("PerihelionVigil004_%d"),Index);
            if(!UGameplayStatics::DoesSaveGameExist(Slot,0))Slot=FString::Printf(TEXT("PerihelionRift003_%d"),Index);
        }
        if(!UGameplayStatics::DoesSaveGameExist(Slot,0))return nullptr;
    }
    auto* R=Cast<UPPLogbook>(UGameplayStatics::LoadGameFromSlot(Slot,0));
    if(!R || (R->Schema<4||R->Schema>6)||!R->Trail.Validate() || R->Hero<1||R->Hero>2||R->Stage<0||R->Stage>3||R->Crew<0||R->Crew>3||
        R->Progress<0||R->Progress>(R->Schema==4?7:19)||R->Allocation<0||R->Allocation>2||
        R->MedicalPins<0||R->MedicalPins>3||R->ReturnPath.Num()>4096||
        !FMath::IsFinite(R->FieldJob)||R->FieldJob<0||R->FieldJob>9||
        R->PartnerLocal.ContainsNaN()||R->PartnerLocal.Size2D()>38400||FMath::Abs(R->PartnerLocal.Z)>16500||bool(R->Progress)!=bool(R->Crew)||R->Position.ContainsNaN()||R->Aim.ContainsNaN()||
        R->Position.Size2D()>36600 || FMath::Abs(R->Position.Z)>14500)return nullptr;
    if(R->Schema==6 && ((R->Stage>0)!=(R->Trail.Aux==3) || (R->Stage>=2 && R->Trail.Pressure!=PPCold::Target)))return nullptr;
    for(const FVector& Q:R->ReturnPath)if(Q.ContainsNaN()||Q.Size2D()>39000||FMath::Abs(Q.Z)>16500)return nullptr;
    return R;
}
}
void APPPilot::RefreshSlots(){
    for(int i=0;i<4;i++){
        if(const auto* R=ReadRecord(i)){
            Slots[i]=FString::Printf(TEXT("%s   /   %s   ·   %s"),R->Progress>=4?TEXT("02"):TEXT("01"),
                R->Crew==3?PP_WORD("航拍","Aerial"):R->Crew==2?PP_WORD("勘探","Geology"):R->Crew==1?PP_WORD("抢修","Repair"):R->Hero==1?PP_WORD("机械师","Mechanic"):PP_WORD("地质学家","Geologist"),*R->Date);
        }else Slots[i]=PP_WORD("空存档","Empty");
    }
}
bool APPPilot::SaveSlot(int32 Slot){
    auto* S=Ship();if(!Ready()||!S||Slot<0||Slot>3)return false;
    auto* R=NewObject<UPPLogbook>();
    R->Hero=int32(Wake);R->Stage=int32(S->Stage());R->Crew=S->Companion;R->Progress=S->Mission;
    R->Trail=S->Trail;
    R->Allocation=S->Allocation;R->MedicalPins=S->MedicalPins;R->FieldJob=S->FieldJob;
    if(S->Partner&&S->Mission>=7){
        R->HasPartner=true;R->PartnerLocal=S->Partner->Anchor();
        R->WaitHere=S->Partner->Stationed;R->ReturnPath=S->Partner->PathTaken;
    }
    R->Flags=int(S->bAirlock)+2*int(S->bOutside)+4*int(S->bSurveyed)+8*int(S->bMainPower)+16*int(S->bDecoded)+32*S->Jam;
    R->Position=GetActorLocation()-S->GetActorLocation();R->Aim=Controller->GetControlRotation();
    R->Date=FDateTime::Now().ToString(TEXT("%m/%d  %H:%M"));
    return UGameplayStatics::SaveGameToSlot(R,SlotName(Slot),0);
}
void APPPilot::AutoSave(){
    if(SaveSlot(0))SaveFlash=GetWorld()->GetTimeSeconds()+2.2f;else Notify(PP_WORD("自动存档失败，请检查可用空间。","Autosave failed. Check free disk space."));
}
void APPPilot::BeginSession(){
    const FString Option=UGameplayStatics::ParseOption(GetWorld()->GetAuthGameMode()->OptionsString,TEXT("PPSlot"));
    if(Option==TEXT("new")){Menu(EPanel::None);return;}
    if(!Option.IsEmpty()){
        if(auto* R=ReadRecord(FCString::Atoi(*Option))){
            Wake=EWake(R->Hero);Intro=6;Camera->SetFieldOfView(86);Ship()->Restore(R);
            SelectedLog=R->Trail.History?4:Ship()->bSurveyed?5:INDEX_NONE;
            SetActorLocation(Ship()->GetActorLocation()+R->Position,false,nullptr,ETeleportType::TeleportPhysics);
            GetCharacterMovement()->StopMovementImmediately();Controller->SetControlRotation(R->Aim);
            if(R->Progress==1)RadioDelay=.45f;
            bLastOutside=Ship()->bOutside;bPowerCue=Ship()->bMainPower;
            Menu(EPanel::None);Notify(PP_WORD("航行记录已恢复。远程设备待命。","Flight log restored. Remote tools on standby."));return;
        }
    }
    // Frame the actual moon and planet while the player is on the title screen.
    SetActorLocation(Ship()->Position(1300,-2330,150),false,nullptr,ETeleportType::TeleportPhysics);
    Controller->SetControlRotation(FRotator(10,-84,0));Camera->SetFieldOfView(78);
    Menu(EPanel::Title);
    if(!Option.IsEmpty())Feedback=PP_WORD("无法读取此记录，请选择其他存档。","Cannot read this save. Choose another.");
}
void APPPilot::Cursor(bool Show){
    auto* PC=Cast<APlayerController>(Controller);if(!PC)return;
    PC->bShowMouseCursor=Show;
    if(Show){
        FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }else PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}
void APPPilot::Menu(EPanel Next){
    ReleaseUse();bSprint=false;Focus=0;Feedback.Reset();Buttons.Reset();Hardware.Reset();
    if(Next==EPanel::Confirm)Previous=Panel;
    Panel=Next;
    PauseFilm(HasMenu());
    if(Next==EPanel::Read||Next==EPanel::Write||Next==EPanel::Title)RefreshSlots();
    UGameplayStatics::SetGamePaused(this,HasMenu() && Next!=EPanel::Service && Wake!=EWake::Waiting);
    Cursor(HasMenu()||Selecting()||Wake==EWake::Waiting);
    for(int32& Finger:Fingers)Finger=0;
}
void APPPilot::Back(){
    if(Panel==EPanel::Service){LeavingBench=true;return;}
    if(Panel==EPanel::Pulse||Panel==EPanel::Switchboard||Panel==EPanel::Tuner || Panel==EPanel::Grid || Panel==EPanel::Shelter || Panel==EPanel::Chart || Panel==EPanel::Coolant){Menu(EPanel::None);return;}
    if(Panel==EPanel::Title){Pending=5;Menu(EPanel::Confirm);}
    else if(Panel==EPanel::Confirm)Menu(Previous);
    else if(Panel==EPanel::Pause)Menu(EPanel::None);
    else if(Panel==EPanel::None)Menu(Wake==EWake::Waiting?EPanel::Title:EPanel::Pause);
    else Menu(Wake==EWake::Waiting?EPanel::Title:EPanel::Pause);
}
void APPPilot::LeftKey(){if((Panel==EPanel::Coolant||Panel==EPanel::Service)&&Buttons.Num())Focus=(Focus+Buttons.Num()-1)%Buttons.Num();}
void APPPilot::RightKey(){if((Panel==EPanel::Coolant||Panel==EPanel::Service)&&Buttons.Num())Focus=(Focus+1)%Buttons.Num();}
void APPPilot::Up(){
    if(Panel==EPanel::Coolant&&Focus>=4){Focus=Focus>=12?9:Focus-4;return;}
    if(Buttons.Num())Focus=(Focus+Buttons.Num()-1)%Buttons.Num();
}
void APPPilot::Down(){
    if(Panel==EPanel::Coolant&&Focus<12){Focus=FMath::Min(Focus+4,12);return;}
    if(Buttons.Num())Focus=(Focus+1)%Buttons.Num();
}
void APPPilot::Enter(){if(Buttons.IsValidIndex(Focus))Activate(Buttons[Focus].Id);}
void APPPilot::PickButton(FVector2D At){
    for(const auto& B:Buttons)if(B.Rect.IsInside(At)){Activate(B.Id);return;}
    if(CanAdjust())for(const auto& H:Hardware)if(H.Rect.IsInside(At)){Activate(H.Id);return;}
}
void APPPilot::Click(){
#if !PLATFORM_ANDROID && !(defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    auto* PC=Cast<APlayerController>(Controller);float X,Y;
    if(PC && PC->bShowMouseCursor && PC->GetMousePosition(X,Y))PickButton(FVector2D(X,Y));
#endif
}
void APPPilot::Tap(ETouchIndex::Type Finger,FVector Point){
    if(bCut&&!HasMenu()){
        if(NativeReel)return; // ArkUI owns the overlay.
        int W=0,H=0;
        if(auto* PC=Cast<APlayerController>(Controller))PC->GetViewportSize(W,H);
        if(W && Point.X>.7*W && Point.Y>.77*H)FinishCut();
        else PickButton(FVector2D(Point.X,Point.Y));
        return;
    }
    if(HasMenu() || Selecting() || Wake==EWake::Waiting)PickButton(FVector2D(Point.X,Point.Y));
}
void APPPilot::Language(){
    PPText::Toggle();
    Feedback.Reset();
    if(auto* Vessel=Ship())Vessel->MessageUntil=0.f;
    if(HasMenu())RefreshSlots();
}
void APPPilot::Activate(int32 Id){
    if(Id==16&&(Panel==EPanel::Graphics||(bCut&&!HasMenu()&&!NativeReel))){
        PPText::SetMovieCaptions(!PPText::MovieCaptions());return;
    }
    if(Id==7){Language();return;}
    if(Panel==EPanel::Service){if(Id==0)Back();else if(Id>=120&&Id<124)BenchKey(Id-119);return;}
    if(Id>=102 && Id<=108){WardButton(Id);return;}
    if(Id>=50 && Id<90){ExpeditionButton(Id);return;}
    if(Id==90||Id==91){Number(Id-89);return;}
    const bool Confirmed=Id==99;
    if(Confirmed)Id=Pending;
    if(Id==0){Back();return;}
    if(Id==2){Menu(EPanel::Read);return;}
    if(Id==3){Menu(EPanel::Write);return;}
    if(Id==4){Menu(EPanel::Graphics);return;}
    if(Id>=10&&Id<=15){
        auto* Settings=UGameUserSettings::GetGameUserSettings();if(!Settings)return;
        if(Id<=13)Settings->SetOverallScalabilityLevel(Id-10);
        if(Id==14)Settings->SetVSyncEnabled(!Settings->IsVSyncEnabled());
        if(Id==15){
            const float Fps=Settings->GetFrameRateLimit();
            Settings->SetFrameRateLimit(Fps<=0?30:Fps<=30?60:Fps<=60?120:0);
        }
        Settings->ApplyNonResolutionSettings();Settings->SaveSettings();Feedback=PP_WORD("画质设置已应用并保存","Graphics settings saved");return;
    }
    if(Id>=21&&Id<=23){
        if(!Confirmed && UGameplayStatics::DoesSaveGameExist(SlotName(Id-20),0)){Pending=Id;Menu(EPanel::Confirm);return;}
        const bool Ok=SaveSlot(Id-20);Menu(EPanel::Write);Feedback=Ok?PP_WORD("手动存档已写入","Game saved"):PP_WORD("存档失败，请检查磁盘空间","Save failed. Check free disk space.");return;
    }
    if(Id>=30&&Id<=33&&!ReadRecord(Id-30)){Feedback=PP_WORD("这里没有可读取的记录","No readable save here.");return;}
    if(!Confirmed && (Id==5 || Wake!=EWake::Waiting)){Pending=Id;Menu(EPanel::Confirm);return;}
    if(Id==5){UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(Controller),EQuitPreference::Quit,false);return;}
    if(Id==1&&Wake==EWake::Waiting){Menu(EPanel::None);return;}
    if(Id==1||Id==6||(Id>=30&&Id<=33)){
        const FString Options=Id==1?TEXT("PPSlot=new"):Id==6?TEXT(""):FString::Printf(TEXT("PPSlot=%d"),Id-30);
        UGameplayStatics::SetGamePaused(this,false);
        UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,Options);
    }
}
