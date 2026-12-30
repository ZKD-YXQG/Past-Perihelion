// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PrismLexicon.h"
#include "PrismGathering.h"
#include "PPShip.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void APrismPawn::Act(int32 op,int32 arg,int32 aux){
    namespace U=PrismUI;
    namespace P=PP7;
    auto& s=J.S;
    auto dismiss=[&](){Open(U::Closed);};
    auto plan=[&](int32 n){Pace=n;if(Pace)LastPace=Pace;};
    auto model=[&](P::Result rc){
        if(!Feedback(rc))return false;
        if(auto* rec=s.Entry(0))Tell(EosText::LogLine(*rec,J),false,2.8f);
        return true;
    };
    if(op==U::Nothing)return;
    if(Surface())LastClock=-1;
    // Avoid a generic click layered on top of a physical operation.
    switch(op){
        case U::PickPage:case U::Close:case U::Speed:case U::SelectSite:case U::PickUnit:
        case U::InspectGate:case U::View:case U::ViewCrew:case U::Heat:case U::ToggleLocale:
        case U::WorksLayer:case U::WorksMark:case U::WorksAdjust:case U::PickDeck:case U::ToggleCaptions:case U::ToggleAuto:case U::TrialHeat:case U::SetAudio:case U::VideoMode:case U::TextPreset:case U::LogAdvance:
        case U::SetFrames:case U::SetPreset:case U::Offer:case U::Chat:case U::AutoPolicy:
            if(Uptime-InputPulse>.092f)Sound(TEXT("P7_Click"),.318f);
            break;
        default:break;
    }
    InputPulse=Uptime;
    switch(op){
        case U::SettingsTab:if(Page==U::Settings)SettingsGroup=FMath::Clamp(arg,0,2);break;
        case U::ToggleLocale:PPText::Toggle();RefreshFiles();ToastTime=0;break;
        case U::PickPage:if(arg!=U::Router||(InPrism()&&AtGate()&&s.LinkReady(Gate)==P::Accepted))Open(arg);break;
        case U::WorksLayer:
            if(Page==U::Works&&arg>=0&&arg<7)ShowWorks(arg,-1);
            break;
        case U::WorksMark:
            if(Page==U::Works)ShowWorks(WorkMode,arg);
            break;
        case U::WorksAdjust:
            if(Page==U::Works)AdjustWorks(arg);
            break;
        case U::PickDeck:
            if(Page==U::DeckRegister&&arg>=0&&arg<180)DeckIndex=arg;
            break;
        case U::Close:Back();break;
        case U::Resume:Back();break;
        case U::Quit:Open(U::Exit);break;
        case U::ConfirmExit:
            if(Campaign()&&!s.Finish)Stamp();
            UKismetSystemLibrary::QuitGame(this,GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);break;
        case U::Archive:
            CloseReel();CinemaMode(false);
            UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,TEXT("Helmet"));break;
        case U::QuickMeridian:
            if(!Campaign()){
                if(Occupied[4]&&!arg)ReadSlot(4);
                else if(Occupied[4]){NextSignal=true;Open(U::Fresh);}
                else BeginMeridian(true);
            }
            break;
        case U::NextMeridian:
            if(s.Finish==P::Shelter||s.Finish==P::PassageSouth){
                if(Occupied[4]){NextSignal=true;Open(U::Fresh);}
                else BeginMeridian(false);
            }
            break;
        case U::MeridianAct:
            if(!Page&&J.Planet.Active())MeridianCommand(arg,aux);
            break;
        case U::MeridianControl:
            if(!Page&&J.Planet.Active())MeridianCommand(M11::Orders+arg,aux);
            break;
        case U::NewStory:case U::Landing:case U::RestartChapter:
            NextSignal=false;
            DirectStart=op!=U::NewStory;
            if(Occupied[0])Open(U::Fresh);else StartRun(DirectStart);
            break;
        case U::AcceptFresh:if(NextSignal)BeginMeridian(!Campaign());else StartRun(DirectStart);break;
        case U::Home:Open(U::Retire);break;
        case U::AcceptRetire:if(!s.Finish)Stamp();Go(P::Atrium);break;
        case U::PickLoad:case U::ContinueSlot:ReadSlot(op==U::ContinueSlot?0:arg);break;
        case U::PickSave:
            Slot=arg;if(Slot<1||Slot>3)break;
            if(Occupied[Slot])Open(U::Overwrite);else if(StoreSlot(Slot))Back();break;
        case U::ConfirmSave:if(StoreSlot(Slot)){Back();if(Page==U::Save)Back();}break;
        case U::SetPreset:
            Quality=FMath::Clamp(arg,0,3);
            if(auto* settings=UGameUserSettings::GetGameUserSettings()){
                settings->SetOverallScalabilityLevel(Quality);
                settings->ApplyNonResolutionSettings();
            }
            if(Handheld)ApplyTabletScale();
            SaveSettings(true);
            break;
        case U::SetFrames:
            FrameLimit=arg;
            if(auto* settings=UGameUserSettings::GetGameUserSettings()){
                settings->SetFrameRateLimit(float(arg));settings->ApplyNonResolutionSettings();
            }SaveSettings(true);break;
        case U::SetAudio:
            if(aux)MusicLevel=FMath::Clamp(MusicLevel+arg,0,10);
            else VolumeLevel=FMath::Clamp(VolumeLevel+arg,0,10);
            SetSound();SaveSettings();break;
        case U::ToggleAuto:bPauseOnNotice=!bPauseOnNotice;SaveSettings();break;
        case U::FlightAid:TapAssist=!TapAssist;SaveSettings();break;
        case U::Briefing:HelpOnStart=!HelpOnStart;SaveSettings();break;
        case U::ToggleCaptions:
            PPText::SetMovieCaptions(!PPText::MovieCaptions());
            CaptionToolsUntil=Uptime+2.8f;
            break;
        case U::TextPreset:InkSize=FMath::Clamp(arg,0,2);SaveSettings();break;
        case U::VideoMode:MoviePlan=FMath::Clamp(arg,0,2);SaveSettings();break;
        case U::ReadLog:if(InFilm()&&MediaBad)BeginTranscript();break;
        case U::LogAdvance:
            if(InFilm()&&Reading&&!Page){
                const int32 row=FMath::Max(0,LogStart+(arg>0?3:-3));
                if(const auto* cue=EosText::LogCue(P::ReelOf(J.PhaseId),row)){
                    LogStart=row;MediaTime=cue->A;Stamp();
                }else if(arg>0)EndReel();
            }
            break;
        case U::SkipClip:if(InFilm())EndReel();break;
        case U::RetryClip:if(InFilm()){CloseReel();BeginReel(true);}break;
        case U::SkipEcho:
            if(Detecting()){PhaseAge=8.81f;VoiceCues|=7;ClearEcho();}
            break;
        case U::Inspect:
            if(Detecting()){PhaseAge=8.81f;VoiceCues|=7;ClearEcho();}
            if(J.TestSystem(arg)){
                FeedbackTime=.48f;
            }break;
        case U::Depart:
            if(J.ReadyForDeparture())Go(P::Pilotage);
            else Tell(PP_WORD("等待三项检查完成。","Wait for all three checks to complete."),true);
            break;
        case U::Chart:if(J.PhaseId==P::Destination)Go(P::Handoff);break;
        case U::Standby:if(J.PhaseId==P::Handoff)Go(P::RingFilm);break;
        case U::PilotCamera:
            if(J.IsFlight()){
                PilotPlan=!PilotPlan;
                EyeOffset=EyeTilt=0;ManualView=false;FreshLook=true;
                DollyGoal=Dolly=1.f;
            }
            break;
        case U::RetryBurn:if(J.Emergency()){++J.Retries;J.Change(P::LastBurn);PhaseAge=0;ResetEcho(false);}break;
        case U::SetLatch:
            if(J.PhaseId==P::Safing&&!J.Console.Closing&&(arg==0||arg==1)&&!(J.Interlocks&(1<<arg))){
                J.Interlocks|=1<<arg;Sound(TEXT("P7_Lock"),.6f);FeedbackTime=.54f;Stamp();
            }break;
        case U::Shutdown:
            if(J.PhaseId==P::Safing&&J.Interlocks==3&&!J.Console.Closing){
                J.Console.Close();ClearEcho();Sound(TEXT("P7_Cut"),.73f);
            }
            break;
        case U::Boot:if(J.PhaseId==P::SelfCheck&&PhaseAge>4.31f){J.S.Start(J.Impact().Shelf(),J.Rank);Go(P::Field);}break;
        case U::FastForward:if(J.PhaseId==P::SelfCheck){PhaseAge=8.19f;VoiceCues|=16;}break;
        case U::Speed:
            if(Surface()&&!Page&&s.Started&&!s.Finish)plan(arg<0?(Pace?0:LastPace):arg);
            break;
        case U::SelectSite:if(Surface()&&P::ValidSite(arg))MoveTo(arg);break;
        case U::DismissSite:LockToSite=false;Selected=-1;Follow=-1;StationFold=false;break;
        case U::PickUnit:if(P::ValidUnit(arg)){Unit=arg;Choice=arg;FeedbackTime=.39f;}break;
        case U::ViewCrew:if(P::ValidHuman(arg)){Open(U::Crew);Choice=arg;}break;
        case U::JackIn:DriveRig(arg);break;
        case U::JackOut:LeaveRig(false);break;
        case U::ConnectTool:
            if(Remote>=0&&RigGap()<153.f&&FMath::Abs(RigOffset())<23.f&&FMath::Abs(RigSpeed)<11.f)LeaveRig(true);
            break;
        case U::FlightCam:FlightCamera=s.AirTime>0&&!FlightCamera;Follow=-1;break;
        case U::FocusAgent:
            if(arg<3&&arg!=s.First&&!s.Intact(P::Passage)){Feedback(P::CutOff);break;}
            if(P::ValidUnit(arg)){
                Unit=arg;Follow=arg;FlightCamera=false;MapAngle=CamAngle=0;Selected=-1;MapZoom=.286f;FeedbackTime=.61f;
                if(Page)dismiss();
            }break;
        case U::ScanSector:
            if(RelayPending()&&Selected==P::Switchyard&&!P::ValidHuman(Unit)){Feedback(P::NoCrew);break;}
            if(Surface()&&P::ValidSite(Selected)&&model(P::ScoutTo(s,Unit,Selected))){
                if(!Pace)plan(1);
                Tell(Selected==P::Switchyard&&P::ValidHuman(Unit)&&s.On(P::Switchyard)?
                    PP_WORD("已派人去合上发电机隔离开关。","Crew sent to close the generator breaker."):
                    PP_WORD("勘察已开始。画面将沿途更新。","Survey dispatched. Updating the map along the route."));
                LastClock=-1;Stamp();
            }break;
        case U::Work:
            if(Surface()&&P::ValidSite(Selected)&&!Located(Selected)&&Selected!=P::Switchyard){
                Tell(PP_WORD("先安排勘察。","Survey this echo first."),true);break;
            }
            if(Surface()&&P::ValidSite(Selected)&&model(s.Send(Unit,Selected,arg,RunningLoop))){
                if(!Pace)plan(1);
                StageHint=0;
                const auto next=Preferred(Selected);if(next>=0)Unit=next;
                Stamp();
            }break;
        case U::Recall:if(model(s.Recall(arg)))Stamp();break;
        case U::Repeat:RunningLoop=!RunningLoop;break;
        case U::ToggleStation:
            if(P::ValidSite(Selected)&&model(s.SetStation(Selected,s.D[Selected].Offline!=0)))Stamp();break;
        case U::Heat:if(model(s.SetHeat(arg)))Stamp();break;
        case U::TrialHeat:
            if(Page==U::ForecastPanel&&arg>=0&&arg<=2){TestHeat=arg;FeedbackTime=.33f;}
            break;
        case U::AdoptHeat:
            if(Page==U::ForecastPanel&&arg==TestHeat&&model(s.SetHeat(arg))){Stamp();Back();}
            break;
        case U::Wake:{
            const bool first=!s.Started;
            if(model(s.Wake(arg))){
                Unit=arg;Sound(TEXT("P7_Awake"),.71f);Stamp();dismiss();
                if(first){
                    Pace=0;Selected=-1;Follow=-1;
                    if(Tutorial){Tutorial=false;Open(U::Help);}
                }else if(const int32 scene=P::AfterRevival(s)){
                    // An early corridor repair can precede the second wake.
                    Open(U::Editorial);Slide=scene;
                }
            }break;}
        case U::Drone:
            if(model(s.Fly(Selected))){if(!Pace)plan(1);Stamp();Sound(TEXT("P7_Thrust"),.55f);}
            break;
        case U::EnterCore:
            if(!s.Started||s.Finish||s.Command)break;
            if(P::ValidGate(arg)){BindGate(arg,true);}
            else{Stamp();Go(P::Lattice);}
            break;
        case U::InspectGate:
            if(!P::ValidGate(arg))break;
            if(s.Has(arg)){
                Gate=arg;Tell(PP_WORD("通道已连接，可在机房查看状态。","Link restored. Inspect it in the vault."));
            }else if(s.LinkReady(arg)!=P::Accepted){
                if(InPrism()){Go(P::Field);}else dismiss();
                MoveTo(P::Link[arg]);Feedback(s.LinkReady(arg));
            }else{dismiss();BindGate(arg,true);}
            break;
        case U::GoPortal:
            if(P::ValidGate(arg)&&InPrism()){BindGate(arg,false);Sound(TEXT("P7_Way"),.51f);}
            break;
        case U::TapNode:if(Page==U::Router){Grid.Press(arg);Blink=.29f;Sound(TEXT("P7_Turn"),.53f,1.f+arg*.119f);}break;
        case U::TipNode:
            if(Page==U::Router&&!Grid.Ready()){Grid.Press(Grid.Hint());Blink=.29f;Sound(TEXT("P7_Turn"),.55f);}break;
        case U::ResetNode:Grid.Begin(Gate);break;
        case U::Rebuild:
            if(Page==U::Router&&Grid.Ready()&&model(s.Connect(Gate))){
                dismiss();Sound(TEXT("P7_Link"),.799f);Stamp();Blink=1.16f;MoveToGate=false;ReachGate=false;
                StageHint=0;PathPhase=-1.69f;
            }break;
        case U::LeaveCore:Go(P::Field);Pace=0;Selected=-1;Follow=-1;MoveTo(P::Berths,true);Selected=-1;Stamp();break;
        case U::PickVote:if(arg>=0&&arg<P::Charters){Proposal=arg;Choice=0;}break;
        case U::ConfirmVote:case U::Override:{
            const auto rc=s.Enact(Proposal,op==U::Override);
            if(rc==P::NoVote){Choice=1;Tell(EosText::Denied(rc),true);}
            else if(model(rc)){dismiss();Stamp();}
            break;}
        case U::PickCell:if(Page==U::SwitchRoom&&arg>=0&&arg<3&&arg!=Bank){SetCell(arg);Sound(TEXT("P7_Scan"),.45f);}break;
        case U::RouteCell:
            if(Page==U::SwitchRoom&&!s.Spent(Bank)&&(arg==1||arg==2)){BusRoute=arg;FeedbackTime=.41f;}
            break;
        case U::FlipContact:
            if(Page==U::SwitchRoom&&s.Access(Bank)==P::Accepted&&arg>=0&&arg<4){
                Contacts^=1<<arg;
                FeedbackTime=.31f;
                if(Poles.IsValidIndex(arg))Spot(TEXT("P7_Turn"),Poles[arg]->GetComponentLocation(),.69f,1.09f-.094f*arg);
            }break;
        case U::CloseBus:
            if(Page==U::SwitchRoom&&arg==Bank&&aux==BusRoute&&model(s.Transfer(Bank,BusRoute,Contacts))){
                PowerFlash=1.46f;Sound(TEXT("P7_Link"),.81f,.77f);Stamp();
            }break;
        case U::Offer:Open(U::ChooseLina);break;
        case U::AssignLina:
            if(model(s.SetCompanion(true))){
                Sound(TEXT("P7_Awake"),.58f);dismiss();Stamp();Open(U::Talk);Slide=0;
            }break;
        case U::LinaOff:
            if(model(s.SetCompanion(false))){dismiss();Stamp();}break;
        case U::AutoPolicy:
            if(s.Lina){s.Auto=!s.Auto;Stamp();}break;
        case U::Chat:
            if(!s.Lina)break;
            if(Page!=U::Talk){Open(U::Talk);Slide=s.Conversed?1:0;}
            else{Slide=arg;if(arg>0){s.Conversed|=1<<arg;Stamp();}}
            break;
        case U::Decide:{
            if(!s.Command)break;
            const int32 issue=s.Command;
            if(model(s.Resolve(arg==0))){
                dismiss();Stamp();
                if(issue==P::LastWatch){plan(0);Open(U::Ending);}
                else if(StageHint==1){StageHint=0;plan(0);}
            }break;}
        case U::Destination:
            PendingEnding=arg;
            if(Feedback(s.Ending(PendingEnding)))Open(U::EndConfirm);break;
        case U::CommitEnding:
            if(!s.Finish){
                Stamp();
                if(Feedback(s.Complete(PendingEnding))){Pace=0;Theme(5);PageAge=0;QuietHUD=false;CastOff();}
            }break;
        case U::EndShot:if(Coda()){CodaAge=15.f;PageAge=0;Buttons.Reset();KeyButton={};Down={};Inhibit=.248f;}break;
        case U::ReplayShot:
            if(Coda()&&Page==U::EndConfirm)CastOff();
            else if(Page==U::Crew&&J.PhaseId==P::Field&&!s.Finish&&!s.Command&&Remote<0){
                // Play the latest unlocked staging without repeating a wake,
                // charging resources or changing work in progress.
                if(const int32 scene=P::AfterRevival(s)){
                    dismiss();Open(U::Editorial);Slide=scene;
                    Sound(TEXT("P7_Click"),.318f);
                }
            }
            break;
        case U::FocusHome:
            if(Page)dismiss();TaskHint();break;
        case U::Zoom:AdjustSurvey(MapZoom*(arg<0?.787f:1.261f),MapAngle);break;
        case U::ResetMap:LockToSite=false;Follow=-1;FlightCamera=false;Selected=-1;MapZoom=1;MapAngle=0;Center={0,-8200};break;
        case U::Visibility:QuietHUD=!QuietHUD;break;
        case U::View:Tactical=(Tactical+1)%3;break;
        case U::PageLog:if(Page==U::Help)Slide=FMath::Clamp(Slide+arg,0,2);else Sheet=FMath::Max(0,Sheet+arg);break;
        case U::Fold:StationFold=!StationFold;break;
        case U::IntroNext:
            if(Page==U::Help){
                if(++Slide>=3){if(Surface()){dismiss();TaskHint();}else Back();}
                else PageAge=0;
            }else if(Page==U::Editorial)dismiss();
            break;
        case U::ReadCover:if(Page==U::Help){if(Surface()){dismiss();TaskHint();}else Back();}break;
        case U::Hint:TaskHint();break;
        case U::Project:if(P::ValidSite(arg)){if(Page)dismiss();MoveTo(arg);}break;
        default:break;
    }
}
