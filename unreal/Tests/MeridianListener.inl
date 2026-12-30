// SPDX-License-Identifier: MIT
// Exercise the normal picture pipeline and the real interactive handoff.
// Capture UE's private non-realtime mix, never the desktop or microphone.
if(FParse::Param(FCommandLine::Get(),TEXT("MeridianListener"))){
#if PLATFORM_WINDOWS
    auto* dev=static_cast<Audio::FMixerDevice*>(GetWorld()->GetAudioDeviceRaw());
    auto* driver=dev?dev->GetAudioMixerPlatform():nullptr;
    auto* tick=IConsoleManager::Get().FindConsoleVariable(TEXT("au.nrt.RenderEveryTick"));
    if(!driver||!driver->IsNonRealtime()||!tick){fail(TEXT("private mixer required"));return;}
    if(tick->GetInt())tick->Set(0,ECVF_SetByConsole);
    static double Begin=0,Jump=0;
    static int Seen=0;
    auto* nrt=static_cast<Audio::FMixerPlatformNonRealtime*>(driver);
    if(!Check){
        Begin=FPlatformTime::Seconds();
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this,140.f);
        J={};J.BeginVoyage(95341);Go(P::YardFilm);
        TapAssist=true;Tutorial=false;++Check;return;
    }
    double now=FPlatformTime::Seconds()-Begin;
    if(Check==8){if(now-Jump>2.)pass();return;}
    if(now>161.||MediaBad){fail(TEXT("film handoff"));return;}
    nrt->RenderAudio(double(dt));
    if(InFilm()&&FrameLive&&MediaTime>1.f){
        if(!IsValid(Orchestra)||PlayingMovement!=P::ReelOf(J.PhaseId)){fail(TEXT("lost score"));return;}
        Seen|=1<<PlayingMovement;
    }
    if(Check==1&&J.PhaseId==P::Checklist){
        UE_LOG(LogTemp,Display,TEXT("WATCH_TAKE interactive=%.4f"),now);
        if(Seen!=1){fail(TEXT("missing prelude"));return;}
        ++Check;
    }
    if(Check>=2&&Check<=4&&J.PhaseId==P::Checklist&&!Detecting()&&!J.Testing()){
        if(!Music.Num()||!IsValid(Music[0])){fail(TEXT("live bed missing"));return;}
        Act(U::Inspect,Check-2);++Check;return;
    }
    if(Check==5&&J.ReadyForDeparture()){Act(U::Depart);++Check;return;}
    if(Check==6&&J.PhaseId==P::SleepFilm&&FrameLive&&MediaTime>=5.){
        if(Seen!=3){fail(TEXT("departure"));return;}
        Open(U::Pause);Jump=now;++Check;return;
    }
    if(Check==7){
        if(now-Jump<1.2)return;
        if(ScorePause<0||Page!=U::Pause){fail(TEXT("pause missed"));return;}
        Back();Jump=now+6.;Check=-1;return;
    }
    if(Check==-1&&now>=Jump){
        if(ScorePause>=0||PlayingMovement!=1||MediaTime<9.){fail(TEXT("music resume"));return;}
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_LISTEN_OK paused resumed seconds=%.3f"),now);
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
            TEXT("ShipMix"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
        Jump=now;Check=8;
    }
#else
    fail(TEXT("Windows only"));
#endif
    return;
}
