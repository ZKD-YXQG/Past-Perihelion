#include "PPShip.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
// Opt-in developer smoke test running in the actual game world, using the real pawn,
// aim queries, hold/release callbacks, blocking collision and walking component.
void APPPilot::VerifyTick(float Delta){
    if(VerifyPhase<0)return;VerifyClock+=Delta;
    auto Fail=[this](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("PP_SMOKE_FAIL phase=%d reason=%s"),VerifyPhase,Why);
        VerifyPhase=-1;FPlatformMisc::RequestExitWithStatus(false,7);
    };
    auto Next=[this](){VerifyPhase++;VerifyClock=0;};
    auto Shot=[](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("PPShots"))){
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name),false,false,false,FIntRect(),true);
        }
    };
    APPShip* S=Ship(); if(!Controller||!Camera||!S){if(VerifyClock>8)Fail(TEXT("no ship/controller/camera"));return;}
    auto Aim=[this](FVector At){Controller->SetControlRotation((At-Camera->GetComponentLocation()).Rotation());};
    auto Place=[this,S](FVector L){SetActorLocation(S->GetActorLocation()+L,false,nullptr,ETeleportType::TeleportPhysics); GetCharacterMovement()->StopMovementImmediately();};
    const FVector Gen=S->Position(-40,-255,124),Pad=S->Position(352,193,128);
    static bool Replaying=false;
    if(Replaying && VerifyPhase==0){
        if(VerifyClock<1)return;
        if(Wake!=EWake::Waiting || S->Stage()!=ERepairStage::Dark || S->bLinked){Fail(TEXT("replay did not reset"));return;}
        UE_LOG(LogTemp,Display,TEXT("PP_SMOKE_PASS: repair loop and replay reset"));
        VerifyPhase=-1;FPlatformMisc::RequestExitWithStatus(false,0);return;
    }
    switch(VerifyPhase){
    case 0:
        if(VerifyClock<3.25f)return;
        if(Wake==EWake::Waiting){
            Answer();if(S->bLinked){Fail(TEXT("early radio"));break;}
            PressUse();if(bHeld){Fail(TEXT("input before wake"));break;}
            Shot(TEXT("Choice.png"));
            Next();VerifyPhase=11;break;
        }
        if(FVector::Dist2D(GetActorLocation(),S->Position(-515,0,0))>90){Fail(TEXT("unexpected spawn"));break;}
        Shot(TEXT("FirstLight-Arrival.png"));Next();break;
    case 11:{
        if(VerifyClock<.5f)return;
        const bool Female=FParse::Param(FCommandLine::Get(),TEXT("PPFemale"));
        if(Female){WakeFemale();WakeMale();}else{WakeMale();WakeFemale();}
        if(Wake!=(Female?EWake::Female:EWake::Male) || FMath::Abs(GetActorLocation().Y-(Female?65:-65))>2){Fail(TEXT("selection"));break;}
        UE_LOG(LogTemp,Display,TEXT("PP_WAKE_OK female=%d"),Female);
        VerifyPhase=0;VerifyClock=0;break;}
    case 1:
        if(VerifyClock<.35f)return;
        Place(FVector(230,193,89));Aim(Pad);
        Aim(Pad);if(AimTarget()!=2){Fail(TEXT("hatch panel cannot be targeted"));break;}
        PressUse();ReleaseUse();
        if(S->Stage()!=ERepairStage::Dark){Fail(TEXT("interlock bypassed"));break;}
        Place(FVector(235,0,89));Controller->SetControlRotation(FRotator::ZeroRotator);Next();break;
    case 2:
        AddMovementInput(FVector::ForwardVector,1);
        if(VerifyClock<1.4f)return;
        if(const double X=(GetActorLocation()-S->GetActorLocation()).X;X<285||X>385){Fail(TEXT("closed hatch does not block actual walking"));break;}
        Place(FVector(-40,-125,89));Aim(Gen);Next();break;
    case 3:
        Aim(Gen);if(AimTarget()!=1){Fail(TEXT("generator cannot be targeted"));break;}PressUse();Next();break;
    case 4:
        if(VerifyClock<.3f)return;
        ReleaseUse();if(S->Stage()!=ERepairStage::Dark || S->Progress()!=0){Fail(TEXT("release did not cancel repair"));break;}
        PressUse();Next();break;
    case 5:
        if(VerifyClock<1.4f)return;
        ReleaseUse();if(S->Stage()!=ERepairStage::Powered){Fail(TEXT("generator repair failed"));break;}
        Place(FVector(230,193,89));Aim(Pad);Next();break;
    case 6:
        Aim(Pad);if(AimTarget()!=2){Fail(TEXT("powered hatch cannot be targeted"));break;}
        PressUse();S->UpdateUse(2,2);ReleaseUse();
        if(S->Stage()!=ERepairStage::Powered){Fail(TEXT("radio bypass"));break;}
        Answer();if(!S->bLinked){Fail(TEXT("radio link"));break;}
        Shot(TEXT("Radio.png"));PressUse();Next();break;
    case 7:
        if(VerifyClock<2.f)return;
        ReleaseUse();if(S->Stage()!=ERepairStage::HatchOpen){Fail(TEXT("hatch repair failed"));break;}
        Place(FVector(208,0,89));Controller->SetControlRotation(FRotator::ZeroRotator);Next();break;
    case 8:
        AddMovementInput(FVector::ForwardVector,1);
        if(S->Stage()==ERepairStage::Safe){
            Controller->SetControlRotation(FRotator(1,-76,0));Next();
        }else if(VerifyClock>6)Fail(TEXT("did not walk through repaired hatch into room"));
        break;
    case 9:
        if(VerifyClock<.45f)return;
        Shot(TEXT("FirstLight-Observation.png"));Next();break;
    case 10:
        if(VerifyClock<.45f)return;
        ToggleView();
        if(!bClearView){Fail(TEXT("view toggle"));break;}
        Place(FVector(840,-236,89));Controller->SetControlRotation(FRotator(0,-80,0));
        VerifyPhase=12;VerifyClock=0;break;
    case 12:
        if(VerifyClock<.7f)return;
        Shot(TEXT("Icefield.png"));VerifyPhase=28;VerifyClock=0;break;
    case 28:
        if(VerifyClock<.4f)return;
        Place(FVector(956,-291,89));Controller->SetControlRotation(FRotator(3,-34,0));Next();break;
    case 29:
        if(VerifyClock<.6f)return;
        Shot(TEXT("WindowEdge.png"));VerifyPhase=13;VerifyClock=0;break;
    case 13:
        if(VerifyClock<.5f)return;
        if(S->bSurveyed || S->bOutside){Fail(TEXT("initial airlock"));break;}
        Place(FVector(1225,-173,89));Controller->SetControlRotation(FRotator(0,-90,0));Next();break;
    case 14:
        AddMovementInput(FVector(0,-1,0),1);
        if(VerifyClock<.93f)return;
        if(GetActorLocation().Y<-340 || S->bAirlock){Fail(TEXT("sealed door"));break;}
        Answer();if(!S->bAirlock){Fail(TEXT("airlock unlock"));break;}Next();break;
    case 15:
        AddMovementInput(FVector(0,-1,0),1);
        if(GetActorLocation().Y<-1520){
            if(!S->bOutside || GetActorLocation().Z<9800){Fail(TEXT("surface walk"));break;}
            Controller->SetControlRotation(FRotator(9,124,0));Next();
        }else if(VerifyClock>8)Fail(TEXT("exterior blocked"));
        break;
    case 16:
        if(VerifyClock<.6f)return;
        Shot(TEXT("Airlock.png"));VerifyPhase=25;VerifyClock=0;break;
    case 25:
        if(VerifyClock<.55f)return;
        ToggleView();Controller->SetControlRotation(FRotator(0,-90,0));Tool();
        if(Wake==EWake::Male?!Rover:!bScanning){Fail(TEXT("role tool start"));break;}
        Next();break;
    case 26:
        if(Rover)Forward(1);
        if(VerifyClock<1.1f)return;
        if(Rover && (FVector::Dist2D(GetActorLocation(),ViewPosition())<220 || ViewPosition().Z<9700)){Fail(TEXT("rover motion"));break;}
        Shot(TEXT("Specialty.png"));Next();break;
    case 27:
        if(VerifyClock<.48f)return;
        Tool();if(Rover||bScanning||Camera->GetAttachParent()!=GetRootComponent()){Fail(TEXT("role tool release"));break;}
        UE_LOG(LogTemp,Display,TEXT("PP_TOOL_PASS"));
        ToggleView();VerifyPhase=17;VerifyClock=0;break;
    case 17:
        if(VerifyClock<.4f)return;
        Answer();if(S->bSurveyed){Fail(TEXT("distant pickup"));break;}
        Place(FVector(-820,-4350,APPShip::Height(-820,-4350)+97));
        Controller->SetControlRotation(FRotator(5,92,0));Next();break;
    case 18:
        if(VerifyClock<.65f)return;
        Shot(TEXT("Impact.png"));Next();break;
    case 19:
        if(VerifyClock<.45f)return;
        Place(FVector(-5700,-1650,APPShip::Height(-5700,-1650)+102));
        Controller->SetControlRotation(FRotator(10,32,0));Next();break;
    case 20:
        if(VerifyClock<.55f)return;
        Shot(TEXT("Stern.png"));Next();break;
    case 21:
        if(VerifyClock<.5f)return;
        Place(FVector(-1320,-2590,APPShip::Height(-1320,-2590)+95));
        Controller->SetControlRotation(FRotator(0,90,0));ToggleView();Next();break;
    case 22:
        if(VerifyClock<.6f)return;
        Shot(TEXT("Beacon.png"));Answer();
        if(!S->bSurveyed){Fail(TEXT("recorder pickup"));break;}
        Next();break;
    case 23:
        if(VerifyClock<.45f)return;
        Place(FVector(1225,-1140,APPShip::Height(1225,-1140)+94));
        Controller->SetControlRotation(FRotator(0,90,0));Next();break;
    case 24:
        AddMovementInput(FVector(0,1,0),1);
        if(GetActorLocation().Y>-185){
            if(S->bOutside || !S->bSurveyed){Fail(TEXT("return state"));break;}
            UE_LOG(LogTemp,Display,TEXT("PP_EVA_PASS: sealed door, walked out, signal range, recovery and reentry"));
            Replaying=true;VerifyPhase=-1;Replay();
        }else if(VerifyClock>6)Fail(TEXT("cannot reenter"));
        break;
    }
}
#endif










