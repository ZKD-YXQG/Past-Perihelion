// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#if WITH_EDITOR
#include "HAL/PlatformMemory.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/Crc.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "PPShip.h"
#include "PrismClearance.h"
#include "PrismScenario.h"
#include "PrismLexicon.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "AudioMixerBlueprintLibrary.h"
#if PLATFORM_WINDOWS
#include "AudioMixerDevice.h"
#include "AudioMixerPlatformNonRealtime.h"
#include "HAL/IConsoleManager.h"
#include "../../Tests/MeridianFrames.h"
#include "MeridianStage.h"
#include "ZenithDock.h"
#endif
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"

namespace {
    // Editor diagnostic only. Screenshots serialize the render and game threads.
    // Time each tick in the active reel, excluding initial buffering and the
    // transition out. This measures the game loop and media clock, not scanout.
    struct FReelTiming8 {
        TArray<double> Spacing;
        double FirstWall=0,LastWall=0,LastChange=0,LongestQuiet=0;
        double FirstMedia=0,LastMedia=0;
        int32 Late=0;

        void Point(double clock){
            const double now=FPlatformTime::Seconds();
            if(!FirstWall){
                Spacing.Reset(5400);
                FirstWall=LastChange=now;
                FirstMedia=clock;
                LongestQuiet=0;
                Late=0;
            }else{
                const double ms=1000.*(now-LastWall);
                Spacing.Add(ms);
                Late+=(ms>50.);
                LongestQuiet=FMath::Max(LongestQuiet,1000.*(now-LastChange));
                if(clock>LastMedia)LastChange=now;
            }
            LastWall=now;
            LastMedia=clock;
        }

