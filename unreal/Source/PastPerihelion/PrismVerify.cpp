// SPDX-License-Identifier: MIT
#include "PrismVerify.h"
#include "PrismPawn.h"
#if PLATFORM_WINDOWS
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
        P::AwakeCore,P::FlareFilm,P::HullFilm,P::DescentFilm,P::SelfCheck,P::Field};
    static const FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Install007"));
    static int stage=0;
    static double start=FPlatformTime::Seconds();
    static FString report=TEXT("Past Perihelion 0.0.7\n");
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
        if(++stage>=UE_ARRAY_COUNT(steps)){finish(TEXT("INSTALL_OK"),0);return;}
        start=FPlatformTime::Seconds();
        game.Go(steps[stage]);return;
    }
    // At the survivor prompt the simulation phase is intentionally frozen.
    // The modal's own clock continues to run while the crew waits for orders.
    if((game.Page?game.PageAge:game.PhaseAge)<1.37f)return;
    if(!stage){
        if(game.Art.Num()!=8||game.Materials.Num()<4){finish(TEXT("Art missing"),3);return;}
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
        if(!game.SiteArt||game.Members.Num()!=P::Units||game.Page!=PrismUI::Crew){
            finish(TEXT("Missing survivors or units"),5);return;
        }
    }else if(game.J.PhaseId==P::AwakeCore&&!game.CoreArt){
        finish(TEXT("Missing prism"),6);return;
    }else if(game.J.PhaseId==P::Pilotage&&!game.OrbitArt){
        finish(TEXT("Missing vehicle"),7);return;
    }
    report+=FString::Printf(TEXT("%02d phase=%d%s\n"),stage,game.J.PhaseId,*info);
    picture=dir/FString::Printf(TEXT("Frame-%02d.png"),stage);
    FScreenshotRequest::RequestScreenshot(picture,false,false,false,FIntRect(),true);
}
}
#endif
