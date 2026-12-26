// Opt-in checks in an editor-only session. No autosaves or persistent locale changes.
if(FParse::Param(FCommandLine::Get(),TEXT("EquatorCheck"))&&FParse::Param(FCommandLine::Get(),TEXT("PPChinese"))){
    static int Step=0;
    static FVector Base,Axis;
    static double StartYaw=0.,Advance=0.,SpinX=0.,SpinY=0.;
    ++Step;
    FApp::SetVolumeMultiplier(0);
    auto Still=[&](const TCHAR* Name){
        if(FParse::Param(FCommandLine::Get(),TEXT("NullRHI")))return;
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Equator-%s.png"),Name));
        FScreenshotRequest::RequestScreenshot(File,false,false,false,FIntRect(),true);
    };
    auto Fail=[](const TCHAR* Reason){
        UE_LOG(LogTemp,Error,TEXT("EQUATOR_FAIL %s"),Reason);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(Step==5)Still(TEXT("Chinese"));
    if(Step==8)Activate(7);
    if(Step==11){
        if(!PPText::English()){Fail(TEXT("menu toggle"));return;}
        Still(TEXT("English"));
    }
    if(Step==14)Activate(4);
    if(Step==17)Still(TEXT("Settings"));
    if(Step==20){Back();Activate(1);}
    if(Step==24)Still(TEXT("Crew"));
    if(Step==27){
        Wake=EWake::Male;Intro=6;Menu(EPanel::None);
        auto* R=NewObject<UPPLogbook>();
        R->Hero=1;R->Crew=3;R->Progress=1;R->Stage=3;R->Flags=1+2+4+8+16+64;
        R->Trail.Suit=true;R->Trail.Uplink=true;R->Trail.Cell=true;R->Trail.Shunt=2;
        R->Trail.Drive=5;R->Trail.Carrier=4;
        S->Restore(R);
        SetActorLocation(S->Position(1200,-3580,S->Height(1200,-3580)+105),false,nullptr,ETeleportType::TeleportPhysics);
        Controller->SetControlRotation(FRotator(6,89,0));
        GetCharacterMovement()->StopMovementImmediately();
    }
    if(Step==36)Still(TEXT("Site"));
    if(Step==38){Chart();Activate(69);}
    if(Step==42){
        if(SelectedLog!=5||!RecordLine(5)||!FString(RecordLine(5)).Contains(TEXT("Eos"))){Fail(TEXT("translated flight log"));return;}
        Still(TEXT("Map"));
    }
    if(Step==45){Language();Still(TEXT("MapZh"));}
    if(Step==49){Back();Language();}
    if(Step==52){Tool();}
    if(Step>=53 && Step<183 && (!Rover||bDrone||!Carriage||Wheels.Num()!=6)){Fail(TEXT("rover attachment"));return;}
    if(Step==71){
        Base=Rover->GetActorLocation();StartYaw=Rover->GetActorRotation().Yaw;SpinX=TrackRoll[0];SpinY=TrackRoll[1];
    }
    if(Step>=71 && Step<91)Strafe(-1.f);
    if(Step==88)Still(TEXT("Rover"));
    if(Step==103){
        const double Side=FVector::Dist2D(Base,Rover->GetActorLocation());
        const double Heading=FRotator::NormalizeAxis(Rover->GetActorRotation().Yaw-StartYaw);
        const double L=FRotator::NormalizeAxis(TrackRoll[0]-SpinX),R=FRotator::NormalizeAxis(TrackRoll[1]-SpinY);
        UE_LOG(LogTemp,Display,TEXT("EQUATOR_TURN drift=%.3f cm yaw=%.1f wheels=%.1f/%.1f"),Side,Heading,L,R);
        if(Side>1.5||FMath::Abs(Heading)<21.||L*R>=0.){Fail(TEXT("pivot"));return;}
        StartYaw=Rover->GetActorRotation().Yaw;Turn(41.f);
    }
    if(Step==109){
        if(FMath::Abs(GimbalYaw)<45.||FMath::Abs(Rover->GetActorRotation().Yaw-StartYaw)>.1){Fail(TEXT("gimbal"));return;}
        Axis=Rover->GetActorForwardVector();Base=Rover->GetActorLocation();
    }
    if(Step>=109&&Step<131)Forward(1.f);
    if(Step==123)Still(TEXT("Track"));
    if(Step==144){
        const auto D=Rover->GetActorLocation()-Base;
        Advance=D|Axis;
        if(Advance<80.||FMath::Abs(D|Rover->GetActorRightVector())>5.){Fail(TEXT("forward"));return;}
    }
    if(Step>=144&&Step<172)Forward(-1.f);
    if(Step==182){
        const double Reverse=Advance-((Rover->GetActorLocation()-Base)|Axis);
        if(Reverse<72.){Fail(TEXT("reverse"));return;}
        UE_LOG(LogTemp,Display,TEXT("EQUATOR_PASS wheel_count=%d forward=%.1f reverse=%.1f languages=2"),Wheels.Num(),Advance,Reverse);
        StopTool();FPlatformMisc::RequestExit(false);return;
    }
}
