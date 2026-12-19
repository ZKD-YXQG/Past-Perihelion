// Editor-only mix probe. Only the engine's master submix is written.
// Head fixed relative to a steel hatch. Identical pulses, gain and falloff.
if(FParse::Param(FCommandLine::Get(),TEXT("AcousticCheck"))){
    static double Start=0;
    static int Pulse=0;
    static bool Stopped=false;
    if(Start==0){
        Menu(EPanel::None);
        Wake=EWake::Male;Intro=6.f;
        SetActorLocation(S->Aboard(217,0,102),false,nullptr,ETeleportType::TeleportPhysics);
        for(auto& Track:Beds)if(Track)Track->Stop();
        FApp::SetUnfocusedVolumeMultiplier(1.f);
        FApp::SetVolumeMultiplier(.072f);
        Start=FPlatformTime::Seconds();
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this,11);
    }
    const double ProbeTime=FPlatformTime::Seconds()-Start;
    Controller->SetControlRotation(FRotator(0,ProbeTime>2.64&&ProbeTime<6.88?180:0,0));
    if(Pulse<4 && ProbeTime>=1.+Pulse*2.11){
        const FVector Eye=Camera->GetComponentLocation();
        const FVector Along=FVector::ForwardVector;
        const FVector Place=Eye+(Pulse<2?FVector(0,198,0):Along*(Pulse==2?-279.:279.));
        FCollisionQueryParams Params(SCENE_QUERY_STAT(SoundBarrier),false,this);
        const bool Blocked=GetWorld()->LineTraceTestByChannel(Eye,Place,ECC_Visibility,Params);
        UE_LOG(LogTemp,Display,TEXT("ACOUSTIC_PULSE test=%d sec=%.3f blocked=%d dist=%.1f"),Pulse,ProbeTime,int(Blocked),FVector::Dist(Eye,Place));
        Source(TEXT("Finder"),Place,.68f,1.f,WorldSound);
        ++Pulse;
    }
    if(!Stopped&&ProbeTime>9.36){
        Stopped=true;
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("VisorQA"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
    }
    if(ProbeTime>10.8)FPlatformMisc::RequestExit(false);
    return;
}
