// SPDX-License-Identifier: MIT
// Single 60 Hz take with a fixed initial geography. No game clock offsets,
// teleports, post-composited text, microphone or desktop recording.
if(FParse::Param(FCommandLine::Get(),TEXT("MeridianTour"))){
#if PLATFORM_WINDOWS
    const bool sample=FParse::Param(FCommandLine::Get(),TEXT("MeridianSamples"));
    static auto* automatic=IConsoleManager::Get().FindConsoleVariable(TEXT("au.nrt.RenderEveryTick"));
    auto* device=static_cast<Audio::FMixerDevice*>(GetWorld()->GetAudioDeviceRaw());
    auto* driver=device?device->GetAudioMixerPlatform():nullptr;
    if(!driver||!driver->IsNonRealtime()||!automatic){fail(TEXT("private non-realtime mixer required"));return;}
    if(automatic->GetInt())automatic->Set(0,ECVF_SetByConsole);
    const bool trial=FParse::Param(FCommandLine::Get(),TEXT("ZenithTrial"));
    const int frames=(trial?55:300)*60;
    const bool parallel=!sample&&FParse::Param(FCommandLine::Get(),TEXT("MeridianParallel"));
    static FMeridianFrames output;
    const int f=TickCount-35;
    if(f<=frames)static_cast<Audio::FMixerPlatformNonRealtime*>(driver)->RenderAudio(1./60.);
    if(f<0)return;
    auto& n=J.Planet;
    auto issue=[&](int operation,int arg=0){
        if(n.Check(operation,arg)!=M11::Ok){
            UE_LOG(LogTemp,Error,TEXT("MERIDIAN_TOUR order=%d arg=%d rejected=%d f=%d"),operation,arg,int(n.Check(operation,arg)),f);
            fail(TEXT("tour control"));return;
        }
        MeridianCommand(operation,arg);
    };
    auto tab=[&](int group){Act(U::MeridianControl,1,group);};
    if(!f){
        if(parallel)output.Begin();
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this,303.f);
        TapAssist=false;Tutorial=false;
        if(trial){J={};Go(P::Checklist);}
        else Act(U::QuickMeridian);
        // A stable fixture: 56 deg north in the same hemisphere as the exchange.
        J.BeginVoyage(12345*1440u+497u);
    }
    if(parallel&&!f)UE_LOG(LogTemp,Display,TEXT("MERIDIAN_FRAME_QUEUE begin"));
    if(parallel&&f>0&&f<frames&&(!output.Good||output.Count!=f)){output.End(f);fail(TEXT("dropped frame"));return;}
    if(f>=frames){
        if(f==frames){
            if(parallel&&!output.End(frames)){fail(TEXT("frame export"));return;}
            if(!trial&&(n.Stage!=M11::Globe||n.Online()!=7||n.Service(0)!=0||n.Hop.Cleared!=7||n.Finds!=1)){fail(TEXT("end state"));return;}
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
                TEXT("MeridianMix"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
            UE_LOG(LogTemp,Display,TEXT("MERIDIAN_TOUR_OK frames=%d routes=%d votes=%d"),frames,n.Surveyed,n.Pacts);
        }
        if(f==frames+115)pass();
        return;
    }
    if(!sample&&f%120==0){
        const auto memory=FPlatformMemory::GetStats();
        if(memory.AvailablePhysical&&memory.AvailablePhysical<735ull*1024*1024){fail(TEXT("capture memory"));return;}
    }
    if(trial){
#include "ZenithTrial.inl"
    }
    if(f==378||f==828||f==1308)issue(M11::Listen);
    if(f==1668)issue(M11::Adapt,1);
    if(f==1908)issue(M11::Adapt,0);
    if(f==2136)issue(M11::Adapt,1);
    if(f==2412)issue(M11::Manifest,2);
    if(f==2670)issue(M11::Lift);
    if(n.Stage==M11::Transfer&&f%6==0){
        const auto site=J.Impact();
        const double arc=MeridianText::LengthKm(site.north/60.f,site.east/60.f);
        const auto path=n.Hop.Track(arc);
        UE_LOG(LogTemp,Display,TEXT("ZENITH_TRACK %d %.3f %.2f %.2f %.2f %.3f"),
            f,n.Hop.Seconds,n.Hop.Height(),path.ToGo,path.Speed,path.Scale);
    }
    if(f>2670&&f<3480){
        auto error=n.Hop.Error();
        DriveKeys.Gas=M11::Bound(error.Y*2.62f,-1,1);
        DriveKeys.Turn=M11::Bound(error.X*2.62f,-1,1);
    }
    if(f==3492)issue(M11::Assist);
    if(f==3597||f==4002)Act(U::MeridianControl,0);
    if(f==5998)issue(M11::Assist);
    if(f==6260||f==6506)Act(U::MeridianControl,0);
    if(f>=6600&&f<7275&&n.Driving())DriveKeys.Use=true;
    if(f==7488||f==7794)issue(M11::Listen);
    if(f==8006)tab(4);
    if(f==8212)issue(M11::Route,0);
    if(f==8376)issue(M11::Focus,1);
    if(f==8544)issue(M11::Field,1);
    if(f==8610)issue(M11::Assist);
    if(f>=8906&&f<9982&&n.Driving()&&n.Site==1)DriveKeys.Use=true;
    if(f==10004)Act(U::MeridianControl,2);
    if(f==10122)issue(M11::TakeMap);
    if(f==10212)issue(M11::Focus,2);
    if(f==10385)issue(M11::Field,2);
    if(f==10463)issue(M11::Assist);
    if(f>=10612&&f<12112){
        float travel=M11::Ramp((f-10612)/270.f)*(1.f-M11::Ramp((f-11532)/333.f));
        EyeOffset=39.6f*travel;DriveLatch=.4f;
        EyeTilt=-6.18f*travel;
    }
    if(f>=11378&&f<12354&&n.Driving()&&n.Site==2)DriveKeys.Use=true;
    if(f==12361)issue(M11::TakeMap);
    if(f==12795)issue(M11::Vote,0);
    if(f==12840)issue(M11::Shift);
    // Join the first scheduled run. Let the fleet guide it out of the
    // harbour, take the wheel, brake for ground radar and look for the buried log.
    if(f==13048)issue(M11::Focus,0);
    if(f==13217)tab(4);
    if(f==13500)issue(M11::Monitor,0);
    if(f==13667||f==13966)Act(U::MeridianControl,0);
    if(f>=13981&&f<14009)DriveKeys.Turn=-.25f;
    if(f>=14010&&f<14194)DriveKeys.Stop=true;
    if(f==14113)Act(U::MeridianControl,2);
    if(f==14263)ShowLocalChart(true);
    if(f==14337)Act(U::MeridianControl,MeridianText::ScaleChart,1);
    if(f==14403){
        const auto size=ChartBounds.GetSize();
        const auto goal=n.Aim();
        const FVector2D off(goal.Y-ChartFocus.Y,ChartFocus.X-goal.X+37.);
        Pointer=ChartBounds.GetCenter()+off*(ChartGain*size.X/3200.);
        DropMarker();
    }
    if(f==14512){
        if(!LocalChart||!MarkerSet){fail(TEXT("chart station"));return;}
        ShowLocalChart(false);issue(M11::Assist);
    }
    if(f>=14712&&f<15725){
        const float turn=M11::Ramp((f-14712)/271.f)*(1.f-M11::Ramp((f-15362)/363.f));
        EyeOffset=51.f*turn;EyeTilt=-8.67f*turn;DriveLatch=.4f;
    }
    if(f>=16118&&f<17388)DriveKeys.Use=true;
    if(f==17391)issue(M11::TakeMap);
    if(f==17562)tab(5);
    if(f==17892)tab(4);
    if(f%600==0)UE_LOG(LogTemp,Display,TEXT("MERIDIAN_CAPTURE f=%d stage=%d craft=%d gap=%.1f speed=%.2f contact=%.2f"),
        f,n.Stage,n.Car.Frame,n.Gap(),n.Car.Speed,n.Car.Contact);
    if(!sample)still(*FString::Printf(TEXT("M%05d"),f));
    else{
        for(int k:{11,188,542,1098,1353,1513,1704,1993,2177,2485,2669,2702,2766,2880,2965,3003,3034,
                   3049,3069,3081,3096,3122,3143,3198,3312,3481,3778,3970,4139,4418,4639,4802,4962,5128,5200,
                   5251,5284,5305,5340,5424,5567,5659,5741,5820,5899,5923,6013,6173,6335,6581,6711,6824,6920,
                   6988,7074,7212,7330,7675,7924,8145,8310,8508,8601,8793,9020,9240,9436,9610,9740,9845,10069,
                   10360,10439,10584,10861,11114,11346,11661,11958,12091,12204,12345,12515,12837,12951,
                   13010,13142,13297,13448,13564,13667,13719,13812,13971,14002,14177,14255,14446,14626,14864,
                   15001,15277,15575,15720,15888,15997,16133,16296,16424,16584,16782,16975,17085,17186,17349,
                   17488,17629,17754,17844,17995})
            if(f==k)still(*FString::Printf(TEXT("M%05d"),f));
    }
#else
    fail(TEXT("Windows editor witness only"));
#endif
    return;
}
