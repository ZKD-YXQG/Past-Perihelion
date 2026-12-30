// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PrismVerify.h"
#include "PrismLexicon.h"
#include "PPShip.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "Misc/App.h"
#endif
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"

APrismPawn::APrismPawn(){
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("PrimaryCore"));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Sensor"));
    Lens->SetupAttachment(RootComponent);Lens->SetAbsolute(true,true,false);
    Lens->bUsePawnControlRotation=false;
    bUseControllerRotationPitch=false;bUseControllerRotationYaw=false;
    SetCanBeDamaged(false);AutoPossessAI=EAutoPossessAI::Disabled;
}
void APrismPawn::SetupPlayerInputComponent(UInputComponent* Input){
    Super::SetupPlayerInputComponent(Input);
    // Poll both pointer and keyboard from the local controller. Simulation pause
    // is separate from world pause, keeping the HUD and media transport responsive.
}
void APrismPawn::BeginPlay(){
    Super::BeginPlay();
    auto* Mode=GetWorld()->GetAuthGameMode<APPGameMode>();if(!Mode||!Mode->Ship)return;
    Ship=Mode->Ship;
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    Handheld=true;
#elif WITH_EDITOR
    Handheld=FParse::Param(FCommandLine::Get(),TEXT("PPHandheld"));
#endif
    if(auto* pc=GetWorld()->GetFirstPlayerController()){
        FInputModeGameAndUI Mode7;
        Mode7.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode7.SetHideCursorDuringCapture(false);
        pc->SetInputMode(Mode7);pc->bShowMouseCursor=true;pc->bEnableClickEvents=true;pc->bEnableTouchEvents=true;
    }
    for(const TCHAR* name:{TEXT("Home"),TEXT("Engineer"),TEXT("Geology"),TEXT("Flight")}){
        const FString path=FString::Printf(TEXT("/Game/Prism/T_P7_%s.T_P7_%s"),name,name);
        if(auto* asset=LoadObject<UTexture2D>(nullptr,*path))Art.Add(FName(name),asset);
    }
    // Keep the field suit parent resident with the other shared materials.
    // Otherwise the first crew member loads its package on the cut from Land.
    for(const TCHAR* name:{TEXT("Echo"),TEXT("RelayCore"),TEXT("RelayShell"),TEXT("RelayField"),TEXT("Vacuum"),TEXT("BlueMarble"),TEXT("Z12Orbit"),TEXT("Z12Plume"),TEXT("Z12Alloy"),TEXT("Facet"),TEXT("Aurora"),TEXT("SurveyIce"),TEXT("SurveyFar"),TEXT("LandingIce"),TEXT("Stillwater"),TEXT("ReturnGlass"),TEXT("Expedition")}){
        const FString path=FString::Printf(TEXT("/Game/Prism/M_%s.M_%s"),name,name);
        if(auto* shader=LoadObject<UMaterialInterface>(nullptr,*path))Materials.Add(FName(name),shader);
    }
    for(const TCHAR* name:{TEXT("daymap"),TEXT("nightmap"),TEXT("clouds"),TEXT("Stars"),TEXT("Shear"),TEXT("Rifts")}){
        const FString path=FString::Printf(TEXT("/Game/Prism/T_P7_%s.T_P7_%s"),name,name);
        if(auto* texture=LoadObject<UTexture2D>(nullptr,*path)){
            texture->SetForceMipLevelsToBeResident(3600.f);
            Art.Add(FName(name),texture);
        }
    }
#if WITH_EDITOR
    // Complete the uncommon surface and cabin permutations before the first
    // dynamic instance. A cold editor can otherwise show the default shader.
    if(FApp::CanEverRender())for(const TCHAR* plate:{TEXT("Echo"),TEXT("Stillwater"),TEXT("ReturnGlass"),TEXT("LandingIce"),TEXT("Expedition")}){
        if(auto* ready=Materials.Find(plate);ready&&*ready){
            (*ready)->EnsureIsComplete();
            UE_LOG(LogTemp,Display,TEXT("KEPLER_LAMINATE complete=%d %s"),int32((*ready)->IsComplete()),plate);
        }
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    if(Ship->KeyLight){SavedSunDirection=Ship->KeyLight->GetForwardVector();BaseKey=Ship->KeyLight->Intensity;}
    if(Ship->RimLight)BaseRim=Ship->RimLight->Intensity;
    ReadSettings();RefreshFiles();Go(PP7::Atrium);
#if WITH_EDITOR
    QA=FParse::Param(FCommandLine::Get(),TEXT("PrismCheck"));
    FastQA=FParse::Param(FCommandLine::Get(),TEXT("PrismRoute"));
    Capture=FParse::Param(FCommandLine::Get(),TEXT("PrismPhoto"))||FParse::Param(FCommandLine::Get(),TEXT("PrismMedia"));
    if(Capture && FParse::Param(FCommandLine::Get(),TEXT("PrismLarge")))InkSize=2;
    TouchTest=Capture&&FParse::Param(FCommandLine::Get(),TEXT("PrismTouch"));
    if(Capture)TickCount=-41;
#endif
    UE_LOG(LogTemp,Display,TEXT("PRISM_READY 0.1.2 textures=%d"),Art.Num());
}
void APrismPawn::EndPlay(const EEndPlayReason::Type Reason){
    SetPilotLook(false);
    EndMeridianSounds();ClearEcho();CloseReel();CinemaMode(false);
    if(IsValid(RingOut))RingOut->Stop();
    for(UAudioComponent* SoundLayer:Music)if(IsValid(SoundLayer))SoundLayer->Stop();
    for(UAudioComponent* loop:Ambience)if(IsValid(loop))loop->Stop();
    for(UAudioComponent* voice:NozzlePickups)if(IsValid(voice))voice->Stop();
    for(AActor* Object:StageObjects)if(IsValid(Object))Object->Destroy();
    Super::EndPlay(Reason);
}
void APrismPawn::Tell(FString value,bool error,float seconds){
    Message=MoveTemp(value);ToastTime=seconds;ShowFailure=error;
    if(error)Sound(TEXT("P7_Deny"),.46f);
}
bool APrismPawn::Feedback(PP7::Result value){
    if(value!=PP7::Accepted){Tell(EosText::Denied(value),true);return false;}
    Sound(TEXT("P7_Lock"),.56f);return true;
}
void APrismPawn::StartRun(bool direct){
    CloseReel();J=PP7::Journey{};
    J.BeginVoyage(FGuid::NewGuid().A);
    PageStack.Reset();Page=0;Previous=0;Choice=0;Unit=0;Pace=0;LastPace=1;Follow=-1;MapZoom=CamZoom=1;
    Selected=-1;CameraCenter=Center=FVector2D(0,-8200);MapAngle=CamAngle=0;StationFold=false;
    Body=FVector2D::ZeroVector;RunningLoop=false;SimRemainder=0;LastClock=-1;LastAlert=0;Tutorial=HelpOnStart;
    QuietHUD=false;Slide=0;StageHint=0;Task=0;ToastTime=0;ActiveAge=0;
    Go(direct?PP7::SelfCheck:PP7::YardFilm);
}
void APrismPawn::Go(int32 phase,bool fromSave){
    phase=PP7::ResumePhase(phase);
    CloseReel();
    if(Remote>=0)LeaveRig(false);
    FlightCamera=false;
    PilotPlan=false;PilotElevation=0;EyeOffset=EyeTilt=0;DollyGoal=Dolly=1.f;ManualView=false;FreshLook=true;
    CodaAge=0;
    if(FinaleRoot)FinaleRoot->SetActorHiddenInGame(true);
    LocalChart=MarkerSet=false;
    Page=0;PageStack.Reset();Buttons.Reset();KeyButton={};Hover={};Down={};
    LastReserveCue=-1;
    ControlAxis=FVector2D::ZeroVector;Inhibit=.198f;HoldTime=0;FeedbackTime=0;WasHeld=true;
    PhaseAge=0;PageAge=0;Blink=0;ToastTime=0;QuietHUD=false;TransitReady=false;
    if(!fromSave)J.Change(phase);
    if(phase==PP7::Atrium){J=PP7::Journey{};RefreshFiles();Pace=0;}
    if(phase==PP7::Lattice){
        Body=FVector2D(0,-216);AvatarYaw=92;ReachGate=false;PathPhase=0;
        MoveToGate=false;ViewYaw=-1.57f;Gate=FMath::Clamp(Gate,0,5);
    }
    if(phase==PP7::Field&&!fromSave&&J.S.Clock==0)MoveTo(PP7::Berths,true);
    const bool clip=InFilm();
    const int32 stage=clip||phase==PP7::Atrium?0:
        phase==PP7::Meridian?7:phase==PP7::Lattice?2:
        phase==PP7::Field||phase==PP7::SelfCheck?3:1;
    ResetEcho(fromSave);
    if(stage==7){MeridianChanged(-1,false);if(Scene==stage)MeridianScene(0);}
    else EndMeridianSounds();
    PrepareScene(stage);
    if(phase==PP7::Field){
        if(!J.S.Started)Open(PrismUI::Crew);
        if(J.S.Command)Open(PrismUI::Crisis);
    }
    if(clip){
        ResumeAt=fromSave?FMath::Clamp(J.Seconds,0.f,PP7::ClipDuration[PP7::ReelOf(phase)]-.3f):0.f;
        BeginReel();
    }else CinemaMode(phase==PP7::Atrium);
    // The existing bed carries the player through video startup. A new
    // voice assumes the mix only after the decoder presents a picture.
    if(!clip||Reading)Theme(stage==7?MeridianTheme():phase==PP7::Atrium?0:stage==3?3:stage==2?2:
        phase==PP7::Safing?7:phase==PP7::Destination||phase==PP7::Handoff?6:
        phase>=PP7::LastBurn?4:1);
    if(!fromSave&&phase!=PP7::Atrium&&phase!=PP7::Lattice&&phase!=PP7::Field)Stamp();
    UE_LOG(LogTemp,Display,TEXT("PRISM_PHASE %d scene=%d resume=%d"),phase,stage,int32(fromSave));
}
void APrismPawn::SyncCrewCamera(){
    if(Page==PrismUI::Works){
        if(Scene!=6){
            PreviousScene=Scene;
            CinemaBehind=WorldOff;
            CinemaMode(false);
            PrepareScene(6);
        }
        return;
    }
    if(Scene==6){
        PrepareScene(PreviousScene);
        CinemaMode(CinemaBehind);
    }
    if(!Surface())return;
    // Preserve the camera behind the pause and settings sheets, including
    // nested back navigation. Closing the stack restores the map.
    auto pageScene=[](int32 page){
        return page==PrismUI::Crew?5:page==PrismUI::SwitchRoom?4:0;
    };
    int32 target=pageScene(Page);
    for(int32 i=PageStack.Num()-1;!target&&i>=0;--i)target=pageScene(PageStack[i]);
    PrepareScene(target?target:3);
}
void APrismPawn::Open(int32 p){
    if(p==Page)return;
    if(p==PrismUI::SwitchRoom){
        if(J.PhaseId!=PP7::Field||!J.S.Started||J.S.Finish||J.S.Command||Remote>=0)return;
        int bank=0;
        for(int i=0;i<3;++i)if(J.S.Access(i)==PP7::Accepted){bank=i;break;}
        SetCell(bank);
    }
    if(p==PrismUI::Closed){PageStack.Reset();Page=0;}
    else{
        if(Page)PageStack.Add(Page);
        Previous=Page;Page=p;
    }
    if(Page==PrismUI::Load||Page==PrismUI::Save)RefreshFiles();
    if(Page==PrismUI::Entries)Sheet=0;
    if(Page==PrismUI::Settings)SettingsGroup=0;
    if(Page==PrismUI::ForecastPanel)TestHeat=J.S.Heater;
    if(Page==PrismUI::Bill){Proposal=(J.S.Scheme+1)%PP7::Charters;Choice=0;}
    if(Page==PrismUI::Crew){
        Choice=PP7::ValidHuman(Unit)?Unit:0;
        if(J.S.Started&&J.S.A[Choice].Awake){
            for(int i=0;i<PP7::Rook;++i)if(!J.S.A[i].Awake){Choice=i;break;}
        }
    }
    SyncCrewCamera();
    if(Page==PrismUI::Machine)Slide=0;
    if(Page==PrismUI::Crisis)Choice=0;
    if(Page==PrismUI::Editorial)Slide=0;
    if(Page==PrismUI::Help)Slide=0;
    if(Page==PrismUI::Router){Grid.Begin(Gate);CloseDelay=0;}
    if(Page==PrismUI::Pause){QuietHUD=false;if(InFilm())HoldReel(true);}
    if(!Page&&InFilm())HoldReel(false);
    PageAge=0;WasHeld=true;Inhibit=.132f;HoldTime=0;Buttons.Reset();KeyButton={};Down={};
    ControlAxis=FVector2D::ZeroVector;
}
void APrismPawn::Back(){
    namespace U=PrismUI;
    if(!Page&&LocalChart){ShowLocalChart(false);return;}
    if(QuietHUD){QuietHUD=false;return;}
    if(Page==U::EndConfirm&&J.S.Finish){
        if(Coda()&&CodaAge<15.f)Act(U::EndShot);
        return;
    }
    if(Page){
        if(Page==U::Crisis||(Page==U::Crew&&!J.S.Started)){Open(U::Pause);return;}
        if(Page==U::Router){MoveToGate=false;ReachGate=false;PathPhase=0;}
        const bool wasPause=Page==U::Pause;
        Page=PageStack.Num()?PageStack.Pop():0;
        SyncCrewCamera();
        if(wasPause&&InFilm())HoldReel(false);
        if(Page==U::Load||Page==U::Save)RefreshFiles();
        PageAge=0;Inhibit=.134f;HoldTime=0;WasHeld=true;Down={};KeyButton={};Buttons.Reset();
        if(!Page&&Surface()&&J.S.Command)Open(U::Crisis);
        if(!Page&&Surface()&&!J.S.Started)Open(U::Crew);
        return;
    }
    if(Remote>=0){LeaveRig(false);return;}
    if(FlightCamera){FlightCamera=false;return;}
    if(InPrism()){Act(U::LeaveCore);return;}
    if(Surface()&&Selected>=0){Selected=-1;Follow=-1;StationFold=false;return;}
    Open(Campaign()?U::Pause:U::Exit);
}
void APrismPawn::TaskHint(){
    namespace P=PP7;
    if(!J.S.Started){Open(PrismUI::Crew);return;}
    if(RelayPending()){MoveTo(PP7::Switchyard);return;}
    const int32 g=J.S.Goal();
    if(g>=0||g<=-100){MoveTo(g>=0?g:-100-g);return;}
    if(g==-9){Open(PrismUI::Ending);return;}
    if(g==-3||g==-1){Open(PrismUI::Crew);return;}
    const int32 target=g==-2?P::Power:g==-4?P::Life:g==-5?P::Compute:g==-6?P::Navigation:g==-7?P::Deflection:P::Memory;
    BindGate(target,true);
}
void APrismPawn::BindGate(int32 id,bool enter){
    if(!PP7::ValidGate(id))return;
    Gate=id;
    if(enter&&!InPrism()){Stamp();Go(PP7::Lattice);}
    Grid.Begin(Gate);PathPhase=0;MoveToGate=true;ReachGate=false;
}
int32 APrismPawn::Preferred(int32 target)const{
    auto& s=J.S;
    const int32 kind=s.Action(target);
    int32 best=-1;float rate=-1;
    for(int32 i=0;i<PP7::Units;++i){
        if(s.Eligible(i,target,kind)!=PP7::Accepted)continue;
        const float v=s.Pace(i,target)*(i<PP7::Rook&&s.StormAt(s.Hour())>.6f?.46f:1.f);
        if(v>rate){rate=v;best=i;}
    }
    return best;
}
void APrismPawn::SortCrew(int32 target){
    if(target==PP7::Switchyard&&J.S.Started&&!J.Optics.ClosedBy){Unit=J.S.First;return;}
    if(!Located(target)){
        for(int i:{int(PP7::Rook),int(PP7::Wren),int(PP7::Kite),int(PP7::Geologist),int(PP7::Mechanic),int(PP7::Pilot)})
            if(PP7::CanScout(J.S,i,target)==PP7::Accepted){Unit=i;return;}
    }
    const int32 best=Preferred(target);
    if(best>=0)Unit=best;
    else if(!J.S.Running(Unit))Unit=PP7::Rook;
}
void APrismPawn::News(int32 last){
    auto& s=J.S;
    int32 keep=-1;
    for(int32 j=0;j<s.HistoryHead-last&&j<PP7::LogLength;++j){
        auto* rec=s.Entry(j);if(!rec)break;
        if(rec->Code==PP7::Front||rec->Code==PP7::Broken||rec->Code==PP7::ShelterAlert||rec->Code==PP7::WardOff){
            keep=j;
            if(bPauseOnNotice&&(rec->Code!=PP7::Front||rec->B==1))Pace=0;
            Sound(TEXT("P7_Storm"),.56f);break;
        }
        if(rec->Code==PP7::Built||rec->Code==PP7::Upgraded||rec->Code==PP7::PassageOpen){
            keep=j;Sound(TEXT("P7_Link"),.58f);
            if(rec->Code==PP7::Built&&(rec->A==PP7::Switchyard||rec->A==PP7::Passage||rec->A==PP7::Array)){
                if(bPauseOnNotice)Pace=0;
                if(rec->A==PP7::Passage)StageHint=2;
                else StageHint=1;
                Selected=-1;Stamp();break;
            }
        }
        if(keep<0&&rec->Code!=PP7::Deployed&&rec->Code!=PP7::Returned)keep=j;
    }
    if(keep>=0)Tell(EosText::LogLine(*s.Entry(keep),J),false,4.47f);
    else if(last!=s.HistoryHead&&s.Entry(0)&&s.Entry(0)->Code==PP7::Returned)
        Tell(EosText::LogLine(*s.Entry(0),J),false,1.8f);
}
void APrismPawn::Advance(float dt){
    auto& s=J.S;
    if(!s.Started||s.Finish||s.Command||Page||Pace==0)return;
    // The fixed clock honours player pause. 1x is 24 real seconds per local hour.
    SimRemainder+=FMath::Min(dt,.5f)*Pace*.25f;
    while(SimRemainder>=1.f&&!s.Finish&&!s.Command&&Pace){
        const int32 head=s.HistoryHead;
        s.Tick();SimRemainder-=1.f;
        if(Scene==3)ReadCameras(false);
        if(s.HistoryHead>head)News(head);
        if(s.Finish){
            Pace=0;Open(PrismUI::EndConfirm);
            Sound(TEXT("P7_Deny"));break;
        }
        if(s.Command){Stamp();Open(PrismUI::Crisis);Sound(TEXT("P7_Alert"),.79f);break;}
        if(s.Clock%(4*PP7::Hours)==0)Stamp();
        const int32 risk=s.Dark?1:s.HeatStrike?2:s.Starved?3:s.Dispute?4:0;
        if(risk&&risk!=LastAlert){
            if(bPauseOnNotice)Pace=0;
            Sound(TEXT("P7_Alert"),.61f);
            Tell(risk==1?PP_WORD("应急电池见底，请降低负荷","Battery empty. Shed load."):
                risk==2?PP_WORD("舱温危险，请提高供暖","Dangerous cold. Raise the heat."):
                risk==3?PP_WORD("食水告急，请前往散落货舱","Low supplies. Dispatch to Cargo spill."):
                PP_WORD("船员拒绝值班，请恢复信任","The watch is refusing duty. Restore trust."),true,6);
        }
        LastAlert=risk;
    }
}
void APrismPawn::Tick(float dt){
    Super::Tick(dt);if(!Ship)return;
    // Physics is stepped separately. Long frames still drain the independent
    // emergency battery, while pause and settings freeze the simulation.
    const float wall=dt;
    const bool drawingPower=!Page&&J.PhaseId==PP7::Safing;
    dt=FMath::Min(.25f,dt);
    Uptime+=dt;Ripple+=dt;PageAge+=dt;ActiveAge+=dt;
    ToastTime=FMath::Max(0.f,ToastTime-dt);Blink=FMath::Max(0.f,Blink-dt);
    FeedbackTime=FMath::Max(0.f,FeedbackTime-dt);Inhibit=FMath::Max(0.f,Inhibit-dt);
    if(J.Planet.Active())DriveKeys={};
    if(PrismVerify::Active())PrismVerify::Tick(*this);
    else Handle(dt);
#if WITH_EDITOR
    if(QA||FastQA||Capture)Test(dt);
#endif
    if(!Page){
        PhaseAge+=dt;
        if(InFilm())ReelTick(dt);
        else if(J.PhaseId==PP7::Safing){if(drawingPower)TickReserve(wall);}
        else Activity(dt);
    }
    if(Scene>0)SceneTick(dt);
    UpdateEcho(dt);
    Mix(dt);
}
