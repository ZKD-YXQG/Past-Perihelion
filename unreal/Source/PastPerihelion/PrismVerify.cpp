// SPDX-License-Identifier: MIT
#include "PrismVerify.h"
#include "PrismPawn.h"
#if PLATFORM_WINDOWS
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Sound/SoundWave.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace PrismVerify {
bool Active(){
    static const bool enabled=[]{
        FString profile;
        return FParse::Param(FCommandLine::Get(),TEXT("PPVerifyInstall"))&&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
            FParse::Value(FCommandLine::Get(),TEXT("UserDir="),profile)&&
            !profile.IsEmpty()&&!FPaths::IsRelative(profile);
    }();
    return enabled;
}
void Tick(APrismPawn& game){
    // Exercise the normal cooked content and media backends. Only screenshots
    // rendered by our own offscreen viewport go in the isolated report folder.
    namespace P=PP7;
    namespace U=PrismUI;
    enum : int { Scan=2, Pressure, Main, Trim, Deflection, Breathing, Fly,
        Reserve=14, LastSeconds, Descent, Survivors=18, Unseen, Acquired, Lost };
    static constexpr int steps[]={P::Atrium,P::YardFilm,P::Checklist,P::Checklist,P::Checklist,P::Checklist,
        P::Checklist,P::Checklist,P::Pilotage,P::SleepFilm,P::RingFilm,P::FlareFilm,P::LastBurn,P::HullFilm,
        P::Safing,P::Safing,P::DescentFilm,P::SelfCheck,P::Field,P::Field,P::Field,P::Field};
    static_assert(UE_ARRAY_COUNT(steps)==Lost+1);
    static const FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Install010"));
    static int stage=0,plate=0;
    static double start=FPlatformTime::Seconds();
    static FString report=TEXT("Past Perihelion 0.1.0\n");
    static FString picture;
    static bool stopped=false;
    if(stopped)return;
    IFileManager& disk=IFileManager::Get();
    auto finish=[&](const TCHAR* result,int code){
        stopped=true;
        disk.MakeDirectory(*dir,true);
        report+=FString::Printf(TEXT("%s step=%d\n"),result,stage);
        FFileHelper::SaveStringToFile(report,*(dir/TEXT("Check.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,code);
    };
    static double batteryStarted=0.;
    if(stage==LastSeconds&&game.J.PhaseId==P::DescentFilm&&!picture.IsEmpty()){
        const double spent=FPlatformTime::Seconds()-batteryStarted;
        if(spent<29.50||spent>32.||disk.FileSize(*picture)<1){
            finish(TEXT("Reserve timing outside bounds"),23);return;
        }
        report+=FString::Printf(TEXT("CUTOFF_OK elapsed=%.3f\n"),spent);
        stage=Descent;picture.Reset();start=FPlatformTime::Seconds();
    }
    if(stage<0||stage>=UE_ARRAY_COUNT(steps)||steps[stage]!=game.J.PhaseId){
        finish(TEXT("Unexpected handoff"),1);return;
    }
    if(FPlatformTime::Seconds()-start>40.0||game.MediaBad||game.Reading){
        finish(TEXT("Player or viewport unavailable"),2);return;
    }
    if(!picture.IsEmpty()){
        if(FScreenshotRequest::IsScreenshotRequested()||disk.FileSize(*picture)<1)return;
        if(stage==LastSeconds)return; // the hardware timer must end this phase
        if((stage==Pressure||stage==Deflection||stage==Breathing)&&game.J.Testing())return;
        if(stage==Scan&&game.Detecting())return;
        picture.Reset();
        if(!stage){
            ++plate;start=FPlatformTime::Seconds();
            if(plate==1){game.Open(PrismUI::Works);return;}
            if(plate==2){game.Act(PrismUI::WorksLayer,3);game.PageAge=0;return;}
            if(plate==3){game.Act(PrismUI::WorksLayer,6);game.Act(PrismUI::WorksMark,6);game.PageAge=0;return;}
            if(plate>=4&&plate<=6){
                if(plate==5)game.Act(PrismUI::WorksAdjust,101);
                game.Act(PrismUI::WorksAdjust,8+plate);
                game.PageAge=0;return;
            }
            game.Back();
            if(game.Scene||game.Page||!game.WorldOff||!game.WorkParts.IsEmpty()){
                finish(TEXT("Archive did not close"),9);return;
            }
        }
        if(++stage>=UE_ARRAY_COUNT(steps)){finish(TEXT("INSTALL_OK"),0);return;}
        start=FPlatformTime::Seconds();
        // Use normal controls for the scan, a first awakening and a return
        // trip. These branches run only in the isolated offscreen probe.
        if(stage==Reserve)batteryStarted=start;
        if(stage==LastSeconds||stage==Trim||stage==Deflection)return;
        if(stage==Pressure||stage==Main||stage==Breathing){
            const int row=stage==Pressure?0:stage==Main?1:2;
            if(game.J.Marks!=(1<<row)-1){finish(TEXT("Early completion"),19);return;}
            game.Act(U::Inspect,row);
            if(!game.J.Testing()){finish(TEXT("Inspection declined"),19);return;}
            return;
        }
        if(stage==Fly){
            if(!game.J.ReadyForDeparture()){finish(TEXT("Departure interlock"),19);return;}
            game.Act(U::Depart);return;
        }
        if(stage==Unseen){
            game.Tutorial=false;game.bPauseOnNotice=false;
            game.Act(U::Wake,P::Mechanic);
            game.Act(U::SelectSite,P::Stores);game.Act(U::PickUnit,P::Rook);
            game.PhaseAge=0;return;
        }
        if(stage==Acquired){
            game.Act(U::ScanSector);
            if(game.J.S.A[P::Rook].Duty!=P::Recon){finish(TEXT("Survey unavailable"),15);return;}
            game.Act(U::Speed,4);return;
        }
        if(stage==Lost){game.Act(U::Speed,8);return;}
        game.Go(steps[stage]);return;
    }
    // At the survivor prompt the simulation phase is intentionally frozen.
    // The modal's own clock continues to run while the crew waits for orders.
    if((game.Page?game.PageAge:game.PhaseAge)<1.37f)return;
    if(stage==Scan&&game.PhaseAge<2.79f)return;
    if(!stage&&plate>0){
        constexpr int expected[]={0,0,3,6,6,6,6};
        if(game.Page!=PrismUI::Works||game.Scene!=6||game.WorkMode!=expected[plate]||
            game.WorldOff||game.WorkMissing||game.WorkDirty||game.WorkParts.Num()!=23||
            !game.WorkParts[plate==1?2:plate==2?12:17]){
            finish(TEXT("Ship archive missing"),8);return;
        }
        if(plate>=4){
            if(game.WorkTrace!=plate-3||game.DeckIndex!=(plate==4?72:74)||
               (plate==5&&(!game.WorkParts[4]||!game.WorkParts[10]))||
               (plate==6&&(!game.WorkParts[8]||!game.WorkParts[14]))){
                finish(TEXT("Missing room connection"),10);return;
            }
            report+=FString::Printf(TEXT("ROOM_OK circuit=%d index=%d\n"),game.WorkTrace,game.DeckIndex);
        }else report+=FString::Printf(TEXT("WORKS_OK layer=%d\n"),game.WorkMode);
        picture=dir/FString::Printf(TEXT("Plate-%02d.png"),plate);
        FScreenshotRequest::RequestScreenshot(picture,false,false,false,FIntRect(),true);return;
    }
    if(!stage){
        // Check the actual bindings, including the night-side maps. Cardinality
        // alone rejected additional maps and could miss a substituted asset.
        constexpr const TCHAR* textures[]={
            TEXT("Home"),TEXT("Engineer"),TEXT("Geology"),TEXT("Flight"),
            TEXT("daymap"),TEXT("nightmap"),TEXT("clouds"),TEXT("Stars"),TEXT("Shear"),TEXT("Rifts")
        };
        constexpr const TCHAR* materials[]={
            TEXT("Echo"),TEXT("RelayCore"),TEXT("RelayShell"),TEXT("RelayField"),TEXT("Vacuum"),TEXT("BlueMarble"),TEXT("Facet"),TEXT("Aurora"),TEXT("SurveyIce"),
            TEXT("SurveyFar"),TEXT("LandingIce"),TEXT("Stillwater"),TEXT("ReturnGlass"),TEXT("Expedition")
        };
        auto binding=[&](const UObject* value,const TCHAR* prefix,const TCHAR* key){
            const FString wanted=FString::Printf(TEXT("/Game/Prism/%s%s.%s%s"),prefix,key,prefix,key);
            if(IsValid(value)&&value->GetPathName().Equals(wanted,ESearchCase::IgnoreCase))return true;
            report+=FString::Printf(TEXT("Expected %s\n"),*wanted);
            return false;
        };
        for(const TCHAR* key:textures){
            const auto* image=game.Art.FindRef(FName(key)).Get();
            if(!binding(image,TEXT("T_P7_"),key)){finish(TEXT("Texture missing"),3);return;}
            if(image->GetSizeX()<=0||image->GetSizeY()<=0){
                report+=FString::Printf(TEXT("Empty image %s\n"),key);
                finish(TEXT("Invalid texture dimensions"),3);return;
            }
        }
        for(const TCHAR* key:materials){
            if(!binding(game.Materials.FindRef(FName(key)).Get(),TEXT("M_"),key)){
                finish(TEXT("Material missing"),3);return;
            }
        }
        report+=FString::Printf(TEXT("ASSETS_OK textures=%d materials=%d\n"),
            int32(UE_ARRAY_COUNT(textures)),int32(UE_ARRAY_COUNT(materials)));
        constexpr const TCHAR* signals[]={
            TEXT("Carrier"),TEXT("Failure"),TEXT("Fuse"),TEXT("Grit"),TEXT("Light"),
            TEXT("Open"),TEXT("Scan"),TEXT("Shape"),TEXT("Stable"),TEXT("Strike"),TEXT("Vitals"),
            TEXT("Overload"),TEXT("Five"),TEXT("Pressure"),TEXT("Deflector"),TEXT("Support"),
            TEXT("SealRun"),TEXT("DriveRun"),TEXT("AirRun")
        };
        for(const TCHAR* signal:signals){
            const FString path=FString::Printf(TEXT("/Game/Prism/Signals/P9_%s.P9_%s"),signal,signal);
            const auto* clip=LoadObject<USoundWave>(nullptr,*path);
            if(!clip||clip->GetDuration()<=0.){
                report+=path+TEXT("\n");finish(TEXT("Missing signal"),3);return;
            }
        }
        report+=FString::Printf(TEXT("ECHO_OK clips=%d\n"),int32(UE_ARRAY_COUNT(signals)));
        disk.MakeDirectory(*dir,true);
    }
    FString info;
    if(game.InFilm()){
        if(!game.FrameLive||!game.Picture||!game.Film||game.MediaTime<3.61f)return;
        const int id=P::ReelOf(game.J.PhaseId);
        int w=game.Picture->GetWidth(),h=game.Picture->GetHeight();
        int tracks=game.Film->GetNumTracks(EMediaPlayerTrack::Audio);
        info=FString::Printf(TEXT(" reel=%d %dx%d audio=%d %.2fs"),id,w,h,tracks,game.MediaTime);
        if(w!=(game.LowBitrate?1920:3840)||h!=(game.LowBitrate?804:1608)||tracks!=1){
            report+=info+TEXT("\n");finish(TEXT("Unexpected streams"),4);return;
        }
    }else if(stage==Scan){
        if(!game.Optical||!game.Detecting()){finish(TEXT("Missing optical acquisition"),11);return;}
        info=TEXT(" ranging");
    }else if(stage>=Pressure&&stage<=Breathing){
        const float t=game.J.Console.Time();
        const float offsets[]={3.5f,3.6f,5.37f,7.44f,4.13f};
        int row=stage==Pressure?0:stage==Breathing?2:1;
        if(!game.J.Testing()||game.J.Console.Running!=row||game.J.Marks!=(1<<row)-1){
            finish(TEXT("Wrong or early result"),20);return;
        }
        if(t<offsets[stage-Pressure])return;
        if(!game.ReliefBuilt||game.InspectionParts.Num()!=19||game.GlassActive!=(row!=1)){
            finish(TEXT("Missing cutaway"),21);return;
        }
        if(stage==Main)for(int i=0;i<6;i++)if(!game.Jets[4*i]->IsVisible()){
            finish(TEXT("Missing main exhaust"),21);return;
        }
        if(stage==Trim){
            bool on=false;
            for(auto& lamp:game.TrimLamps)on|=lamp->IsVisible();
            if(!on){finish(TEXT("Missing trim exhaust"),21);return;}
        }
        if(stage==Deflection&&(!game.ShieldGlass||!game.ShieldGlass->IsVisible())){
            finish(TEXT("Field did not deploy"),21);return;
        }
        info=FString::Printf(TEXT(" TEST_OK system=%d at=%.3f"),row,t);
    }else if(stage==Reserve||stage==LastSeconds){
        float left=game.J.Console.Remaining();
        if(stage==LastSeconds&&left>2.46f)return;
        if(game.J.Console.Closing||(stage==LastSeconds&&game.J.Interlocks!=3)){
            finish(TEXT("Failsafe writes did not complete"),22);return;
        }
        info=FString::Printf(TEXT(" RESERVE_OK remaining=%.3f latch=%d"),left,game.J.Interlocks);
    }else if(stage>=Unseen){
        if(!game.Optical||!game.SightMap||game.Feeds<=0||!game.J.S.Started||game.J.Optics.Stable(game.J.S)){
            finish(TEXT("No degraded feed"),12);return;
        }
        if(stage==Unseen){
            if(game.J.Identified(P::Stores)){finish(TEXT("Survey target visible at wake"),13);return;}
            info=TEXT(" unknown");
        }else if(stage==Acquired){
            if(!game.Live(P::Stores))return;
            game.Act(U::Speed,0);
            info=TEXT(" camera");
        }else{
            if(game.J.S.A[P::Rook].Duty!=P::Idle||game.Live(P::Stores))return;
            if(!game.J.Identified(P::Stores)||game.J.MinutesSinceContact(P::Stores)<=0){
                finish(TEXT("Missing last-known contact"),14);return;
            }
            info=FString::Printf(TEXT(" stored=%d"),game.J.MinutesSinceContact(P::Stores));
        }
    }else if(stage==Survivors){
        if(!game.SiteArt||!game.Bed||!game.Cleaner||game.BedTags.Num()!=3||game.Scene!=5||game.Members.Num()!=P::Units||game.Page!=PrismUI::Crew){
            finish(TEXT("Missing survivors or units"),5);return;
        }
    }else if(game.J.PhaseId==P::LastBurn&&(!game.OrbitArt||!game.Optical||game.ImpactPoints.Num()!=8)){
        finish(TEXT("Missing emergency pilotage"),6);return;
    }else if(game.J.PhaseId==P::Pilotage&&(!game.OrbitArt||!game.TrimPods||game.TrimJets.Num()!=48||game.Jets.Num()!=24||game.EngineJets.Num()!=6)){
        finish(TEXT("Missing vehicle"),7);return;
    }
    report+=FString::Printf(TEXT("%02d phase=%d%s\n"),stage,game.J.PhaseId,*info);
    picture=dir/FString::Printf(TEXT("Frame-%02d.png"),stage);
    FScreenshotRequest::RequestScreenshot(picture,false,false,false,FIntRect(),true);
}
}
#endif
