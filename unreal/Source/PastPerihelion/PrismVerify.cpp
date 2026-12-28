// SPDX-License-Identifier: MIT
#include "PrismVerify.h"
#include "PrismPawn.h"
#if PLATFORM_WINDOWS
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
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
    static constexpr int steps[]={P::Atrium,P::YardFilm,P::Pilotage,P::SleepFilm,P::RingFilm,
        P::FlareFilm,P::LastBurn,P::HullFilm,P::DescentFilm,P::SelfCheck,P::Field};
    static const FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Install008"));
    static int stage=0,plate=0;
    static double start=FPlatformTime::Seconds();
    static FString report=TEXT("Past Perihelion 0.0.8\n");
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
    if(stage<0||stage>=UE_ARRAY_COUNT(steps)||steps[stage]!=game.J.PhaseId){
        finish(TEXT("Unexpected handoff"),1);return;
    }
    if(FPlatformTime::Seconds()-start>40.0||game.MediaBad||game.Reading){
        finish(TEXT("Player or viewport unavailable"),2);return;
    }
    if(!picture.IsEmpty()){
        if(FScreenshotRequest::IsScreenshotRequested()||disk.FileSize(*picture)<1)return;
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
        game.Go(steps[stage]);return;
    }
    // At the survivor prompt the simulation phase is intentionally frozen.
    // The modal's own clock continues to run while the crew waits for orders.
    if((game.Page?game.PageAge:game.PhaseAge)<1.37f)return;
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
            TEXT("Vacuum"),TEXT("BlueMarble"),TEXT("Facet"),TEXT("Aurora"),TEXT("SurveyIce"),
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
    }else if(game.J.PhaseId==P::Field){
        if(!game.SiteArt||!game.Bed||!game.Cleaner||game.BedTags.Num()!=3||game.Scene!=5||game.Members.Num()!=P::Units||game.Page!=PrismUI::Crew){
            finish(TEXT("Missing survivors or units"),5);return;
        }
    }else if(game.J.PhaseId==P::LastBurn&&!game.OrbitArt){
        finish(TEXT("Missing emergency pilotage"),6);return;
    }else if(game.J.PhaseId==P::Pilotage&&(!game.OrbitArt||!game.TrimPods||game.TrimJets.Num()!=48||game.Jets.Num()!=24)){
        finish(TEXT("Missing vehicle"),7);return;
    }
    report+=FString::Printf(TEXT("%02d phase=%d%s\n"),stage,game.J.PhaseId,*info);
    picture=dir/FString::Printf(TEXT("Frame-%02d.png"),stage);
    FScreenshotRequest::RequestScreenshot(picture,false,false,false,FIntRect(),true);
}
}
#endif
