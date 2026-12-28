// SPDX-License-Identifier: MIT
// Invoked inside the editor's existing PrismPhoto test. Timing is counted in
// 60 Hz game ticks. This is a montage of save points, not an input tutorial.
if(FParse::Param(FCommandLine::Get(),TEXT("EchoWitness"))){
    const bool sample=FParse::Param(FCommandLine::Get(),TEXT("EchoFramesOnly"));
    const bool captureSound=FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"));
    const bool first=FParse::Param(FCommandLine::Get(),TEXT("EchoOpeningOnly"));
    const int count=first?720:4500;
    const int f=TickCount-35;
    // Replay inputs and the mixer from tick zero. Only PNG writes are
    // skipped. A pickup cannot cross the random landing at frame 2202.
    static const int32 firstImage=[](){
        int32 value=0;
        FParse::Value(FCommandLine::Get(),TEXT("EchoFirstImage="),value);
        return value;
    }();
    if(firstImage<0||firstImage>2190||(firstImage&&(first||sample))){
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
    if(f==547||f==609||f==666)Act(U::Inspect,(f-540)/60);
    if(f==720){Act(U::Depart);TapAssist=true;}
    if(f==909)Act(U::PilotCamera);
    if(f==1080){TapAssist=false;Go(P::LastBurn);}
    if(f>=1080&&f<1788){
        int d=f-1080;
        if(d>42&&d<207)ControlAxis={-.39,-.42};
        if(d>148&&d<565)Down.Op=U::ManualBurn;
        if(d==293||d==533)Act(U::PilotCamera);
    }
    // A cut to the end of a failing run, then to the emergency shutdown
    // checkpoint. Neither jump is written to a normal game slot.
    if(f==1788){J.Seconds=31.33f;LastCollision=6;SensorLoss=J.Distortion();}
    if(f==1950)Go(P::Safing);
    if(f==2010||f==2093)Act(U::SetLatch,f==2010?0:1);
    if(f==2202){StartRun(true);Tutorial=false;}
    if(f==2670)Act(U::Boot);
    if(f==2790)Act(U::Wake,P::Mechanic);
    if(f==2870)Act(U::SelectSite,P::Switchyard);
    if(f==2940){
        Act(U::PickUnit,P::Mechanic);Act(U::Work,P::Build);Act(U::Speed,8);
    }
    if(f==2994)Act(U::DismissSite);
    if(f==3067)Act(U::SelectSite,P::Stores);
    if(f==3146){
        Act(U::PickUnit,P::Rook);Act(U::ScanSector);Act(U::Speed,4);
    }
    if(f==3195){Act(U::DismissSite);Act(U::FocusAgent,P::Rook);}
    if(f==3281&&(!DirectSource||Follow!=P::Rook)){fail(TEXT("crawler feed missing"));return;}
    if(f==3331)Act(U::ResetMap);
    if(f==3410)Act(U::Speed,8);
    if(f==3570)Act(U::ResetMap);
    if(s.Command==P::Wires&&f>3580&&PageAge>1.2f){Act(U::Decide,0);Act(U::Speed,0);}
    if(f==3802){
        if(!J.Optics.Current(s)||s.Command){fail(TEXT("crew did not close the breaker"));return;}
        Act(U::EnterCore,P::Power);
    }
    if(f>=3912&&f<=4154&&f%31==0&&Page==U::Router&&!Grid.Ready())Act(U::TipNode);
    if(f==4178){
        if(!Grid.Ready()||Page!=U::Router){fail(TEXT("power chamber"));return;}
        Act(U::Rebuild);
    }
    if(f==4232)Act(U::LeaveCore);
    if(sample){
        for(int k:{0,47,102,196,289,419,570,765,975,1121,1149,1269,1392,1712,1915,
                   2136,2554,2733,2841,2921,3110,3224,3392,3524,3750,3901,4097,4372,4499})
            if(f==k)still(*FString::Printf(TEXT("E%04d"),f));
    }else if(f>=firstImage)still(*FString::Printf(TEXT("E%04d"),f));
    return;
}
