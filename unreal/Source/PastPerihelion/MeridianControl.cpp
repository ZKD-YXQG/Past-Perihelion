// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "MeridianText.h"
#include "PrismLexicon.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APrismPawn::BeginMeridian(bool quick){
    const bool south=!quick&&J.S.Finish==PP7::PassageSouth;
    const int leader=quick?0:J.S.First;
    const bool lina=!quick&&J.S.Lina;
    const int parts=quick?14:FMath::RoundToInt(J.S.Metal);
    const int rapport=quick?54:FMath::RoundToInt(J.S.Trust);
    const int shore=J.Shore,rank=J.Rank;
    J={};J.Shore=shore;J.Rank=rank;
    if(quick)J.BeginVoyage(FGuid::NewGuid().A);
    J.Planet.Start(south,leader,lina,parts,rapport);
    Pace=0;Follow=-1;Selected=-1;Tutorial=false;ActiveAge=0;NextSignal=false;
    Go(PP7::Meridian);
    Sound(TEXT("P7_Lock"),.42f,.84f);
}
int32 APrismPawn::MeridianTheme()const{
    const auto& n=J.Planet;
    if(n.Stage==M11::Transfer)return 9;
    if(n.Stage==M11::Workshop||n.Stage==M11::Hail)return 8;
    return 10;
}
float APrismPawn::FittingProgress()const{
    // Native playback time. Loaded saves already own their completed joints.
    constexpr float duration[]={5.46f,3.71f,3.56f,4.09f};
    return FitSequence<0||FitSequence>=4?1.f:FMath::Clamp(SwitchAge/duration[FitSequence],0.f,1.f);
}
void APrismPawn::MeridianChanged(int32 before,bool save){
    auto& n=J.Planet;
    if(before!=n.Stage){
        LocalChart=MarkerSet=false;
        if(n.Driving())LoadLocalChart();
        FitSequence=before==M11::Hail&&n.Stage==M11::Workshop?0:-1;
        QuietHUD=false;PlanetAge=0;SwitchAge=0;DailyAge=0;DriveKeys={};ChartEntry=-1;MeridianSeat=false;MeridianCue=0;FeedbackCode=0;EyeOffset=EyeTilt=0;Dolly=DollyGoal=1.f;ManualView=false;FreshLook=true;
        WasHeld=true;Buttons.Reset();KeyButton={};Down={};Hover={};HoldTime=0;Inhibit=.218f;MeridianHold=false;
        if(n.Stage==M11::Globe&&before==M11::Docket&&n.Completed()){
            FocusTab=3;ActiveTech=n.Answered()?2:0;
        }
        if(n.Stage==M11::Globe&&before!=M11::Docket){
            FocusTab=0;AimDistrict=n.Site;ActiveTech=0;MapRange=1;MapPan=0;
            MapYaw=M11::Atlas[n.Site].Longitude-24.f;MapTilt=M11::Atlas[n.Site].Latitude*.73f;
            MapScale=1;
        }
        if(before<0){
            DriveLatch=0;FeedbackCode=0;MeridianCue=0;ScanKey=0;
            if(n.Stage==M11::Docket){MapYaw=M11::Atlas[n.Site].Longitude;MapTilt=0;MapRange=MapScale=1;}
        }
        Theme(MeridianTheme());
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_STAGE %d day=%d site=%d online=%d"),n.Stage,n.Day,n.Site,n.Online());
    }
    if(save)Stamp();
}
void APrismPawn::MeridianCommand(int32 op,int32 arg){
    auto& n=J.Planet;
    const int before=n.Stage;
    if(op>=M11::Orders){
        switch(op-M11::Orders){
            case MeridianText::OpenChart:ShowLocalChart(!LocalChart);return;
            case MeridianText::SetAnchor:if(LocalChart)DropMarker();return;
            case MeridianText::ClearAnchor:MarkerSet=false;break;
            case MeridianText::ScaleChart:
                if(LocalChart)ChartGain=FMath::Clamp(ChartGain+.5f*arg,1.f,3.f);
                return;
            case MeridianText::Camera:
                if(n.Driving()||n.Stage==M11::Transfer){
                    MeridianSeat=!MeridianSeat;EyeOffset=EyeTilt=0;Dolly=DollyGoal=1.f;ManualView=false;FreshLook=true;
                }
                break;
            case MeridianText::PlotLink:
                if(n.OnMap()&&!n.Nearby(n.Site)){
                    const int hop=n.FirstHop(n.Site);
                    if(hop>=0){MeridianCommand(M11::Focus,hop);return;}
                }
                return;
            case MeridianText::Desk:
                FocusTab=FMath::Clamp(arg,0,5);ChartEntry=-1;SwitchAge=0;
                if(FocusTab==4){
                    ChartEntry=n.Service(n.Site);
                    if(ChartEntry<0&&n.Took==n.Site)ChartEntry=n.Car.Frame;
                    if(ChartEntry<0)ChartEntry=M11::Atlas[n.Site].Pilot;
                }
                break;
            case MeridianText::Sense:
                if(!n.Driving()||n.Car.Ping>0.f)return;
                {
                    const bool map=n.NeedsEcho();
                    auto pulse=n.Apply(M11::Sweep);
                    if(pulse!=M11::Ok){Tell(MeridianText::Deny(pulse),true);return;}
                    if(map){Stamp();MeridianCue=1.67f;FeedbackCode=4;}
                    Sound(TEXT("P7_Scan"),.264f,n.Car.Frame==M11::Petrel?.681f:1.04f);
                }
                return;
            case MeridianText::Lean:MapRange=FMath::Clamp(MapRange+.1f*arg,.78f,1.65f);break;
            case MeridianText::ResetPlot:
                MapRange=1;AimDistrict=n.Site;MapPan=0;EyeOffset=EyeTilt=0;Dolly=DollyGoal=1.f;ManualView=false;FreshLook=true;break;
            case MeridianText::Ledger:ChartEntry=FMath::Clamp(arg,0,M11::Fleet-1);break;
            case MeridianText::Broadcast:MeridianBroadcast();return;
            case MeridianText::ProjectPage:ActiveTech=FMath::Clamp(arg,0,2);SwitchAge=0;break;
            case MeridianText::TraceSample:{
                if(n.Stage!=M11::Globe||FocusTab!=5||arg<0||arg>1)return;
                const M11::Joint pair=M11::Coasts[M11::Alliance(n.Site)];
                const int station=arg?pair.Second:pair.First;
                const int craft=arg?pair.CraftB:pair.CraftA;
                MeridianCommand(M11::Focus,station);
                if((n.Online()&M11::Bit(station))&&!(n.Finds&n.Channel(craft)))MeridianCommand(M11::Field,craft);
                return;
            }
            case MeridianText::NextEvent:
                for(int i=1;i<=6;++i){
                    const int pick=(n.Site+i)%6;
                    if(n.Requested(pick)){MeridianCommand(M11::Focus,pick);return;}
                }break;
            default:return;
        }
        Sound(TEXT("P7_Click"),.236f);return;
    }
    if(Fitting()&&(op==M11::Adapt||op==M11::Manifest||op==M11::Lift))return;
    const auto result=n.Apply(op,arg);
    if(result!=M11::Ok){
        Tell(MeridianText::Deny(result),true,2.02f);return;
    }
    if(op==M11::Adapt)FitSequence=n.Build;
    else if(op==M11::Manifest)FitSequence=-1;
    switch(op){
        case M11::Focus:
            AimDistrict=n.Site;MapPan=0;FocusTab=0;SwitchAge=0;
            break;
        case M11::Lift:Sound(TEXT("P7_Thrust"),.42f,.76f);break;
        case M11::Helm:case M11::Recall:
            MarkerSet=false;LocalChart=false;
            MeridianSeat=false;EyeOffset=EyeTilt=0;Dolly=DollyGoal=1.f;ManualView=false;FreshLook=true;SwitchAge=0;FeedbackCode=0;MeridianCue=0;
            break;
        case M11::Route:ChartEntry=arg;SwitchAge=0;break;
        case M11::Research:SwitchAge=0;break;
        case M11::Commission:ActiveTech=arg;SwitchAge=0;break;
        case M11::Shift:
            DailyAge=0;
            if(n.Flag||n.Short){FeedbackCode=1;MeridianCue=4.f;}
            break;
        case M11::Listen:case M11::Adapt:case M11::Manifest:case M11::Vote:
            SwitchAge=0;break;
        default:break;
    }
    if(op==M11::Bind||op==M11::Adapt||op==M11::Vote||op==M11::Develop||op==M11::Research||op==M11::Pair)
        Sound(TEXT("P7_Lock"),.46f,.95f);
    else if(op!=M11::Lift)Sound(TEXT("P7_Click"),.248f);
    if(op==M11::Vote&&n.Answered())MeridianBroadcast();
    MeridianChanged(before,op!=M11::Focus&&op!=M11::Assist&&op!=M11::Manifest);
}
void APrismPawn::MeridianInput(float dt,int32 digit,bool active,bool drag,FVector2D delta){
    auto* pc=Cast<APlayerController>(GetController());if(!pc)return;
    auto tap=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    auto on=[&](FKey k){return pc->IsInputKeyDown(k);};
    auto& n=J.Planet;
    const float h=FMath::Max(1.f,float(Screen.Y));
    if(n.Driving()&&tap(EKeys::M)){ShowLocalChart(!LocalChart);return;}
    if(LocalChart){
        if(tap(EKeys::Tab)){ShowLocalChart(false);return;}
        if(tap(EKeys::RightMouseButton))MarkerSet=false;
        if(tap(EKeys::Home)||tap(EKeys::MiddleMouseButton))ChartGain=1.f;
        if(tap(EKeys::E)){ShowLocalChart(false);MeridianCommand(M11::Orders+MeridianText::Sense);return;}
        const int zoom=int(tap(EKeys::MouseScrollUp))-int(tap(EKeys::MouseScrollDown));
        if(zoom)ChartGain=FMath::Clamp(ChartGain+.5f*zoom,1.f,3.f);
        return;
    }
    if(tap(EKeys::H)){QuietHUD=!QuietHUD;return;}
    if(tap(EKeys::F1)){Open(PrismUI::Help);return;}
    const bool left=on(EKeys::A)||on(EKeys::Left);
    const bool right=on(EKeys::D)||on(EKeys::Right);
    const bool up=on(EKeys::W)||on(EKeys::Up);
    const bool down=on(EKeys::S)||on(EKeys::Down);
    const float across=float(right)-float(left),along=float(up)-float(down);
    if(n.Stage==M11::Workshop){
        if(digit>=0&&digit<(n.Build<3?2:3))MeridianCommand(n.Build<3?M11::Adapt:M11::Manifest,digit);
    }
    if(n.Stage==M11::Docket){
        if(digit==0||digit==1)MeridianCommand(M11::Vote,digit);
        return;
    }
    if(n.Stage==M11::Globe){
        if(digit>=0){MeridianCommand(M11::Focus,digit);return;}
        if(tap(EKeys::Tab)){MeridianCommand(M11::Field,M11::Atlas[n.Site].Pilot);return;}
        if(tap(EKeys::N)){MeridianCommand(M11::Shift);return;}
        if(tap(EKeys::Home)){MeridianCommand(M11::Orders+MeridianText::ResetPlot);return;}
        if(tap(EKeys::Q)||tap(EKeys::E)){
            const int previous[]={3,0,4,2,1,3},next[]={1,4,3,0,2,1};
            MeridianCommand(M11::Orders+MeridianText::Desk,tap(EKeys::Q)?previous[FocusTab]:next[FocusTab]);return;
        }
        if((active&&!Down.Op&&!WasHeld)||drag||across||along){
            AimDistrict=-1;
            MapYaw=FMath::UnwindDegrees(MapYaw+(active||drag?float(-delta.X*156./h):0)+across*dt*54.f);
            MapTilt=FMath::Clamp(MapTilt+(active||drag?float(delta.Y*116./h):0)+along*dt*45.f,-72.f,72.f);
        }
        const int notch=int(tap(EKeys::MouseScrollUp))-int(tap(EKeys::MouseScrollDown));
        if(notch)MapRange=FMath::Clamp(MapRange-.113f*notch,.78f,1.65f);
        return;
    }
    if(n.Stage!=M11::Transfer&&!n.Driving())return;
    if(tap(EKeys::G)){MarkerSet=false;MeridianCommand(M11::Assist);}
    if(tap(EKeys::V))MeridianCommand(M11::Orders+MeridianText::Camera);
    if(n.Driving()){
        if(tap(EKeys::Tab)&&n.Joined){MeridianCommand(M11::TakeMap);return;}
        if(tap(EKeys::R)){MeridianCommand(M11::Recall);return;}
        if(tap(EKeys::E))MeridianCommand(M11::Orders+MeridianText::Sense);
        if(n.Joined&&digit>=0&&digit<3&&digit!=n.Car.Frame){MeridianCommand(M11::Helm,digit);return;}
    }
    Gimbal(dt,drag,delta,false);
    if(active&&!Down.Op&&!WasHeld)ControlAxis+=FVector2D(Pointer.X-CursorStart.X,CursorStart.Y-Pointer.Y)/FMath::Max(42.,Screen.Y*.105);
    DriveKeys.Turn=FMath::Clamp(across+float(ControlAxis.X)+pc->GetInputAnalogKeyState(EKeys::Gamepad_LeftX),-1.f,1.f);
    DriveKeys.Gas=FMath::Clamp(along+float(ControlAxis.Y)+pc->GetInputAnalogKeyState(EKeys::Gamepad_LeftY),-1.f,1.f);
    DriveKeys.Climb=float(on(EKeys::SpaceBar)||on(EKeys::Gamepad_RightShoulder))-float(on(EKeys::C)||on(EKeys::Gamepad_LeftShoulder));
    DriveKeys.Stop=on(EKeys::LeftShift)||on(EKeys::RightShift)||(n.Car.Frame!=M11::Heron&&on(EKeys::SpaceBar));
    DriveKeys.Use=on(EKeys::F)||on(EKeys::Enter)||on(EKeys::Gamepad_FaceButton_Bottom)||(active&&Down.Op==PrismUI::MeridianTouch);
    if(active&&Down.Op==PrismUI::MeridianTouch){
        DriveKeys.Use=Down.Arg==0;DriveKeys.Climb=Down.Arg==2?1.f:Down.Arg==3?-1.f:DriveKeys.Climb;
        DriveKeys.Stop=Down.Arg==1;
    }
    if(active&&Down.Op==PrismUI::MeridianTouch&&Down.Arg==0)DriveKeys.Stop=true;
}
void APrismPawn::MeridianStep(float dt){
    if(LocalChart)return;
    auto& n=J.Planet;
    if(n.Driving()&&MarkerSet&&n.Car.Distance(MarkHere)<19.f){
        MarkerSet=false;
        Tell(PP_WORD("到达自定标记。","Waypoint reached."),false,2.7f);
    }
    PlanetAge+=dt;SwitchAge+=dt;DailyAge+=dt;
    MeridianCue=FMath::Max(0.f,MeridianCue-dt);
    const auto before=n.Stage,gate=n.Hop.Samples;
    const auto scan=n.Task();
    const bool latched=n.Car.Contact>0.f;
    if(n.Update(dt,DriveKeys,TapAssist&&n.Car.Cruise)){
        if(before==M11::Surface){
            ScanKey=int(scan);FeedbackCode=2;MeridianCue=5.8f;
            Sound(TEXT("P7_Lock"),.47f);
        }else Sound(TEXT("P7_Thrust"),.21f,.76f);
        MeridianChanged(before,true);
    }else if(scan==M11::Escort&&!n.Rider){
        Stamp();
    }else if(gate!=n.Hop.Samples){
        MeridianCue=2.3f;FeedbackCode=3;
        if(n.Hop.Cleared&(n.Hop.Samples^gate))Sound(TEXT("P7_Lock"),.28f);
        Stamp();
    }else if(!latched&&n.Car.Contact>0)Sound(TEXT("P7_Click"),.2f);
}