        bool Report(int32 reel){
            const int32 n=Spacing.Num();
            if(!FirstWall||n<2)return false;
            Spacing.Sort();
            auto percentile=[&](int32 p){return Spacing[(n*p+99)/100-1];};
            UE_LOG(LogTemp,Display,TEXT("PRISM_TIMING reel=%d intervals=%d wall=%.4f clock=%.4f median=%.3f p95=%.3f p99=%.3f peak=%.3f over50=%d quiet=%.3f"),
                reel,n,LastWall-FirstWall,LastMedia-FirstMedia,percentile(50),percentile(95),
                percentile(99),Spacing.Last(),Late,LongestQuiet);
            FirstWall=0;
            return true;
        }
    };
}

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
#include "../../Tests/ZenithProof.inl"
#include "../../Tests/ZenithDockProof.inl"
#include "../../Tests/ZenithPorts.inl"
#include "../../Tests/MeridianListener.inl"
#include "../../Tests/MeridianProof.inl"
#include "../../Tests/MeridianTour.inl"
#include "../../Tests/MeridianBranches.inl"
#include "../../Tests/RelayProof.inl"
#include "../../Tests/EchoWitness.inl"
    if(FParse::Param(FCommandLine::Get(),TEXT("EchoProof"))){
        // Fixed-step capture on isolated slots. All waypoints exercise the
        // actual gameplay pawn, postprocess and material binding.
        const int32 f=TickCount-10;
        if(!f){J={};J.BeginVoyage(230119);Go(P::Checklist);}
        if(f==16){PhaseAge=1.64f;}
        if(f==20)still(TEXT("01-Ping"));
        if(f==28){PhaseAge=3.75f;}
        if(f==33)still(TEXT("02-Shell"));
        if(f==43){PhaseAge=6.73f;}
        if(f==48)still(TEXT("03-Optics"));
        if(f==60)Act(U::SkipEcho);
        if(f==72)still(TEXT("04-Ready"));
        if(f==78){Go(P::Pilotage);TapAssist=false;}
        if(f==93)still(TEXT("05-Dorsal"));
        if(f==98)Act(U::PilotCamera);
        if(f==108)still(TEXT("06-Return"));
        if(f==113){Go(P::LastBurn);J.Seconds=1.04f;}
        if(f==122)still(TEXT("07-Impact"));
        if(f==130){J.Seconds=6.17f;J.Throttle=.7f;}
        if(f==143)still(TEXT("08-Half"));
        if(f==146)J.Seconds=33.f;
        if(f==162)still(TEXT("09-Lost"));
        if(f==171){Go(P::Safing);PhaseAge=5.62f;}
        if(f==184)still(TEXT("10-Safe"));
        if(f==189)StartRun(true);
        if(f==196)PhaseAge=4.73f;
        if(f==205)still(TEXT("11-Scan"));
        if(f==212){Act(U::FastForward);Act(U::Boot);Open(U::Closed);s.Wake(P::Mechanic);Open(U::Closed);Pace=0;Tutorial=false;Selected=-1;}
        if(f==239)still(TEXT("12-Ground"));
        if(f==244)MoveTo(P::Stores,true);
        if(f==256)still(TEXT("13-Sector"));
        if(f==262){
            Unit=P::Rook;
            if(J.Identified(P::Stores)){fail(TEXT("remote site known before survey"));return;}
            Act(U::Work,P::Build);
            if(s.A[P::Rook].Duty!=P::Idle||s.D[P::Stores].Job){fail(TEXT("blind construction"));return;}
            Act(U::ScanSector);Pace=0;
            if(s.A[P::Rook].Duty!=P::Recon){fail(TEXT("survey assignment"));return;}
            for(int code:{int(P::Deployed),int(P::Flown),int(P::Piloted)}){
                P::Log event{s.Clock,code,code==P::Flown?int(P::Stores):int(P::Rook),P::Stores};
                const auto line=EosText::LogLine(event,J);
                if(line.Contains(EosText::Region(P::Stores))||!line.Contains(EosText::Contact(J,P::Stores))){
                    fail(TEXT("dispatch leaked destination"));return;
                }
            }
            for(int i=0;i<30&&s.A[P::Rook].Out;i++){s.Tick();ReadCameras(false);}
            ReadCameras(true);
            if(!J.Optics.Known(P::Stores)||s.D[P::Stores].Tier){fail(TEXT("observation without construction"));return;}
        }
        if(f==279)still(TEXT("14-Acquired"));
        if(f==282){Open(U::Closed);Selected=-1;Act(U::FocusAgent,P::Rook);}
        if(f==294)still(TEXT("15-Feed"));
        if(f==301){
            Act(U::ResetMap);s.D[P::Switchyard].Tier=1;LastClock=-1;
            if(P::ScoutTo(s,P::Mechanic,P::Switchyard)!=P::Accepted){fail(TEXT("send breaker technician"));return;}
            for(int i=0;i<28&&s.A[P::Mechanic].Out;i++){s.Tick();if(s.Command==P::Wires)s.Resolve(true);ReadCameras(false);}
            if(!J.Optics.Current(s)||J.Optics.Stable(s)){fail(TEXT("manual switch"));return;}
            if(s.Connect(P::Power)!=P::Accepted){fail(TEXT("power"));return;}
            LastClock=-1;
        }
        if(f==329)still(TEXT("16-Bus"));
        if(f==339){
            if(!J.Optics.Stable(s)||!J.Optics.Known(P::Stores)||Live(P::Stores)){fail(TEXT("stale track"));return;}
            const auto count=J.Optics.Cells();
            if(!StoreSlot(4,true)||!ReadSlot(4)||J.Optics.Cells()!=count||!J.Optics.Current(s)){
                fail(TEXT("save receiver state"));return;
            }
        }
        if(f==348){
            if(J.MinutesSinceContact(P::Stores)<=0||Live(P::Stores)){fail(TEXT("lost contact after reload"));return;}
            MoveTo(P::Stores,true);
        }
        if(f==366)still(TEXT("17-Age"));
        if(f==369){Act(U::DismissSite);Open(U::Options);}
        if(f==382)still(TEXT("18-Ledger"));
        if(f==394){
            if(!Optical||!SightMap||ImpactPoints.Num()!=8||EngineJets.Num()!=6){fail(TEXT("receiver assets"));return;}
            UE_LOG(LogTemp,Display,TEXT("ECHO_PROOF_OK cells=%d pilot=%d"),J.Optics.Cells(),J.Optics.ClosedBy);
            pass();
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismInspectionTour"))){
        // Fixed-time viewport study. A new sectional cut is prepared outside
        // the recorded range so streaming performance cannot alter its length.
        struct Sample {int Page,Focus,Deck,Frames;float Begin,End,Elevation,Sweep;int Trace=0;};
        constexpr Sample shots[]={
            {0,-1,72,270,-113,-88,19,6},
            {1,-1,72,180,-95,-84,31,-9},
            {2,-1,72,210,-103,-91,21,6},
            {2,1,72,180,-117,-96,13,12},
            {3,-1,72,270,-94,-86,45,9},
            {4,-1,72,210,-134,-110,17,6},
            {5,-1,72,210,-104,-88,22,11},
            {6,6,72,210,-106,-86,54,-13},
            {6,12,114,210,-76,-101,52,9},
            {6,6,72,210,-97,-88,58,5,1},
            {6,7,74,270,-96,-85,56,-10,2},
            {6,7,74,270,-94,-86,51,7,3}};
        constexpr int lead=28;
        if(TickCount==10){Open(U::Works);LastCheck=0;}
        if(TickCount>3420||WorkMissing){fail(TEXT("tour assets"));return;}
        if(Check==UE_ARRAY_COUNT(shots)){
            if(LastCheck!=2700){fail(TEXT("frame count"));return;}
            if(!FScreenshotRequest::IsScreenshotRequested())pass();
            return;
        }
        int frame=TickCount-10;
        for(int k=0;k<Check;++k)frame-=shots[k].Frames+lead;
        const auto& q=shots[Check];
        if(!frame){
            const bool level=(DeckIndex/30!=q.Deck/30);
            DeckIndex=q.Deck;
            if(WorkTrace!=q.Trace){WorkTrace=q.Trace;WorkAnchor=0;WorkDirty=true;}
            ShowWorks(q.Page,q.Focus,true);WorkDirty|=level;
        }
        float f=FMath::Clamp(float(frame-lead)/float(q.Frames-1),0.f,1.f);
        WorkYaw=WorkAzimuth=FMath::Lerp(q.Begin,q.End,f);
        WorkTilt=WorkElevation=q.Elevation+q.Sweep*f;
        if(frame<lead)return;
        if(WorkDirty||Page!=U::Works||WorkMode!=q.Page){fail(TEXT("tour incomplete"));return;}
        if(frame==lead)UE_LOG(LogTemp,Display,TEXT("PRISM_PLATE first=%d page=%d focus=%d"),LastCheck,q.Page,q.Focus);
        still(*FString::Printf(TEXT("Systems-%04d"),LastCheck++));
        if(frame==lead+q.Frames-1)++Check;
        return;
    }
    auto expectedCaptions=[](){
        int total=0;
        for(int reel=0;reel<6;++reel){
            for(int i=0;EosText::LogCue(reel,i);++i)++total;
        }
        return total;
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismServiceProof"))){
        if(TickCount==24){Act(U::PickPage,U::Works);return;}
        if(TickCount>940){fail(TEXT("inspection timeout"));return;}
        if(TickCount%22)return;
        if(Check>0&&Check<=17&&(Page!=U::Works||Scene!=6||WorkMissing||WorldOff||WorkParts.Num()!=23)){
            fail(TEXT("missing engineering plate"));return;
        }
        auto capturePlate=[&](const TCHAR* label,int m){
            if(WorkMode!=m||WorkDirty){fail(TEXT("wrong or incomplete inspection circuit"));return;}
            int visible=0;for(const auto& piece:WorkParts)if(piece&&piece->IsRegistered())++visible;
            if((m==0&&visible!=17)||(m==6&&visible!=1)||!visible){fail(TEXT("tray count"));return;}
            still(label);
        };
        switch(Check++){
        case 0:
            if(!WorldOff||Scene||Page){fail(TEXT("unexpected title"));return;}
            still(TEXT("00-Title"));break;
        case 1:capturePlate(TEXT("01-Assembly"),0);break;
        case 2:Act(U::WorksLayer,1);break;
        case 3:capturePlate(TEXT("02-Power"),1);break;
        case 4:Act(U::WorksLayer,2);break;
        case 5:capturePlate(TEXT("03-Propellant"),2);break;
        case 6:Act(U::WorksMark,1);break;
        case 7:capturePlate(TEXT("04-Tank"),2);break;
        case 8:Act(U::WorksLayer,3);break;
        case 9:capturePlate(TEXT("05-Yaw"),3);break;
        case 10:Act(U::WorksLayer,4);break;
        case 11:capturePlate(TEXT("06-Cooling"),4);break;
        case 12:Act(U::WorksLayer,5);break;
        case 13:capturePlate(TEXT("07-Air"),5);break;
        case 14:Act(U::WorksLayer,6);break;
        case 15:capturePlate(TEXT("08-Deck"),6);break;
        case 16:Act(U::WorksMark,6);break;
        case 17:capturePlate(TEXT("09-Ward"),6);break;
        case 18:
            for(int i=0;i<6;++i){
                Act(U::WorksAdjust,8);WorksTick(.04f);
                if(WorkMissing||!WorkParts[15+DeckIndex/30]){fail(TEXT("individual deck"));return;}
            }
            Act(U::Close);
            if(Page||!WorldOff||Scene||WorkParts.Num()||WorkLibrary.Num()){fail(TEXT("return to title"));return;}
            Act(U::PickPage,U::DeckRegister);Act(U::PickDeck,114);
            break;
        case 19:still(TEXT("10-Register"));break;
        case 20:Act(U::PickPage,U::Works);break;
        case 21:
            if(WorkMode!=6||WorkPoint!=12||DeckIndex!=114||WorkMissing){fail(TEXT("register link"));return;}
            capturePlate(TEXT("11-Recovery"),6);break;
        case 22:Act(U::WorksAdjust,12);break;
        case 23:
            if(WorkTrace!=1||DeckIndex!=114){fail(TEXT("gallery hatches"));return;}
            capturePlate(TEXT("12-Access"),6);break;
        case 24:Act(U::WorksAdjust,7);Act(U::WorksMark,6);break;
        case 25:
            if(WorkTrace!=1||DeckIndex!=72){fail(TEXT("ward escape"));return;}
            capturePlate(TEXT("13-Bypass"),6);break;
        case 26:Act(U::WorksAdjust,101);break;
        case 27:
            if(DeckIndex!=74||WorkTrace!=1){fail(TEXT("bypass into computer room"));return;}
            Act(U::WorksAdjust,13);break;
        case 28:
            if(WorkDirty||WorkMissing||WorkTrace!=2||!WorkParts[4]||!WorkParts[10]||!WorkParts[17]||WorkParts[14]){
                fail(TEXT("trace room main"));return;}
            still(TEXT("14-Switchboard"));break;
        case 29:Act(U::WorksAdjust,16);break;
        case 30:
            if(WorkAnchor!=2||WorkRange>55){fail(TEXT("terminal focus"));return;}
            still(TEXT("15-Outlet"));break;
        case 31:Act(U::WorksAdjust,14);break;
        case 32:
            if(WorkDirty||WorkMissing||WorkTrace!=3||WorkAnchor||!WorkParts[14]||!WorkParts[17]||WorkParts[10]){
                fail(TEXT("trace room air"));return;}
            still(TEXT("16-Airflow"));break;
        case 33:
            Act(U::WorksAdjust,17);
            if(WorkAnchor!=3){fail(TEXT("return pin"));return;}
            Act(U::WorksAdjust,12);Act(U::WorksAdjust,104);
            if(DeckIndex!=104){fail(TEXT("down ladder"));return;}
            Act(U::WorksAdjust,103);
            if(DeckIndex!=74){fail(TEXT("up ladder"));return;}
            Act(U::WorksAdjust,0);
            if(WorkAnchor||WorkTrace||WorkPoint!=-1){fail(TEXT("reset selection"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_FEEDERS_OK"));break;
        case 34:
            Back();if(Page!=U::DeckRegister||!WorldOff||Scene){fail(TEXT("deck stack"));return;}
            Back();MoviePlan=2;Go(P::RingFilm);Open(U::Pause);Open(U::DeckRegister);Open(U::Works);
            break;
        case 35:
            Back();Back();Back();
            if(Page||Scene||!WorldOff||J.PhaseId!=P::RingFilm||!Reading){fail(TEXT("restore reel"));return;}
            Act(U::SkipClip);
            if(J.PhaseId!=P::FlareFilm||!Reading){fail(TEXT("automatic debris bypass"));return;}
            break;
        case 36:{
            // A real 701 byte layout and CRC. Only the editor verification
            // namespace is allowed here, never a player's manual slot.
            auto prior=[this](int32 phase,float sec,int schema=701){
                auto* r=NewObject<UPrismRecord>();
                P::Journey old;
                old.PhaseId=phase;old.Shore=sec>34.f?6517:0;old.SpareA=2;old.SpareB=3;old.Seconds=sec;
                old.Yaw=12;old.YawSpeed=7;old.Bank=4;
                FMemoryWriter stream(r->Bytes,true);
                auto store=[&](auto&... values){((stream<<values),...);};
                r->Schema=schema;
                old.Fields(store,schema>=702,schema>=703,schema>=704);
                r->Phase=phase;
                r->Checksum=int32(FCrc::MemCrc32(r->Bytes.GetData(),r->Bytes.Num()));
                return UGameplayStatics::SaveGameToSlot(r,TEXT("PrismVerificationOnly_4"),0)&&ReadSlot(4);
            };
            if(!prior(P::YardFilm,17.f)||FMath::Abs(ResumeAt-41.f)>.05f){fail(TEXT("original yard"));return;}
            if(!prior(P::YardFilm,45.f)||FMath::Abs(ResumeAt-41.f)>.05f){fail(TEXT("legacy yard"));return;}
            if(!prior(P::YardFilm,73.f,702)||FMath::Abs(ResumeAt-41.f)>.05f){fail(TEXT("702 yard"));return;}
            if(!prior(P::YardFilm,34.f,702)||FMath::Abs(ResumeAt-18.f)>.05f){fail(TEXT("702 works"));return;}
            if(!prior(P::LegacyIntercept,14.f)||J.PhaseId!=P::FlareFilm||J.SpareA||J.SpareB||ResumeAt!=0.f){
                fail(TEXT("legacy shield slot"));return;}
            if(!prior(P::Pilotage,3.5f)||J.Yaw!=12||J.YawSpeed||J.Bank||J.Rigid.RollSpeed){fail(TEXT("legacy rudder"));return;}
            J.YawSpeed=1.1f;J.Rigid.Feed(.8,0,0,1.,.05);
            const float port=J.Rigid.Valve[0];
            if(port<=0||!StoreSlot(4,true)||!ReadSlot(4)||J.YawSpeed!=1.1f||J.Rigid.Valve[0]!=port){
                fail(TEXT("updated rudder save"));return;}
            if(!prior(P::Checklist,0.f,703)||J.Marks||J.Testing()||J.Console.ReserveUsed){
                fail(TEXT("legacy dry test"));return;}
            Act(U::Inspect,2);J.TestTick(3.1375);
            if(!StoreSlot(4,true)){fail(TEXT("store active checks"));return;}
            J.TestTick(30.);
            if(!ReadSlot(4)||J.Console.Running!=2||J.Marks||Detecting()||
               FMath::Abs(J.Console.Elapsed-3.1375)>.00001||J.TestTick(4.60)!=2||J.Marks!=4){
                fail(TEXT("check did not resume at the correct instrument"));return;}
            if(!prior(P::Safing,0.f,703)||J.Console.Remaining()!=30.f){
                fail(TEXT("legacy emergency"));return;}
            TickReserve(2.71f);
            if(!ReadSlot(0)||J.Interlocks!=1||FMath::Abs(J.Console.Remaining()-27.29f)>.001f){
                fail(TEXT("wake circuit autosave"));return;}
            TickReserve(9.125f);
            const double battery=J.Console.ReserveUsed;
            if(!StoreSlot(4,true)){fail(TEXT("store reserve"));return;}
            J.Console.ReserveUsed=28.;
            if(!ReadSlot(4)||J.Interlocks!=3||J.Console.ReserveUsed!=battery||!(VoiceCues&64)||
                FMath::Abs(PhaseAge-float(battery))>.001f){fail(TEXT("emergency continuity"));return;}
            Act(U::Shutdown);
            if(!J.Console.Closing||!StoreSlot(4,true)||!ReadSlot(4)||J.Console.Remaining()>.541f||
                J.SafingTick(.50)||!J.SafingTick(.041)){
                fail(TEXT("soft shutdown checkpoint"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_SERVICE_SAVES_OK 701 702 703 704, inspection, automatic and manual interlocks, battery"));
            Go(P::Pilotage);Open(U::Pause);Open(U::DeckRegister);Open(U::Works);break;}
        case 37:
            Back();Back();Back();
            if(Page||WorldOff||Scene!=1||!J.IsFlight()){fail(TEXT("flight camera restoration"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_WORKS_PROOF_OK"));
            pass();return;
        default:fail(TEXT("unexpected atlas state"));return;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismBook"))){
        if(TickCount>1260){fail(TEXT("reading timeout"));return;}
        if(TickCount%16)return;
        if(!Check){Open(U::Credits);++Check;return;}
        if(Check==1){still(TEXT("01-Credits"));++Check;return;}
        if(Check==2){Back();Open(U::Settings);Act(U::VideoMode,2);++Check;return;}
        if(Check==3){
            if(PPText::MovieCaptions()){fail(TEXT("initial captions"));return;}
            Act(U::ToggleCaptions);
            if(!PPText::MovieCaptions()){fail(TEXT("enable captions"));return;}
            Act(U::ToggleCaptions);
            if(PPText::MovieCaptions()){fail(TEXT("disable captions"));return;}
            still(TEXT("02-Settings"));++Check;return;
        }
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
            const auto* bookmark=EosText::LogCue(0,3);
            if(!bookmark||!Reading||!WorldOff||Film||LogStart!=3||FMath::Abs(MediaTime-bookmark->A)>.001f||PPText::MovieCaptions()){
                fail(TEXT("bookmark restore with captions off"));return;
            }
            Act(U::LogAdvance,-1);LastCheck=0;LastAlert=0;++Check;return;
        }
        const int id=Check-10;
        if(id>=6){
            if(!LastCheck||LastCheck!=expectedCaptions()){fail(TEXT("missing transcript lines"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_TRANSCRIPT_OK cues=%d"),LastCheck);
            pass();return;
        }
        if(id==2&&J.PhaseId==P::FlareFilm&&Reading&&WorldOff){++Check;return;}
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
        static int32 expectedSite=0;
        if(MediaBad||StepTime>51.f){fail(TEXT("transport timeout"));return;}
        switch(Check){
        case 0:
            if(PPText::MovieCaptions()){fail(TEXT("captions on by default"));return;}
            StartRun(false);expectedSite=J.Shore;
            if(expectedSite<2){fail(TEXT("no new impact seed"));return;}
            ++Check;break;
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
            // A save from the default-off state must not revert the user's
            // display preference on resume.
            Act(U::ToggleCaptions);
            if(!PPText::MovieCaptions()||!Film->IsPaused()){fail(TEXT("paused caption toggle"));return;}
            Back();++Check;break;
        case 3:
            if(MediaTime<6.6f)return;
            J.Shore=0;
            if(!ReadSlot(1)||expectedSite!=J.Shore){fail(TEXT("load reel and impact coordinate"));return;}
            ++Check;break;
        case 4:
            if(!FrameLive||MediaTime<2.85f)return;
            if(!PPText::MovieCaptions()){fail(TEXT("caption choice lost on resume"));return;}
            if(!SeekDone||LowBitrate!=FParse::Param(FCommandLine::Get(),TEXT("PPCompact"))||FMath::Abs(MediaTime-LastCheck*.001f)>1.66f){fail(TEXT("seek position"));return;}
            ++Check;break;
        case 5:
            if(MediaTime>7.77f){still(TEXT("02-Resume"));++Check;}
            break;
        case 6:
            if(MediaTime>9.1f){
                Act(U::ToggleCaptions);
                if(PPText::MovieCaptions()||!FrameLive){fail(TEXT("live caption toggle"));return;}
                UE_LOG(LogTemp,Display,TEXT("PRISM_CAPTIONS_OK off, paused, resumed, off"));
                Act(U::SkipClip);++Check;
            }break;
        case 7:
            if(J.PhaseId!=P::Checklist||WorldOff){fail(TEXT("handoff from video"));return;}
            for(int n=0;n<3;++n){Act(U::Inspect,n);J.TestTick(P::Commissioning::Duration[n]);}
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
            if(FrameLive&&MediaTime>4.1f){
                CaptionToolsUntil=Uptime+1.f;
                still(TEXT("03-Thrust"));++Check;
            }break;
        case 10:
            if(MediaTime>4.8f){Act(U::SkipClip);++Check;}
            break;
        case 11:
            if(J.PhaseId!=P::Destination||WorldOff){fail(TEXT("thrust handoff"));return;}
            Act(U::Chart);
            if(J.PhaseId!=P::Handoff||expectedSite!=J.Shore){fail(TEXT("course changed crash coordinate"));return;}
            UE_LOG(LogTemp,Display,TEXT("REGISTERED_IMPACT_OK retained through save, reload and handoff"));
            pass();break;
        default:fail(TEXT("transport state"));break;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismMedia"))){
        static const bool ink=FParse::Param(FCommandLine::Get(),TEXT("PrismInk"));
        static const bool timing=FParse::Param(FCommandLine::Get(),TEXT("PrismTiming"));
        static FReelTiming8 samples;
#if PLATFORM_WINDOWS
        const bool listen=FParse::Param(FCommandLine::Get(),TEXT("MeridianMaster"));
        static int movements=0;
        static TWeakObjectPtr<UAudioComponent> bridgeVoice;
        if(listen){
            if(Check==7){if(StepTime>2.61f)pass();return;}
            auto* dev=static_cast<Audio::FMixerDevice*>(GetWorld()->GetAudioDeviceRaw());
            auto* driver=dev?dev->GetAudioMixerPlatform():nullptr;
            if(!driver||!driver->IsNonRealtime()){fail(TEXT("private film mixer"));return;}
            if(!Check)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,305.f);
            if(InFilm()&&FrameLive&&MediaTime>1.f){
                int now=P::ReelOf(J.PhaseId);
                if(PlayingMovement!=now||!IsValid(Orchestra)){fail(TEXT("score left picture"));return;}
                if(now==2)bridgeVoice=Orchestra;
                if(now==3&&(movements&8)==0&&bridgeVoice.Get()!=Orchestra.Get()){
                    fail(TEXT("broken continuous take"));return;
                }
                movements|=1<<now;
            }
            static_cast<Audio::FMixerPlatformNonRealtime*>(driver)->RenderAudio(double(dt));
        }
#endif
        if(timing&&ink){fail(TEXT("use separate timing and cue passes"));return;}
        static int32 cueIndex=0,shown=0;
        static double firstFrame=0;
        static float lastFrameTime=0;
        static int firstTick=0;
        if(Check==0){
            if(PPText::MovieCaptions()){fail(TEXT("caption default"));return;}
            // The glyph audit explicitly opts in. Timed runs use the normal
            // default and neither test writes a user setting.
            if(ink)Act(U::ToggleCaptions);
            ++Check;Go(P::YardFilm);return;
        }
        const float duration=P::ClipDuration[Check-1];
        if(MediaBad||StepTime>duration+28.f){fail(TEXT("decoder stall"));return;}
        const bool continuous=Check==3&&J.PhaseId==P::FlareFilm;
        if(InFilm()&&!continuous){
            if(FrameLive)lastFrameTime=MediaTime;
            if(FrameLive&&!firstFrame){firstFrame=FPlatformTime::Seconds();firstTick=TickCount;}
            if(timing){
                if(FrameLive)samples.Point(MediaTime);
                return;
            }
            if(MediaTime>4.f&&!LastAlert){LastAlert=1;still(*FString::Printf(TEXT("Movie%d"),Check));}
            if(Check==3&&LastAlert==1&&MediaTime>duration-2.75f){LastAlert=2;still(TEXT("Approach-tail"));}
            if(Check==3&&LastAlert==2&&MediaTime>duration-.93f){LastAlert=3;still(TEXT("Approach-exit"));}
            if(ink&&FrameLive&&!FScreenshotRequest::IsScreenshotRequested()){
                const auto* row=EosText::LogCue(Check-1,cueIndex);
                if(row&&MediaTime>=.5f*(row->A+row->B)){
                    FString name;
                    const TCHAR* line=EosText::Cue(Check-1,MediaTime,name);
                    if(MediaTime>=row->B||!line[0]||name!=row->Track){fail(TEXT("missed live caption"));return;}
                    ++cueIndex;
                    ++shown;
                    still(*FString::Printf(TEXT("Cue%02d"),shown));
                }
            }
            return;
        }
        const double played=FPlatformTime::Seconds()-firstFrame;
        if(J.PhaseId!=P::NextAfterReel[Check-1]||lastFrameTime<P::ClipDuration[Check-1]-.92f||
            !firstFrame||played<P::ClipDuration[Check-1]-1.){fail(TEXT("early cut"));return;}
        UE_LOG(LogTemp,Display,TEXT("PRISM_CLOCK reel=%d elapsed=%.3f frames=%d gameHz=%.2f"),Check-1,
            played,TickCount-firstTick,(TickCount-firstTick)/played);
        if(timing&&!samples.Report(Check-1)){fail(TEXT("no live clock"));return;}
        firstFrame=0;lastFrameTime=0;
        if(ink&&EosText::LogCue(Check-1,cueIndex)){fail(TEXT("last caption skipped"));return;}
        cueIndex=0;
        if(Check==6){
            if(ink&&(!shown||shown!=expectedCaptions())){fail(TEXT("caption count"));return;}
#if PLATFORM_WINDOWS
            if(listen){
                if(movements!=63){fail(TEXT("reel cue coverage"));return;}
                UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                    TEXT("PrivatePrint"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
                UE_LOG(LogTemp,Display,TEXT("MERIDIAN_MEDIA_OK 6"));
                StepTime=0;Check=7;return;
            }
#endif
            pass();return;
        }
        StepTime=0;LastAlert=0;
        constexpr int phases[]={P::YardFilm,P::SleepFilm,P::RingFilm,P::FlareFilm,P::HullFilm,P::DescentFilm};
        if(continuous){++Check;return;}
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
            Go(P::Checklist);for(int32 i=0;i<3;++i){Act(U::Inspect,i);J.TestTick(P::Commissioning::Duration[i]);}Act(U::Depart);
            Check=10;return;
        case 10:
            if(!J.IsFlight()){fail(TEXT("flight state"));return;}
            for(int32 i=0;i<900&&!J.FlyingComplete();++i)J.Steer(.0333f,0,0,false,true);
            if(!J.FlyingComplete()){fail(TEXT("flight assist"));return;}
            if(P::NextAfterReel[2]!=P::FlareFilm){fail(TEXT("continuous interception"));return;}
            Go(P::RingFilm);Act(U::SkipClip);break;
        case 11:
            if(J.PhaseId!=P::FlareFilm){fail(TEXT("intercept skipped to wrong reel"));return;}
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
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismMeeting"))){
        // Optional motion review uses one newly rendered frame per 1/60 s.
        // Only capture the game viewport. Skip the fixture setup and the cut
        // between the two greetings. The regular suite stays at 30 Hz.
        const bool motion=FParse::Param(FCommandLine::Get(),TEXT("PrismMotion"));
        const int cue=motion?TickCount/2:TickCount;
        if(motion){
            const int frame=TickCount-70;
            if(cue>=35&&cue<195)still(*FString::Printf(TEXT("Meeting-%04d"),frame));
            if(cue>=200&&cue<388)still(*FString::Printf(TEXT("Meeting-%04d"),frame-10));
            if(TickCount%2)return;
        }
        auto card=[&](const TCHAR* name){if(!motion)still(name);};
        // A crew of one may open the passage before starting another berth.
        // Only seed repairs. Both awakenings must dispatch the real scene.
        if(cue==10){
            StartRun(true);PhaseAge=6;Act(U::Boot);Tutorial=false;Act(U::Wake,P::Pilot);
            if(!s.Started||s.First!=P::Pilot){fail(TEXT("first arrival"));return;}
            Act(U::PickPage,U::Crew);Act(U::ReplayShot);
            if(Page!=U::Crew){fail(TEXT("premature replay"));return;}
            Back();
        }
        if(cue==31){
            s.D[P::Switchyard].Tier=s.D[P::Passage].Tier=1;s.Stage=2;
            if(s.Connect(P::Power)!=P::Accepted){fail(TEXT("power after repairs"));return;}
            Act(U::PickPage,U::Crew);Act(U::Wake,P::Mechanic);
        }
        if(cue>=31&&cue<196&&(Page!=U::Editorial||Slide!=1||s.AwakeCount()!=2)){
            fail(TEXT("second arrival on open route"));return;
        }
        if(cue==69)card(TEXT("01-Steps"));
        if(cue==109)card(TEXT("02-Answer"));
        if(cue==158)card(TEXT("03-Pair"));
        if(cue==196){
            Act(U::IntroNext);
            if(Page||s.AllowWake(P::Geologist)!=P::NoPath){fail(TEXT("missing life support"));return;}
            if(s.Connect(P::Life)!=P::Accepted){fail(TEXT("life after repairs"));return;}
            Act(U::PickPage,U::Crew);Act(U::Wake,P::Geologist);
        }
        if(cue>=196&&cue<388&&(Page!=U::Editorial||Slide!=2||s.AwakeCount()!=3)){
            fail(TEXT("third arrival"));return;
        }
        if(cue==221)card(TEXT("04-Sill"));
        if(cue==246)card(TEXT("05-Welcome"));
        if(cue==302)card(TEXT("06-Turn"));
        if(cue==354)card(TEXT("07-Three"));
        if(cue==388){
            Act(U::IntroNext);
            if(Page||!Surface()){fail(TEXT("return to command"));return;}
            if(motion){pass();return;}
            Act(U::ResetMap);MapZoom=2.17f;
        }
        if(cue==439)card(TEXT("08-Shelf"));
        if(cue==444){MapZoom=1.06f;Center=FVector2D(0.,-21500.);}
        if(cue==501)card(TEXT("09-Fault"));
        if(cue==515){
            Check=s.HistoryHead;LastCheck=s.Clock;Passes=FMath::RoundToInt(s.Charge*1000.f);
            Act(U::PickPage,U::Crew);
        }
        if(cue==554)card(TEXT("10-Replay"));
        if(cue==559)Act(U::ReplayShot);
        if(cue==688){
            if(Page!=U::Editorial||Slide!=2||s.HistoryHead!=Check||LastCheck!=s.Clock||
               Passes!=FMath::RoundToInt(s.Charge*1000.f)){fail(TEXT("replay changed campaign"));return;}
            card(TEXT("11-Reunion"));
        }
        if(cue==698){
            Act(U::IntroNext);
            if(Page||!Surface()){fail(TEXT("close reunion"));return;}
            pass();
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismLoadingProof"))&&FParse::Param(FCommandLine::Get(),TEXT("PrismMotion"))){
        // Capture one revolution from the actual composited viewport.
        const int32 number=TickCount-15;
        if(number>=0&&number<424)still(*FString::Printf(TEXT("Chart-%04d"),number));
        if(number>=430)pass();
        return;
    }
    // Rehearse the exact same test manoeuvre in real time to print only
    // the game submix. Screenshot capture uses a separate fixed-step pass.
    auto rehearsal=[this](int frame){
        ControlAxis=FVector2D::ZeroVector;
        if(frame>=0&&frame<165)ControlAxis.X=1;
        if(frame>=365&&frame<481)ControlAxis.Y=1;
        Down.Op=frame>=561&&frame<768?PrismUI::ManualBurn:PrismUI::Nothing;
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismFlightAudio"))){
        static double begun=0;
        if(!Check){
            FApp::SetVolumeMultiplier(.052f);FApp::SetUnfocusedVolumeMultiplier(1.f);
            VolumeLevel=10;MusicLevel=0;
            Go(P::Pilotage);Act(U::PilotCamera);PilotElevation=1.f;
            begun=FPlatformTime::Seconds();++Check;return;
        }
        if(Check==1){
            if(FPlatformTime::Seconds()-begun<2.731)return;
            if(NozzlePickups.Num()!=P::Prop::Count){fail(TEXT("pickup bus"));return;}
            UAudioMixerBlueprintLibrary::StartRecordingOutput(this,16.f);
            begun=FPlatformTime::Seconds();++Check;return;
        }
        const double clock=FPlatformTime::Seconds()-begun;
        const int32 frame=FMath::FloorToInt(clock*60.);
        rehearsal(frame);
        if(frame>=323&&Check==2){Act(U::PilotCamera);++Check;}
        int heard=0;
        for(int i=0;i<NozzlePickups.Num();++i)if(NozzlePickups[i]&&NozzlePickups[i]->IsPlaying()){
            ++heard;
            const auto& p=P::Prop::Trim[i];
            const auto pos=Vessel->GetActorTransform().TransformPosition(100.*FVector(p.X,p.Y,p.Z));
            if(!NozzlePickups[i]->GetComponentLocation().Equals(pos,.25)){fail(TEXT("off-axis pickup"));return;}
        }
        if(heard>0&&frame<163)Passes|=1;
        if(heard>0&&frame>=192&&frame<246)Passes|=2;
        if(heard>0&&frame>=391&&frame<468)Passes|=4;
        if(Check==3&&clock>=14.21){
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                TEXT("FlightPickupTest"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
            ++Check;
        }
        if(clock>15.54){
            if(Passes!=7){fail(TEXT("unheard pickup"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_FLIGHT_STEMS_OK mask=%d"),Passes);pass();
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismVectorProof"))){
        const int32 frame=TickCount-32;
        const bool sequence=FParse::Param(FCommandLine::Get(),TEXT("PrismMotion"));
        if(TickCount==10){Go(P::Pilotage);Act(U::PilotCamera);PilotElevation=1.f;}
        if(frame<0)return;
        if(J.PhaseId!=P::Pilotage||!TrimPods||TrimJets.Num()!=48||!Vessel){
            fail(TEXT("RCS assets"));return;
        }
        const FTransform basis=Vessel->GetActorTransform();
        for(int idx=0;idx<P::Prop::Count;++idx){
            const auto& valve=P::Prop::Trim[idx];
            const FVector port(valve.X,valve.Y,valve.Z);
            const FVector direction(valve.Ex,valve.Ey,valve.Ez);
            const bool on=J.Rigid.Valve[idx]>.009f;
            auto* ribbon=TrimJets[4*idx].Get();
            if(on!=ribbon->IsVisible()||on!=TrimLamps[idx]->IsVisible()||
               !ribbon->GetComponentLocation().Equals(basis.TransformPosition(port*100.),.05)||
               !ribbon->GetForwardVector().Equals(basis.TransformVectorNoScale(direction),.0001)){
                fail(TEXT("wrong firing hardpoint"));return;
            }
        }
        rehearsal(frame);
        if(frame==58&&!(J.Rigid.Valve[0]>.9f&&J.Rigid.Valve[7]>.9f&&!J.Rigid.Valve[1]&&J.YawSpeed>0)){
            fail(TEXT("right turn"));return;
        }
        if(frame==209&&!(J.Rigid.Valve[1]>.9f&&J.Rigid.Valve[6]>.9f&&!J.Rigid.Valve[0]&&J.YawSpeed>0)){
            fail(TEXT("retro pair"));return;
        }
        if(frame==323)Act(U::PilotCamera);
        for(int k=0;k<6;++k){
            const auto& main=P::Prop::Main[k];
            if(!Jets[4*k]->GetComponentLocation().Equals(basis.TransformPosition(100.*FVector(main.X,main.Y,main.Z)),.05)
                ||!Jets[4*k]->GetForwardVector().Equals(basis.TransformVectorNoScale(FVector(main.Ex,main.Ey,main.Ez)),.0001)){
                fail(TEXT("wrong main nozzle"));return;
            }
        }
        if(frame==684&&J.Throttle<.8f){fail(TEXT("drive not responding"));return;}
        if((sequence&&frame<840)||frame==58||frame==158||frame==209||frame==337||frame==423||frame==533||frame==684)
            still(*FString::Printf(TEXT("Turn-%04d"),frame));
        if(frame>=846){
            UE_LOG(LogTemp,Display,TEXT("RCS_CHECKED frames=%d ports=%d pose direction response and reverse"),frame,P::Prop::Count);
            pass();
        }
        return;
    }
    if(TickCount==10)still(TEXT("01-Title"));
    if(TickCount==14)Open(U::Settings);
    if(TickCount==24)still(TEXT("02-Settings"));
    if(TickCount==28){Open(0);Go(P::Checklist);Act(U::Inspect,1);}
    if(TickCount==44){
        if(!PumpCover||!PumpRupture||!VesselSkin||CoolingLeaves.Num()!=18||
           !PumpCover->IsVisible()||PumpRupture->IsVisible()||!CoolingLeaves[0]->IsVisible()){
            fail(TEXT("preflight pressure case"));return;
        }
        still(TEXT("03-Hull"));
    }
    if(TickCount==45&&FParse::Param(FCommandLine::Get(),TEXT("PrismInk"))){
        Act(U::PickPage,U::DeckRegister);Act(U::PickDeck,114);
        if(Page!=U::DeckRegister||DeckIndex!=114){fail(TEXT("deck register"));return;}
        PageAge=1.f;still(TEXT("03B-Dock"));
    }
    if(TickCount==47&&Page==U::DeckRegister){Act(U::Close);if(Page){fail(TEXT("close register"));return;}}
    if(TickCount==48)Go(P::Pilotage);
    if(TickCount==66)still(TEXT("04-Pilot"));
    if(TickCount==70)Go(P::Destination);
    if(TickCount==87)still(TEXT("05-Course"));
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismInk"))){
        if(TickCount==88){Go(P::Handoff);PhaseAge=1.2f;}
        if(TickCount==89)still(TEXT("05B-Standby"));
    }
    if(TickCount==90){Go(P::Pilotage);Act(U::PilotCamera);}
    if(TickCount>=90&&TickCount<=111)ControlAxis={1,0};
    if(TickCount==111)still(TEXT("06-Trim"));
    if(TickCount==115)Go(P::LastBurn);
    if(TickCount==136)still(TEXT("07-Burn"));
    if(TickCount==140)Go(P::Safing);
    if(TickCount==154){
        if(DriveCondition!=1||PumpCover->IsVisible()||!PumpRupture->IsVisible()||
           CoolingLeaves.Last()->IsVisible()||Jets.IsEmpty()||Jets[0]->IsVisible()){
            fail(TEXT("intact engine after impact"));return;
        }
        still(TEXT("08-Latch"));
    }
    if(TickCount==158){Go(P::SelfCheck);PhaseAge=6.1f;}
    if(TickCount==180)still(TEXT("09-Cold"));
    if(TickCount==184)Act(U::Boot);
    if(TickCount==196){
        if(Scene!=5||!Bed||!ReturnPad||!ClearFilm||!PrivacyFilm||ReturnPad->IsVisible()||!BedLight||!BeatMarker||!Cleaner||!Cleaner->IsVisible()||BedTags.Num()!=3||
           !BedTags[0]||!BedTags[0]->IsVisible()||!BedTags[1]||BedTags[1]->IsVisible()){
            fail(TEXT("cold berth 065 unavailable"));return;
        }
        still(TEXT("10-Crew"));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismInk"))){
        if(TickCount==197)Act(U::PickUnit,P::Geologist);
        if(TickCount==198){
            if(Cleaner->IsVisible()||BedTags[0]->IsVisible()||!BedTags[1]->IsVisible()){
                fail(TEXT("wrong bay for geologist"));return;
            }
            still(TEXT("10B-Bay069"));
        }
        if(TickCount==199)Act(U::PickUnit,P::Mechanic);
        if(TickCount==210)Open(U::Crew);
        if(TickCount==215)still(TEXT("10C-Standby"));
        if(TickCount==216)Act(U::PickUnit,P::Mechanic);
        if(TickCount==218){
            if(BeatMarker->IsVisible()||!s.A[P::Mechanic].Awake||!ReturnPad->IsVisible()||Bed->GetMaterial(11)!=ClearFilm.Get()){
                fail(TEXT("false trace on a vacant bay"));return;
            }
            still(TEXT("10D-Vacant"));
        }
        if(TickCount==219)Open(U::Closed);
    }
    if(TickCount==200){Tutorial=false;Act(U::Wake,P::Mechanic);}
    if(TickCount==227){
        if(Handheld){
            bool hidden=false;
            if(Ship->WreckSkin)for(int i=12;i<Ship->WreckSkin->GetNumSections();++i){
                const auto* p=Ship->WreckSkin->GetProcMeshSection(i);
                if(p&&!p->ProcIndexBuffer.IsEmpty()&&!p->bSectionVisible&&p->bEnableCollision)hidden=true;
            }
            if(Ship->SurveyBlocks.Num()!=P::Sites-1){fail(TEXT("lost district worksite"));return;}
            for(const auto& district:Ship->SurveyBlocks){
                const auto* small=district->GetProcMeshSection(1);
                if(!small||small->bSectionVisible){fail(TEXT("overhead side faces"));return;}
            }
            auto* drift=Ship->DriftRocks.Get();
            if(!drift||drift->GetNumSections()!=4){fail(TEXT("missing boulder rings"));return;}
            for(int32 band=0;band<2;band++){
                const auto* full=drift->GetProcMeshSection(band);
                const auto* sky=drift->GetProcMeshSection(band+2);
                if(!full||!sky||!full->bEnableCollision||sky->bEnableCollision||full->bSectionVisible||
                   !sky->bSectionVisible||full->ProcIndexBuffer.Num()!=sky->ProcIndexBuffer.Num()){
                    fail(TEXT("rock collision or draw list"));return;
                }
                for(int k=0;k<full->ProcIndexBuffer.Num();k++){
                    const auto& a=full->ProcVertexBuffer[full->ProcIndexBuffer[k]];
                    const auto& b=sky->ProcVertexBuffer[sky->ProcIndexBuffer[k]];
                    if(a.Position!=b.Position||a.UV0!=b.UV0){fail(TEXT("boulder silhouette"));return;}
                }
            }
            if(!SurveyGrid||!SurveyGrid->IsVisible()||Ship->GroundCover->IsVisible()||!hidden){
                fail(TEXT("aerial survey coverage"));return;
            }
        }
        still(TEXT("11-Frost"));
    }
    if(TickCount==230){MoveTo(P::Switchyard);Act(U::PickUnit,P::Mechanic);}
    if(TickCount==257)still(TEXT("12-Site"));
    if(TickCount==260){Act(U::Work,P::Build);Act(U::FocusAgent,0);}
    if(TickCount==288){
        if(Handheld){
            if(!Ship->DriftRocks->GetProcMeshSection(0)->bSectionVisible||
               Ship->DriftRocks->GetProcMeshSection(2)->bSectionVisible){
                fail(TEXT("near boulder normals"));return;
            }
            for(const auto& district:Ship->SurveyBlocks)if(!district->GetProcMeshSection(1)->bSectionVisible){
                fail(TEXT("missing close range hardware"));return;
            }
            for(const auto& tile:Ship->SurveyTiles)if(!tile->IsVisible()){
                fail(TEXT("missing near field"));return;
            }
            for(int i=12;i<Ship->WreckSkin->GetNumSections();++i){
                const auto* p=Ship->WreckSkin->GetProcMeshSection(i);
                if(p&&!p->ProcIndexBuffer.IsEmpty()&&!p->bSectionVisible){
                    fail(TEXT("missing detail at ground level"));return;
                }
            }
        }
        still(TEXT("13-Engineer"));
    }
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
