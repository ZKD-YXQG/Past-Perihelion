// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#if WITH_EDITOR
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "PPShip.h"
#include "PrismClearance.h"
#include "PrismScenario.h"
#include "PrismLexicon.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"

void APrismPawn::Test(float dt){
    namespace P=PP7;namespace U=PrismUI;
    auto& s=J.S;
    ++TickCount;StepTime+=dt;
    auto fail=[&](const TCHAR* at){
        UE_LOG(LogTemp,Error,TEXT("PRISM_FAIL %s check=%d page=%d phase=%d t=%d"),at,Check,Page,J.PhaseId,s.Clock);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    auto pass=[&](){
        UE_LOG(LogTemp,Display,TEXT("PRISM_PASS frame=%d tests=%d phase=%d t=%d"),TickCount,Check,J.PhaseId,s.Clock);
        FPlatformMisc::RequestExitWithStatus(false,0);
    };
    auto still=[&](const TCHAR* file){
        if(FParse::Param(FCommandLine::Get(),TEXT("NullRHI")))return;
        FString folder=TEXT("Prism");
        FParse::Value(FCommandLine::Get(),TEXT("Gallery="),folder);
        folder=FPaths::GetCleanFilename(folder);
        const auto base=FPaths::ProjectSavedDir()/TEXT("Screenshots")/folder;
        IFileManager::Get().MakeDirectory(*base,true);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(base/(FString(file)+TEXT(".png"))),false,false,false,FIntRect(),true);
        UE_LOG(LogTemp,Display,TEXT("PRISM_STILL %s page=%d phase=%d"),file,Page,J.PhaseId);
    };
    if(!J.Valid()){fail(TEXT("invalid state"));return;}
    if(TickCount<10)return;
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismBook"))){
        if(TickCount>1260){fail(TEXT("reading timeout"));return;}
        if(TickCount%16)return;
        if(!Check){Open(U::Credits);++Check;return;}
        if(Check==1){still(TEXT("01-Credits"));++Check;return;}
        if(Check==2){Back();Open(U::Settings);Act(U::VideoMode,2);++Check;return;}
        if(Check==3){still(TEXT("02-Settings"));++Check;return;}
        if(Check==4){Back();StartRun(false);++Check;return;}
        constexpr int phases[]={P::YardFilm,P::SleepFilm,P::RingFilm,P::FlareFilm,P::HullFilm,P::DescentFilm};
        if(Check==5){
            if(!Reading||!WorldOff||Film||!FrameLive||LogStart||NativeReel){fail(TEXT("reader initialized"));return;}
            still(TEXT("03-Yard"));++Check;return;
        }
        if(Check==6){
            Act(U::LogAdvance,1);
            if(LogStart!=3||!StoreSlot(2,true)){fail(TEXT("log bookmark"));return;}
            ++Check;return;
        }
        if(Check==7){Act(U::LogAdvance,-1);if(LogStart){fail(TEXT("log backward"));return;}++Check;return;}
        if(Check==8){ReadSlot(2);++Check;return;}
        if(Check==9){
            if(!Reading||!WorldOff||Film||LogStart!=3||MediaTime<16.f){fail(TEXT("bookmark restore"));return;}
            Act(U::LogAdvance,-1);LastCheck=0;LastAlert=0;++Check;return;
        }
        const int id=Check-10;
        if(id>=6){
            if(LastCheck!=40){fail(TEXT("missing transcript lines"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_TRANSCRIPT_OK cues=%d"),LastCheck);
            pass();return;
        }
        if(!InFilm()){
            if(J.PhaseId!=P::NextAfterReel[id]||Reading||WorldOff){fail(TEXT("reader handoff"));return;}
            ++Check;if(id<5)Go(phases[id+1]);return;
        }
        if(!Reading||Film||NativeReel||P::ReelOf(J.PhaseId)!=id||!EosText::LogCue(id,LogStart)){
            fail(TEXT("reader page"));return;
        }
        if(!LastAlert){
            for(int j=0;j<3;++j){
                if(const auto* line=EosText::LogCue(id,LogStart+j)){
                    if(!line->En[0]||!line->Zh[0]){fail(TEXT("missing translation"));return;}
                    ++LastCheck;
                }
            }
            LastAlert=1;still(*FString::Printf(TEXT("Log_%d_%d"),id,LogStart));return;
        }
        LastAlert=0;Act(U::LogAdvance,1);return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismStereo"))){
        // Only the game submix. No microphone, host mixer or desktop capture.
        static double start=0;
        if(!Check){
            FApp::SetVolumeMultiplier(.087f);FApp::SetUnfocusedVolumeMultiplier(1.f);
            StartRun(true);Act(U::FastForward);Tutorial=false;Act(U::Boot);Act(U::Wake,P::Pilot);
            Open(U::SwitchRoom);Theme(-1);VolumeLevel=10;
            start=FPlatformTime::Seconds();++Check;return;
        }
        if(!CloseField||Ambience.Num()!=9){fail(TEXT("emitter allocation"));return;}
        if(Check==1){
            // Let the two-second wake breath and switch release finish.
            // A startup tail must never be included in a positioning probe.
            if(FPlatformTime::Seconds()-start<3.12)return;
            for(auto& v:Ambience)if(v)v->Stop();
            UAudioMixerBlueprintLibrary::StartRecordingOutput(this,10);
            start=FPlatformTime::Seconds();++Check;
        }
        double timeNow=FPlatformTime::Seconds()-start;
        if(Check>=2&&Check<=5&&timeNow>=1.92+1.91*(Check-2)){
            const auto ray=Check==2?Lens->GetRightVector():Check==3?-Lens->GetRightVector():Lens->GetForwardVector();
            const auto pt=LastEye+ray*(Check==5?1318.:261.);
            Spot(TEXT("Finder"),pt,.711f);
            UE_LOG(LogTemp,Display,TEXT("PRISM_AUDIO channel=%d sec=%.2f"),Check-2,timeNow);
            ++Check;
        }
        if(Check==6&&timeNow>=9.16){
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                TEXT("PrismStereoQA"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
            ++Check;
        }
        if(timeNow>=10.31)pass();
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismTransport"))){
        if(MediaBad||StepTime>51.f){fail(TEXT("transport timeout"));return;}
        switch(Check){
        case 0:StartRun(false);++Check;break;
        case 1:
            if(!FrameLive||MediaTime<3.2f)return;
            if(LowBitrate!=FParse::Param(FCommandLine::Get(),TEXT("PPCompact"))||!Film||
                Film->GetNumTracks(EMediaPlayerTrack::Audio)!=1||!Picture||
                Picture->GetWidth()!=(LowBitrate?1920:3840)){fail(TEXT("selected master"));return;}
            LastCheck=FMath::RoundToInt(MediaTime*1000.f);
            still(TEXT("01-Running"));Open(U::Pause);++Check;break;
        case 2:
            if(PageAge<1.21f)return;
            if(!Film||!Film->IsPaused()||FMath::Abs(Film->GetTime().GetTotalSeconds()-LastCheck*.001)>.4){
                fail(TEXT("pause drift"));return;
            }
            if(!StoreSlot(1,true)){fail(TEXT("save in film"));return;}
            Back();++Check;break;
        case 3:
            if(MediaTime<6.6f)return;
            if(!ReadSlot(1)){fail(TEXT("load reel"));return;}
            ++Check;break;
        case 4:
            if(!FrameLive||MediaTime<2.85f)return;
            if(!SeekDone||LowBitrate!=FParse::Param(FCommandLine::Get(),TEXT("PPCompact"))||FMath::Abs(MediaTime-LastCheck*.001f)>1.66f){fail(TEXT("seek position"));return;}
            ++Check;break;
        case 5:
            if(MediaTime>7.77f){still(TEXT("02-Resume"));++Check;}
            break;
        case 6:
            if(MediaTime>9.1f){Act(U::SkipClip);++Check;}break;
        case 7:
            if(J.PhaseId!=P::Checklist||WorldOff){fail(TEXT("handoff from video"));return;}
            for(int n=0;n<3;++n)Act(U::Inspect,n);
            Act(U::Depart);++Check;break;
        case 8:
            // Use the same controls a touch pilot gets, including manual
            // thrust. Complete all three vectors without the trim assist.
            if(J.PhaseId==P::SleepFilm){
                if(J.Rank!=3){fail(TEXT("manual flight credit"));return;}
                ++Check;break;
            }
            if(!J.IsFlight()||J.Seconds>27.f){fail(TEXT("manual burn missed"));return;}
            ControlAxis={FMath::Clamp((J.AimYaw()-J.Yaw)*.145f,-1.f,1.f),
                         FMath::Clamp((J.AimPitch()-J.Pitch)*.145f,-1.f,1.f)};
            if(J.Inside())Down.Op=U::ManualBurn;
            break;
        case 9:
            if(FrameLive&&MediaTime>4.1f){still(TEXT("03-Thrust"));++Check;}break;
        case 10:
            if(MediaTime>4.8f){Act(U::SkipClip);++Check;}
            break;
        case 11:
            if(J.PhaseId!=P::Destination||WorldOff){fail(TEXT("thrust handoff"));return;}
            pass();break;
        default:fail(TEXT("transport state"));break;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismMedia"))){
        static double firstFrame=0;
        static int firstTick=0;
        if(Check==0){
            ++Check;Go(P::YardFilm);return;
        }
        if(MediaBad||StepTime>88.f){fail(TEXT("decoder stall"));return;}
        if(InFilm()){
            if(FrameLive&&!firstFrame){firstFrame=FPlatformTime::Seconds();firstTick=TickCount;}
            if(MediaTime>4.f&&!LastAlert){LastAlert=1;still(*FString::Printf(TEXT("Movie%d"),Check));}
            if(Check==3&&LastAlert==1&&MediaTime>57.25f){LastAlert=2;still(TEXT("Approach-tail"));}
            if(Check==3&&LastAlert==2&&MediaTime>59.07f){LastAlert=3;still(TEXT("Approach-exit"));}
            return;
        }
        const double played=FPlatformTime::Seconds()-firstFrame;
        if(J.PhaseId!=P::NextAfterReel[Check-1]||MediaTime<P::ClipDuration[Check-1]-.92f||
            !firstFrame||played<P::ClipDuration[Check-1]-1.){fail(TEXT("early cut"));return;}
        UE_LOG(LogTemp,Display,TEXT("PRISM_CLOCK reel=%d elapsed=%.3f frames=%d gameHz=%.2f"),Check-1,
            played,TickCount-firstTick,(TickCount-firstTick)/played);
        firstFrame=0;
        if(Check==6){pass();return;}
        StepTime=0;LastAlert=0;
        constexpr int phases[]={P::YardFilm,P::SleepFilm,P::RingFilm,P::FlareFilm,P::HullFilm,P::DescentFilm};
        Go(phases[Check++]);return;
    }
#include "PrismTap.inc"
#include "PrismWatch.inc"
    if(FastQA){
        if(!Check){
            StartRun(true);PhaseAge=6;Act(U::Boot);Tutorial=false;Act(U::Wake,P::Geologist);
            Check=1;return;
        }
        if(Check>=P::Sites){pass();return;}
        const int site=Check;
        const auto initial=s;
        for(int rig=P::Rook;rig<P::Units;++rig){
            s=initial;s.Charge=97;s.Stage=2;s.Attuned=63;
            for(auto& a:s.A){a={};a.Awake=1;}
            for(auto& d:s.D){d={};d.Tier=1;}
            auto& agent=s.A[rig];agent.Duty=P::Expand;agent.Target=site;s.D[site].Job=P::Expand;s.D[site].Need=6.f;
            if(Routes[site].Num()<2){fail(TEXT("inaccessible station"));return;}
            for(int j=0;j<100;++j){
                agent.Out=100-j;agent.OutMax=100;
                const auto p=AgentPosition(rig);
                if(P::InApron(p.X,p.Y,58.)){fail(TEXT("lane in district"));return;}
            }
            agent.Out=0;DriveRig(rig);
            auto a=RigPoint;
            if(Remote!=rig||P::InApron(a.X,a.Y,104.)||P::InApron(Pad.X,Pad.Y,139.)){
                fail(TEXT("no clear approach"));return;
            }
            for(int j=0;j<190;++j){
                ControlAxis={0,0};
                if(FMath::Abs(RigOffset())>3.21f)ControlAxis.X=FMath::Clamp(RigOffset()*.047f,-1.f,1.f);
                else if(RigGap()>139.f)ControlAxis.Y=1;
                else if(FMath::Abs(RigSpeed)<9.f)break;
                DriveStep(1.f/30.f);
                if(P::InApron(RigPoint.X,RigPoint.Y,100.)){fail(TEXT("drive into apron"));return;}
            }
            UE_LOG(LogTemp,Display,TEXT("PRISM_BERTH site=%d rig=%d range=%.1f error=%.2f"),
                site,rig,RigGap(),RigOffset());
            Act(U::ConnectTool);
            if(Remote!=-1||!s.D[site].Assisted||s.Charge!=95.f){fail(TEXT("docking failed"));return;}
        }
        s=initial;Pace=0;ControlAxis={0,0};++Check;return;
    }
    if(QA){
        if(TickCount>3300){fail(TEXT("timeout"));return;}
        switch(Check){
        case 0:StartRun(true);PhaseAge=6;break;
        case 1:Act(U::Boot);break;
        case 2:
            if(Page!=U::Crew){fail(TEXT("missing crew"));return;}
            Tutorial=false;Act(U::Wake,P::Mechanic);break;
        case 3:Act(U::SelectSite,P::Switchyard);Act(U::PickUnit,P::Mechanic);Act(U::Work,P::Build);break;
        case 4:
            if(s.A[0].Duty!=P::Build){fail(TEXT("no work order"));return;}
            for(int n=0;n<27&&!s.Command;++n)s.Tick();
            if(!s.Command||!s.Intact(P::Switchyard)){fail(TEXT("no choice"));return;}
            Open(U::Crisis);break;
        case 5:Act(U::Decide,1);Act(U::EnterCore,P::Power);break;
        case 6:
            if(Page!=U::Router)return;
            for(int i=0;i<9;++i)Act(U::TipNode);
            Act(U::Rebuild);break;
        case 7:
            if(InPrism())return;
            if(!s.Has(P::Power)||s.Lina||s.LinaEver||s.AwakeCount()!=1){fail(TEXT("bad power link"));return;}
            Act(U::PickPage,U::Crew);Act(U::Wake,P::Pilot);break;
        case 8:
            if(s.AwakeCount()!=2||s.AllowWake(1)!=P::NoPath){fail(TEXT("crew isolation"));return;}
            Act(U::SelectSite,P::Stores);Act(U::Drone);
            if(!s.AirTime){fail(TEXT("drone dispatch"));return;}
            if(!StoreSlot(3,true)){fail(TEXT("save"));return;}
            Go(P::Atrium);break;
        case 9:
            if(!ReadSlot(3)||s.AwakeCount()!=2||!s.AirTime||s.LinaEver){fail(TEXT("restore"));return;}
            if(s.Send(P::Rook,P::Breakers,P::Build)!=P::Accepted){fail(TEXT("rig order"));return;}
            for(int i=0;i<24&&s.A[P::Rook].Out;++i)s.Tick();
            DriveRig(P::Rook);
            if(Remote!=P::Rook){fail(TEXT("rig unavailable"));return;}
            Check=50;return;
        case 50:
            if(TickCount%30==0)UE_LOG(LogTemp,Display,TEXT("PRISM_RIG range=%.2f error=%.2f speed=%.2f"),RigGap(),RigOffset(),RigSpeed);
            if(FMath::Abs(RigOffset())>3.2f){ControlAxis.X=FMath::Clamp(RigOffset()*.047f,-1.f,1.f);return;}
            if(RigGap()>139.f){ControlAxis.Y=1;return;}
            if(FMath::Abs(RigSpeed)>9.f)return;
            Act(U::ConnectTool);
            if(Remote!=-1||!s.D[P::Breakers].Assisted){fail(TEXT("rig did not link"));return;}
            Go(P::Checklist);for(int32 i=0;i<3;++i)Act(U::Inspect,i);Act(U::Depart);
            Check=10;return;
        case 10:
            if(!J.IsFlight()){fail(TEXT("flight state"));return;}
            for(int32 i=0;i<900&&!J.FlyingComplete();++i)J.Steer(.0333f,0,0,false,true);
            if(!J.FlyingComplete()){fail(TEXT("flight assist"));return;}
            Go(P::AwakeCore);break;
        case 11:
            for(int32 i:P::RadarOrder)J.Hit(i);
            if(J.Disarmed!=4){fail(TEXT("shield"));return;}
            Go(P::LastBurn);break;
        case 12:
            for(int n=0;n<900&&!J.FlyingComplete();++n)J.Steer(.0333f,0,0,true,true);
            if(!J.FlyingComplete()){fail(TEXT("last burn"));return;}
            Go(P::Safing);Act(U::SetLatch,0);Act(U::SetLatch,1);break;
        case 13:
            if(J.Interlocks!=3){fail(TEXT("watchdog"));return;}
            pass();return;
        }
        ++Check;return;
    }
    if(!Capture)return;
    if(TickCount==10)still(TEXT("01-Title"));
    if(TickCount==14)Open(U::Settings);
    if(TickCount==24)still(TEXT("02-Settings"));
    if(TickCount==28){Open(0);Go(P::Checklist);Act(U::Inspect,1);}
    if(TickCount==44)still(TEXT("03-Hull"));
    if(TickCount==48)Go(P::Pilotage);
    if(TickCount==66)still(TEXT("04-Pilot"));
    if(TickCount==70)Go(P::Destination);
    if(TickCount==87)still(TEXT("05-Course"));
    if(TickCount==90)Go(P::AwakeCore);
    if(TickCount==111)still(TEXT("06-Hits"));
    if(TickCount==115)Go(P::LastBurn);
    if(TickCount==136)still(TEXT("07-Burn"));
    if(TickCount==140)Go(P::Safing);
    if(TickCount==154)still(TEXT("08-Latch"));
    if(TickCount==158){Go(P::SelfCheck);PhaseAge=6.1f;}
    if(TickCount==180)still(TEXT("09-Cold"));
    if(TickCount==184)Act(U::Boot);
    if(TickCount==196)still(TEXT("10-Crew"));
    if(TickCount==200){Tutorial=false;Act(U::Wake,P::Mechanic);}
    if(TickCount==227)still(TEXT("11-Frost"));
    if(TickCount==230){MoveTo(P::Switchyard);Act(U::PickUnit,P::Mechanic);}
    if(TickCount==257)still(TEXT("12-Site"));
    if(TickCount==260){Act(U::Work,P::Build);Act(U::FocusAgent,0);}
    if(TickCount==288)still(TEXT("13-Engineer"));
    if(TickCount==291){Follow=-1;for(int n=0;n<27&&!s.Command;++n)s.Tick();Open(U::Crisis);}
    if(TickCount==308)still(TEXT("14-Choice"));
    if(TickCount==311){Act(U::Decide,1);Act(U::EnterCore,P::Power);}
    if(TickCount==349)still(TEXT("15-Vault"));
    if(TickCount==421){if(Page!=U::Router)Open(U::Router);}
    if(TickCount==434)still(TEXT("16-Sync"));
    if(TickCount==439){for(int i=0;i<9;++i)Act(U::TipNode);Act(U::Rebuild);}
    if(TickCount==514){
        // The late-game stills are isolated staging fixtures. The separate
        // rules harness and PrismCheck drive the real progression.
        if(InPrism())Go(P::Field);
        for(int i=0;i<P::Sites;++i){s.D[i]={};s.D[i].Tier=1;}
        for(auto& a:s.A){a={};a.Awake=1;}
        s.Attuned=63;s.Stage=2;s.Seen=(1<<P::Crises)-1;s.Command=P::NoDecision;s.Clock=P::Hours*37;
        s.Metal=60;s.Charge=134;s.Returns=1;Pace=0;Selected=Follow=-1;MoveTo(0,true);
        s.Send(P::Rook,P::Breakers,P::Collect,true);s.Send(P::Wren,P::Shelf,P::Collect,true);
        s.Send(P::Geologist,P::Garden,P::Expand);
        for(int i=0;i<4;++i)s.Tick();
    }
    if(TickCount==549)still(TEXT("17-Settlement"));
    if(TickCount==552)Open(U::Machine);
    if(TickCount==564)still(TEXT("18-Rack"));
    if(TickCount==567)Open(U::ChooseLina);
    if(TickCount==580)still(TEXT("19-Consent"));
    if(TickCount==583){Act(U::AssignLina);}
    if(TickCount==597)still(TEXT("20-Voice"));
    if(TickCount==600){Open(0);Open(U::Bill);}
    if(TickCount==613)still(TEXT("21-Vote"));
    if(TickCount==617){Open(0);Open(U::Ending);}
    if(TickCount==630)still(TEXT("22-Winter"));
    if(TickCount==634){Open(0);s.Clock=68*P::Hours;MapZoom=.461f;Center=FVector2D(2000,-12816);}
    if(TickCount==678)still(TEXT("23-Storm"));
    if(TickCount==682){Open(U::Editorial);Slide=1;}
    if(TickCount==704)still(TEXT("24-Reunion"));
    if(TickCount==782)still(TEXT("25-CrewSalute"));
    if(TickCount==786){Open(0);Open(U::Options);}
    if(TickCount==803)still(TEXT("26-Directory"));
    if(TickCount==807){
        Open(0);Pace=0;s.Clock=39*P::Hours;
        for(int i=0;i<16&&s.A[P::Rook].Out;++i)s.Tick();
        DriveRig(P::Rook);if(Remote<0){fail(TEXT("photo rig"));return;}
    }
    if(TickCount==821)still(TEXT("27-Coupler"));
    if(TickCount>822&&Remote>=0){
        if(FMath::Abs(RigOffset())>3.21f)ControlAxis.X=FMath::Clamp(RigOffset()*.047f,-1.f,1.f);
        else if(RigGap()>139.f)ControlAxis.Y=1;
    }
    if(TickCount==948)still(TEXT("28-Contact"));
    if(TickCount>949&&TickCount<990){
        Down.Op=U::ConnectTool;HoldTime=(TickCount-949)/30.f;
    }
    if(TickCount==980)still(TEXT("29-Tool"));
    if(TickCount==991){LeaveRig(false);Follow=-1;Open(U::SwitchRoom);}
    if(TickCount==1025)still(TEXT("30-Power"));
    if(TickCount==1029){Act(U::PickCell,1);Act(U::RouteCell,2);Act(U::FlipContact,0);Act(U::FlipContact,2);}
    if(TickCount==1062)still(TEXT("31-Heat"));
    if(TickCount==1069){Act(U::CloseBus,1,2);Open(0);}
    if(TickCount==1084){s.Clock=56*P::Hours;s.Charge=81;Open(U::ForecastPanel);Act(U::TrialHeat,2);}
    if(TickCount==1109)still(TEXT("32-Outlook"));
    if(TickCount==1114){Back();Open(U::Inventory);}
    if(TickCount==1136)still(TEXT("33-Energy"));
    if(TickCount==1139){
        Open(0);s.Clock=83*P::Hours;s.Charge=146;s.Water=24;s.Meals=21;
        s.D[P::Switchyard].Tier=2;s.Scheme=P::Reserve;s.Temp=10.f;s.Trust=74.f;
        Open(U::Ending);Act(U::Destination,P::Shelter);Act(U::CommitEnding);
        if(s.Finish!=P::Shelter){fail(TEXT("station finale"));return;}
    }
    if(TickCount==1242)still(TEXT("34-Names"));
    if(TickCount==1386)still(TEXT("35-Light"));
    if(TickCount==1527)still(TEXT("36-FirstNight"));
    if(TickCount==1624)still(TEXT("37-Embers"));
    if(TickCount==1631){
        // Alternative fresh branch from the previous checkpoint. Force the
        // test fixture's assistant offline before the second choice.
        if(!ReadSlot(0)||s.Finish){fail(TEXT("pre-ending checkpoint"));return;}
        if(s.Lina)s.SetCompanion(false);
        Open(U::Ending);Act(U::Destination,P::PassageSouth);Act(U::CommitEnding);
        if(s.Finish!=P::PassageSouth||s.Lina||s.Auto){fail(TEXT("trek finale"));return;}
    }
    if(TickCount==1708)still(TEXT("38-Sledge"));
    if(TickCount==1854)still(TEXT("39-Trek"));
    if(TickCount==2017)still(TEXT("40-Trail"));
    if(TickCount==2050)still(TEXT("41-Aegir"));
    if(TickCount==2118){Act(U::ReplayShot);if(CodaAge>0){fail(TEXT("replay"));return;}}
    if(TickCount==2134){Act(U::EndShot);if(CodaAge<15.f){fail(TEXT("skip"));return;}}
    if(TickCount==2151)pass();
}
#endif
