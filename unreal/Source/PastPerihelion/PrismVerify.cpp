// SPDX-License-Identifier: MIT
#include "PrismVerify.h"
#include "PrismPawn.h"
#include "MeridianStage.h"
#if PLATFORM_WINDOWS
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#if WITH_EDITOR
#include "TextureCompiler.h"
#endif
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
    static const FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Install012"));
    static int stage=0,plate=0;
    static double start=FPlatformTime::Seconds();
    static FString report=TEXT("Past Perihelion 0.1.2\n");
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
    // Continue through the cooked coast. This is reached only by the explicit
    // isolated verification mode. Use the production simulation to cruise
    // between screenshots, and the normal actions for every transition.
    if(stage==UE_ARRAY_COUNT(steps)){
        static int spot=0,approach=0;
        auto& n=game.J.Planet;
        auto* world=game.MeridianArt.Get();
        if(!world||!world->Ready||!world->Heaven||!world->Port||world->Models.Library.Num()!=108||
            !n.Valid()||FPlatformTime::Seconds()-start>26.){
            finish(TEXT("Missing Meridian scene"),31);return;
        }
        if(!world->RescueDrive.Installed||!world->CloudDeck||!world->Firmament||!world->Cirrus){
            finish(TEXT("Zenith surface bank"),40);return;
        }
        // Feed cooked UE through the local viewport. This exercises key
        // routing, PlayerInput, the seat switch, Alt, map and gimbal without
        // grabbing the desktop or moving the real system pointer.
        static int seat=-1;
        if(n.Driving()&&(spot==2||spot==4||spot==5)&&seat!=spot){
            if(game.Inhibit>0||FPlatformTime::Seconds()-start<.31)return;
            auto* client=game.GetWorld()->GetGameViewport();
            if(!client||!client->Viewport){finish(TEXT("No game viewport"),42);return;}
            auto device=FInputDeviceId::CreateFromInternalId(0);
            auto axis=[&](FKey key,float value){
                client->InputKey(FInputKeyEventArgs(client->Viewport,device,key,value,
                    1.f/60,1,FPlatformTime::Cycles64()));
            };
            auto key=[&](FKey button,bool down){
                client->InputKey(FInputKeyEventArgs(client->Viewport,device,button,
                    down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
            };
            static int k=0;
            ++k;
            game.Handle(1.f/60);
            if(k>=3&&k<10){axis(EKeys::MouseX,32);axis(EKeys::MouseY,-12);}
            if(k==11){
                report+=FString::Printf(TEXT("PAN frame=%d yaw=%.3f pitch=%.3f\n"),n.Car.Frame,game.EyeOffset,game.EyeTilt);
                if(!game.PilotCaptured||game.EyeOffset<20.||game.EyeTilt>-6.||
                   FMath::Abs(game.DriveKeys.Turn)+FMath::Abs(game.DriveKeys.Gas)>.001f){
                    finish(TEXT("Drive and lens not independent"),42);return;
                }
                key(EKeys::LeftAlt,true);
            }
            if(k==14){
                if(game.PilotCaptured){finish(TEXT("Alt did not release"),42);return;}
                key(EKeys::LeftAlt,false);
            }
            if(k==17)key(EKeys::MiddleMouseButton,true);
            if(k==18)key(EKeys::MiddleMouseButton,false);
            if(k==20){
                if(!game.PilotCaptured||FMath::Abs(game.EyeOffset)+FMath::Abs(game.EyeTilt)>.01){
                    finish(TEXT("Centre or recapture failed"),42);return;
                }
                key(EKeys::M,true);
            }
            if(k==21||k==25)key(EKeys::M,false);
            if(k==24){
                if(!game.LocalChart||game.PilotCaptured){finish(TEXT("Local chart binding"),42);return;}
                key(EKeys::M,true);
            }
            if(k==29){
                if(game.LocalChart||!game.PilotCaptured){finish(TEXT("Chart exit"),42);return;}
                report+=FString::Printf(TEXT("VIEWPORT_OK frame=%d alt=1 centre=1 chart=1\n"),n.Car.Frame);
                seat=spot;k=0;game.SetPilotLook(false);
            }
            return;
        }
        // Settle the new coast in the cooked renderer, then watch the
        // actual flight through the cloud deck, flare and deployment.
        constexpr float crossings[]={39.8f,42.65f,47.2f,52.94f};
        if(spot==1&&approach>0&&picture.IsEmpty()){
            if(FPlatformTime::Seconds()-start<.32)return;
            if(n.Stage!=M11::Transfer||!world->Cirrus->IsVisible()||!world->AirOptics.IsValid()||
                    world->Boosters[0].Shell->IsVisible()||world->Boosters[1].Shell->IsVisible()){
                finish(TEXT("Missing approach optics or engine cutoff"),43);return;
            }
            if(approach==2)for(const auto& pod:world->Downdraft){
                if(!pod.Shell->IsVisible()||pod.Shell->GetRelativeRotation().Vector().X<.33){
                    finish(TEXT("Approach nozzle did not vector"),43);return;
                }
            }
            if(approach==4){
                if(n.Hop.Height()>.02f){finish(TEXT("Approach did not settle"),43);return;}
                for(const auto& hinge:world->Landing)if(!hinge.Shoe->IsVisible()||hinge.Stroke<37.7){
                    finish(TEXT("Incomplete undercarriage"),43);return;
                }
            }
            const auto site=game.J.Impact();
            const auto leg=n.Hop.Track(MeridianText::LengthKm(site.north/60.f,site.east/60.f));
            picture=dir/FString::Printf(TEXT("Air-%02d.png"),approach);
            FScreenshotRequest::RequestScreenshot(picture,false,false,false,FIntRect(),true);
            report+=FString::Printf(TEXT("AIR_OK crossing=%d height=%.2f distance=%.2f\n"),
                approach,n.Hop.Height(),leg.ToGo);
            return;
        }
        if(picture.IsEmpty()){
            if(FPlatformTime::Seconds()-start<.83)return;
            picture=dir/FString::Printf(TEXT("Shore-%02d.png"),spot);
            FScreenshotRequest::RequestScreenshot(picture,false,false,false,FIntRect(),true);
            report+=FString::Printf(TEXT("SHORE_OK shot=%d stage=%d active=%d\n"),spot,n.Stage,n.Audience());
            return;
        }
        if(FScreenshotRequest::IsScreenshotRequested()||disk.FileSize(*picture)<1)return;
        start=FPlatformTime::Seconds();picture.Reset();
        if(spot==1&&approach<int(UE_ARRAY_COUNT(crossings))){
            const float target=crossings[approach++];
            for(int j=0;j<240&&n.Stage==M11::Transfer&&n.Hop.Seconds<target-.001f;++j)
                n.Update(FMath::Min(.166f,target-n.Hop.Seconds),{});
            if(n.Stage!=M11::Transfer||FMath::Abs(target-n.Hop.Seconds)>.01f){
                finish(TEXT("Approach sampling missed a gate"),43);return;
            }
            return;
        }
        auto order=[&](int op,int arg=0){game.Act(U::MeridianAct,op,arg);};
        switch(++spot){
        case 1:
            for(int j=0;j<3;++j)order(M11::Listen);
            game.MeridianStep(5.85f);
            for(int j=0;j<3;++j){order(M11::Adapt,0);game.MeridianStep(4.6f);}
            order(M11::Lift);order(M11::Assist);
            for(int j=0;j<85;++j)n.Update(.226f,{});
            if(n.Stage!=M11::Transfer){finish(TEXT("Flight unavailable"),31);return;}
            break;
        case 2:
            for(int j=0;n.Stage==M11::Transfer&&j<420;++j)n.Update(.18f,{});
            game.MeridianChanged(M11::Transfer,false);
            if(!n.Driving()){finish(TEXT("No coast"),31);return;}
            break;
        case 3:
            if(!world->Frame||world->Vehicle!=0||world->Region!=0||!world->Ocean){finish(TEXT("Vehicle binding"),32);return;}
            order(M11::Assist);
            for(int j=0;n.Driving()&&j<285;++j)n.Update(.15f,{0,0,0,false,true});
            game.MeridianChanged(M11::Surface,false);
            order(M11::Listen);order(M11::Listen);
            if(n.Stage!=M11::Globe||n.Online()!=1||n.Path(0,0).Size<2){finish(TEXT("Terrestrial link"),33);return;}
            order(M11::Route,0);
            break;
        case 4:order(M11::Field,1);break;
        case 5:
            if(world->Vehicle!=1||!world->Duct[0]||!world->Fan[1]){finish(TEXT("Missing Heron"),34);return;}
            order(M11::Helm,2);break;
        case 6:
            if(world->Vehicle!=2||!world->Scope||n.Service(0)!=0){finish(TEXT("Missing Petrel"),34);return;}
            order(M11::TakeMap);
            game.Act(U::MeridianControl,1,4);
            break;
        case 7:
            if(n.Stage!=M11::Globe||game.FocusTab!=4){finish(TEXT("No route table"),35);return;}
            order(M11::Monitor,0);
            for(int j=0;j<30;++j)n.Update(.16f,{});
            break;
        default:
            if(!n.Rider||n.Car.Speed<5||world->Vehicle!=0||!world->Civic){finish(TEXT("Missing convoy"),35);return;}
            n.Update(.021f,{.5f,.3f,0,false,false});
            if(n.Rider||n.Car.Speed<5||n.Service(0)!=0){finish(TEXT("Fleet transfer failed"),35);return;}
            report+=TEXT("FLEET_OK live handoff\n");
            finish(TEXT("INSTALL_OK"),0);return;
        }
        return;
    }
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
        if(++stage>=UE_ARRAY_COUNT(steps)){
            start=FPlatformTime::Seconds();game.BeginMeridian(true);return;
        }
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
            TEXT("Echo"),TEXT("RelayCore"),TEXT("RelayShell"),TEXT("RelayField"),TEXT("Vacuum"),TEXT("BlueMarble"),TEXT("Z12Orbit"),TEXT("Z12Alloy"),TEXT("Z12Plume"),TEXT("Facet"),TEXT("Aurora"),TEXT("SurveyIce"),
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
        for(const TCHAR* key:{TEXT("Z12Strata"),TEXT("Z12Sky")}){
            const FString path=FString::Printf(TEXT("/Game/Prism/M_%s.M_%s"),key,key);
            if(!binding(LoadObject<UMaterialInterface>(nullptr,*path),TEXT("M_"),key)){
                finish(TEXT("Atmosphere missing"),39);return;
            }
        }
        for(int j=0;j<=6;++j){
            const FString key=j==6?TEXT("Z12_Air"):FString::Printf(TEXT("Z12_Chart%d"),j);
            const FString path=FString::Printf(TEXT("/Game/Prism/T_%s.T_%s"),*key,*key);
            auto* image=LoadObject<UTexture2D>(nullptr,*path);
#if WITH_EDITOR
            // Editor GetSizeX/Y returns the placeholder dimensions during asynchronous DDC loads.
            // Only wait inside the explicit install check. Shipping must report its actual cooked size.
            if(image&&image->IsCompiling())FTextureCompilingManager::Get().FinishCompilation({image});
#endif
            const bool valid=binding(image,TEXT("T_"),*key)&&image->GetSizeX()==(j==6?2048:1536)
                &&image->GetSizeY()==(j==6?1024:1536);
            if(!valid){
                report+=FString::Printf(TEXT("Invalid %s (%d x %d)\n"),*key,
                    image?image->GetSizeX():0,image?image->GetSizeY():0);
                finish(TEXT("Air field or chart missing"),39);return;
            }
        }
        report+=TEXT("ZENITH_OK air=1 charts=6 sky=2\n");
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
        constexpr const TCHAR* layers[]={
            TEXT("Yard"),TEXT("Berth"),TEXT("Approach"),TEXT("Front"),TEXT("Strike"),TEXT("Land"),
            TEXT("Watch"),TEXT("Dream"),TEXT("Course"),TEXT("Drift"),TEXT("Table"),TEXT("Flight"),
            TEXT("Tideglass"),TEXT("Surf"),TEXT("Truck"),TEXT("Fan"),TEXT("Wake"),TEXT("Rain"),TEXT("Marsh")};
        for(int i=0;i<UE_ARRAY_COUNT(layers);++i){
            const FString path=FString::Printf(TEXT("/Game/Prism/Meridian/M11_%s.M11_%s"),layers[i],layers[i]);
            const auto* clip=LoadObject<USoundWave>(nullptr,*path);
            if(!clip||clip->GetDuration()<(i<6?(i==2?95.f:P::ClipDuration[i]-.1f):1.f)){
                report+=path+TEXT("\n");finish(TEXT("Missing Meridian sound"),29);return;
            }
        }
        report+=FString::Printf(TEXT("MERIDIAN_AUDIO_OK layers=%d\n"),int32(UE_ARRAY_COUNT(layers)));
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
        if(stage==Main&&(!game.OrbitalDrive||!game.OrbitalDrive->Installed||game.Jets.Num()!=24)){
            finish(TEXT("No drive hardware"),41);return;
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
