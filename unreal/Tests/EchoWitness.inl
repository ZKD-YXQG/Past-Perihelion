// SPDX-License-Identifier: MIT
// Invoked inside the editor's existing PrismPhoto test. Timing is counted in
// 60 Hz game ticks. This is a montage of save points, not an input tutorial.
if(FParse::Param(FCommandLine::Get(),TEXT("EchoWitness"))){
    const bool sample=FParse::Param(FCommandLine::Get(),TEXT("EchoFramesOnly"));
    const bool captureSound=FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"));
    const bool first=FParse::Param(FCommandLine::Get(),TEXT("EchoOpeningOnly"));
    const int count=first?720:7920;
    const int f=TickCount-35;
    // Replay inputs and the mixer from tick zero. Only PNG writes are
    // skipped. A pickup cannot cross the random landing at frame 5292.
    static const int32 firstImage=[](){
        int32 value=0;
        FParse::Value(FCommandLine::Get(),TEXT("EchoFirstImage="),value);
        return value;
    }();
    if(firstImage<0||firstImage>3460||(firstImage&&(first||sample))){
        fail(TEXT("invalid pickup range"));return;
    }
    if(!sample&&f>=0&&f<count&&f%60==0){
        const auto memory=FPlatformMemory::GetStats();
        const bool starved=(memory.AvailablePhysical&&memory.AvailablePhysical<768ull*1024*1024)||
                           (memory.AvailableVirtual&&memory.AvailableVirtual<1536ull*1024*1024);
        static int consecutive=0;
        consecutive=starved?consecutive+1:0;
        if(consecutive>=2){fail(TEXT("low memory, saved completed PNGs"));return;}
    }
    if(captureSound){
#if PLATFORM_WINDOWS
        // The NRT driver caches a boot-time delta. Our shutter runs at exactly
        // 60 Hz, including when there is no viewport. Step the previous tick
        // after UE has applied play/stop commands and before closing the take.
        auto* device=static_cast<Audio::FMixerDevice*>(GetWorld()->GetAudioDeviceRaw());
        auto* driver=device?device->GetAudioMixerPlatform():nullptr;
        auto* automatic=IConsoleManager::Get().FindConsoleVariable(TEXT("au.nrt.RenderEveryTick"));
        if(!driver||!driver->IsNonRealtime()||!automatic){
            fail(TEXT("witness needs the non-realtime mixer"));return;
        }
        if(automatic->GetInt())automatic->Set(0,ECVF_SetByConsole);
        if(f<=count)static_cast<Audio::FMixerPlatformNonRealtime*>(driver)->RenderAudio(1.0/60.0);
#else
        fail(TEXT("offline audio capture is only configured on Windows"));return;
#endif
    }
    if(f<0)return;
    if(!f){
        if(captureSound)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,float(count)/60.f+3.f);
        J={};J.BeginVoyage(141244973);Go(P::Checklist);
        TapAssist=false;Tutorial=false;bPauseOnNotice=false;
    }
    if(f>=count){
        if(f==count){
            if(captureSound)
                UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                    TEXT("EchoMix"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
            UE_LOG(LogTemp,Display,TEXT("ECHO_WITNESS frames=%d coverage=%d breaker=%d power=%d clock=%d"),
                count,J.Optics.Cells(),J.Optics.ClosedBy,int(J.Optics.Stable(s)),s.Clock);
        }
        if(f==count+100){
            if(!first&&(!J.Optics.Stable(s)||!J.Optics.Known(P::Stores))){fail(TEXT("witness recovery"));return;}
            pass();
        }
        return;
    }
    // Let each check, coast-down and result run on the in-game clock.
    if(f==550||f==1038||f==1665){
        int row=f==550?0:f==1038?1:2;
        if(J.Testing()||J.Marks!=((1<<row)-1)){fail(TEXT("early release"));return;}
        Act(U::Inspect,row);
        if(!J.Testing()){fail(TEXT("rejected dry run"));return;}
    }
    if(f==2210&&!J.ReadyForDeparture()){fail(TEXT("clearance"));return;}
    if(f==2240){
        Act(U::Depart);TapAssist=true;
        if(J.PhaseId!=P::Pilotage){fail(TEXT("departure handoff"));return;}
    }
    if(f==2429)Act(U::PilotCamera);
    if(f==2485&&(!PilotPlan||J.PhaseId!=P::Pilotage)){fail(TEXT("missing ranging view"));return;}
    if(f==2600){TapAssist=false;Go(P::LastBurn);}
    if(f>=2600&&f<3308){
        int d=f-2600;
        if(d>42&&d<207)ControlAxis={-.39,-.42};
        if(d>148&&d<565)Down.Op=U::ManualBurn;
        if(d==293||d==533)Act(U::PilotCamera);
    }
    // A cut to the end of a failing run, then to the emergency shutdown
    // checkpoint. Neither jump is written to a normal game slot.
    if(f==3308){J.Seconds=31.33f;LastCollision=6;SensorLoss=J.Distortion();}
    if(f==3470)Go(P::Safing);
    // Thirty seconds of uninterrupted emergency supply. Power loss must
    // occur without a scripted shutdown or a forced time jump.
    if(f==3910&&J.Interlocks!=3){fail(TEXT("hardware interlocks"));return;}
    if(f==5269&&(J.PhaseId!=P::Safing||J.Console.Remaining()>.049f)){fail(TEXT("reserve clock"));return;}
    if(f==5272&&J.PhaseId!=P::DescentFilm){fail(TEXT("shutdown did not happen"));return;}
    if(f==5292){StartRun(true);Tutorial=false;}
    if(f==5760)Act(U::Boot);
    if(f==5880)Act(U::Wake,P::Mechanic);
    if(f==5960)Act(U::SelectSite,P::Switchyard);
    if(f==6030){
        Act(U::PickUnit,P::Mechanic);Act(U::Work,P::Build);Act(U::Speed,8);
    }
    if(f==6084)Act(U::DismissSite);
    if(f==6157)Act(U::SelectSite,P::Stores);
    if(f==6236){
        Act(U::PickUnit,P::Rook);Act(U::ScanSector);Act(U::Speed,4);
    }
    if(f==6285){Act(U::DismissSite);Act(U::FocusAgent,P::Rook);}
    if(f==6371&&(!DirectSource||Follow!=P::Rook)){fail(TEXT("crawler feed missing"));return;}
    if(f==6421)Act(U::ResetMap);
    if(f==6500)Act(U::Speed,8);
    if(f==6660)Act(U::ResetMap);
    if(s.Command==P::Wires&&f>6670&&PageAge>1.2f){Act(U::Decide,0);Act(U::Speed,0);}
    if(f==6892){
        if(!J.Optics.Current(s)||s.Command){fail(TEXT("crew did not close the breaker"));return;}
        Act(U::EnterCore,P::Power);
    }
    if(f>=7002&&f<=7244&&(f-3090)%31==0&&Page==U::Router&&!Grid.Ready())Act(U::TipNode);
    if(f==7268){
        if(!Grid.Ready()||Page!=U::Router){fail(TEXT("power chamber"));return;}
        Act(U::Rebuild);
    }
    if(f==7322)Act(U::LeaveCore);
    if(f==7584)Open(U::Directory);
    if(f==7692){Open(0);Open(U::Pause);}
    if(f==7795)Open(U::Settings);
    if(sample){
        for(int k:{0,53,192,395,541,647,763,897,983,1142,1251,1365,1482,1597,1736,1857,1937,2073,2170,2330,2509,2662,2835,3059,3266,3449,3503,3700,3891,4353,4749,4979,5177,5248,5324,5530,5834,5941,6045,6200,6344,6500,6614,6928,7001,7214,7402,7517,7659,7829,7919})
            if(f==k)still(*FString::Printf(TEXT("E%04d"),f));
    }else if(f>=firstImage)still(*FString::Printf(TEXT("E%04d"),f));
    return;
}
