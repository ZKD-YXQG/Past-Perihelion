#if WITH_EDITOR
if(FParse::Param(FCommandLine::Get(),TEXT("RecordDescent"))){
    static int SequenceFrame=-32;
    if(SequenceFrame==-32){FApp::SetFixedDeltaTime(1./24.);FApp::SetUseFixedTimeStep(true);}
    if(SequenceFrame==0){Activate(1);Number(1);}
    if(SequenceFrame>=0 && SequenceFrame<816){
        const auto Path=FPaths::ProjectSavedDir()/TEXT("Sequence")/FString::Printf(TEXT("Shot%04d.png"),SequenceFrame);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Path),false,false,false,FIntRect(),true);
        if(SequenceFrame<815)Cut(1.f/24.f);
    }
    if(++SequenceFrame>820)FPlatformMisc::RequestExit(false);
    return;
}
#endif
#if WITH_EDITOR
if(FParse::Param(FCommandLine::Get(),TEXT("SignalCheck"))){
    FApp::SetVolumeMultiplier(0);
    static int TestStep=0,Route=3,Frames=0;
    auto Shot=[&](const TCHAR* Label){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("R%d-%s.png"),Route,Label)),false,false,false,FIntRect(),true);
    };
    auto Place=[&](FVector P,float Yaw=0){
        SetActorLocation(S->GetActorLocation()+P,false,nullptr,ETeleportType::TeleportPhysics);
        Controller->SetControlRotation(FRotator(0,Yaw,0));GetCharacterMovement()->StopMovementImmediately();
        S->CheckCrossing(GetActorLocation());
    };
    auto Use=[&](int Id){
        PressUse();
        if(HeldAction!=Id){UE_LOG(LogTemp,Display,TEXT("RIFT_LOC pawn=%s eye=%s aim=%s outside=%d stage=%d ready=%d"),*S->ToDeck(GetActorLocation()-S->GetActorLocation()).ToString(),*S->ToDeck(Camera->GetComponentLocation()-S->GetActorLocation()).ToString(),*GetControlRotation().ToString(),S->bOutside,int(S->Stage()),Ready());UE_LOG(LogTemp,Error,TEXT("SIGNAL_BAD step=%d expected=%d actual=%d"),TestStep,Id,HeldAction);FPlatformMisc::RequestExitWithStatus(false,7);return;}
        Answer();ReleaseUse();
    };
    auto Require=[&](bool Okay){
        if(!Okay){UE_LOG(LogTemp,Error,TEXT("SIGNAL_FAIL step=%d route=%d mission=%d"),TestStep,Route,S->Mission);FPlatformMisc::RequestExitWithStatus(false,8);}
    };
    auto Room=[&](FVector P,float Yaw=0){Place(S->Deck(P),Yaw);};
    if(Panel==EPanel::Service){
        static int Index=0;
        if(CanAdjust()){
            auto& T=S->Trail;
            Require(!UGameplayStatics::IsGamePaused(this)&&!S->Companion&&!S->bMainPower);
            if(Workstation==1 && T.Aux==0){
                Index=0;Shot(TEXT("Isolate"));Number(1);
            }else if(Workstation==1){
                if(Index==2){Require(T.Links==2&&T.Aux==2&&S->Stage()==ERepairStage::Dark);Shot(TEXT("Trip"));}
                if(Index==4){Require(T.Links==1);Shot(TEXT("Cable"));Require(SaveSlot(2));}
                if(Index==5){Require(T.Links==5);Shot(TEXT("Bus"));}
                const int Keys[]={2,4,2,1,3,4};
                if(Index>=UE_ARRAY_COUNT(Keys)){Require(false);return;}
                Number(Keys[Index++]);
            }else if(Workstation==2){
                if(Index==6){Shot(TEXT("Pressure"));Number(3);}
                else if(Index==7){Require(S->Stage()==ERepairStage::Powered && T.Pressure==86);Number(1);}
                else if(Index==8){Require(T.Pressure==93);Number(1);}
                else if(Index==9){Require(T.Pressure==100);Number(2);}
                else{Require(T.Pressure==96);Shot(TEXT("Equal"));Number(3);}
                ++Index;
            }else if(Workstation==3){
                Require(T.Shunt>0 && T.Cell);Shot(TEXT("Archive"));Number(Route);
            }
        }
        if(Workstation==1&&ToolKey==1&&S->Trail.Aux==0&&ToolTime<=.44f&&ToolTime+Delta>.44f)Shot(TEXT("Breaker"));
        if(Workstation==2&&ToolKey==1&&ToolTime<=.36f&&ToolTime+Delta>.36f)Shot(TEXT("Valve"));
        if(Workstation==1&&ToolKey==1&&S->Trail.Aux==2&&ToolTime<=.54f&&ToolTime+Delta>.54f)Shot(TEXT("Hand"));
        BenchStep(Delta);return;
    }
    if(TestStep==3 && bCut){
        if(Route==3&&!FParse::Param(FCommandLine::Get(),TEXT("SkipIntro"))){
            static int Capture=0;
            const float At[]={2.f,6.8f,9.63f,10.8f,11.48f,14.6f,19.3f,23.6f,24.9f,26.46f,28.1f,29.34f,31.63f};
            const TCHAR* Tag[]={TEXT("Orbit"),TEXT("Burn"),TEXT("Incoming"),TEXT("Breach"),TEXT("Shards"),TEXT("Black"),TEXT("Dive"),TEXT("Fall"),TEXT("Contact"),TEXT("Ice"),TEXT("Plume"),TEXT("Rest"),TEXT("Silent")};
            if(Capture<UE_ARRAY_COUNT(At) && Elapsed>At[Capture]){Shot(Tag[Capture]);Capture++;}
            Cut(Delta);return;
        }
        Ascend();Require(!bCut);
    }
    if(TestStep==3&&Intro<6){Intro=6;Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));Camera->SetFieldOfView(86);Room(FVector(-40,-125,89),-90);}
    if(TestStep==6){
        if(Frames==12)Shot(TEXT("Jammed"));
        if(Frames==27){
            Require(S->Jam==1&&!S->bAirlock&&!Action());
            Room(FVector(578,-154,89),-90);Use(14);Require(S->Jam==2);
        }
        if(Frames==33){Room(FVector(1221,-168,89),-90);Use(15);}
        if(Frames==39)Shot(TEXT("Plug"));
        if(Frames==91){Require(S->Seal.UnderPhysics==S->Seal.Cells.Num()&&S->Seal.UnderPhysics>0);Shot(TEXT("Lock"));}
        if(Frames>=92 && Frames<213 && GetActorLocation().Y-S->GetActorLocation().Y > -1990)Forward(1);
        if(Frames==144)Shot(TEXT("Ramp"));
        if(Frames==212){
            UE_LOG(LogTemp,Display,TEXT("RIFT WALK %s"),*(GetActorLocation()-S->GetActorLocation()).ToString());
            UE_LOG(LogTemp,Display,TEXT("RIFT_SOUND ice_voices=%d live=%d spatial=%d"),S->ShardSounds,LiveEmitters,Emitters.Num());
        }
        if(Frames==212){
            Require(S->bOutside && GetActorLocation().Y-S->GetActorLocation().Y < -1700);
            Place(FVector(1221,-2130,124),90);
        }
        if(Frames==222)Shot(TEXT("Hull"));
        if(Frames>=223 && S->ToDeck(GetActorLocation()-S->GetActorLocation()).Y<-110)Forward(1);
        if(Frames==426){
            UE_LOG(LogTemp,Display,TEXT("RIFT_RETURN deck=%s outside=%d"),*S->ToDeck(GetActorLocation()-S->GetActorLocation()).ToString(),S->bOutside);
            Shot(TEXT("Return"));Require(!S->bOutside && S->ToDeck(GetActorLocation()-S->GetActorLocation()).Y>-316);
            Place(FVector(1200,-1980,110),-90);
        }
        auto At=[&](int i){Place(S->Station(i)+FVector(0,-189,108),90);};
        auto& Trail=S->Trail;
        if(Frames==433){Require(S->bOutside);At(PPField::Recorder);Require(!Action());At(PPField::Uplink);Use(17);Require(Panel==EPanel::Tuner);}
        if(Frames==436){Number(1);Activate(53);Require(!Trail.Uplink&&HasMenu());Shot(TEXT("Tuner"));}
        if(Frames==445){Activate(54);Number(1);Number(1);Number(2);Number(3);Number(3);Activate(53);Require(Trail.Uplink&&!HasMenu());Chart();}
        if(Frames==450)Shot(TEXT("Chart"));
        if(Frames==455){
            Back();At(PPField::Recorder);Require(!Action());Tool();Use(7);StopTool();Use(4);
            Require(S->bSurveyed&&!S->bMainPower);
            At(PPField::Transformer);Require(!Action());
            Place(S->AtTube({0,724,94}),-90);Tool();
            if(Route==1){
                Place(S->AtTube({-105,265,94}),-90);Use(42);
                Place(S->AtTube({105,265,94}),-90);Use(43);Use(44);Require(Trail.Carrier==2);
                Place(S->AtTube({-105,265,94}),-90);Use(44);
            }else{
                Require(Rover&&!bDrone);
                if(Rover)Rover->SetActorLocation(S->GetActorLocation()+S->AtTube({-46,-178,62}));
                Use(41);StopTool();
            }
            Require(Trail.Carrier==3);Shot(TEXT("Breakaway"));
        }
        if(Frames==457){
            Place(S->AtTube({0,-659,94}),-90);Use(45);Require(Trail.Carrier==4);
            At(PPField::Transformer);Use(18);Activate(60);
            Require(!Trail.Cell&&Panel==EPanel::Grid);
        }
        if(Frames==460){Number(1);Number(4);Number(5);Activate(60);Require(!Trail.Cell&&HasMenu());Number(4);Number(2);Number(5);Shot(TEXT("Grid"));}
        if(Frames==467){
            Number(5);Activate(60);Require(Trail.Cell&&!HasMenu());Trail.Heat=15.f;
            At(PPField::LogA);Use(22);Require(Trail.Records==1&&HasMenu());
        }
        if(Frames==472)Shot(TEXT("Journal"));
        if(Frames==476){Back();At(PPField::Refuge);Require(Warm());}
        if(Frames==508){Require(Trail.Heat>17);Use(19);}
        if(Frames==512)Shot(TEXT("Shunt"));
        if(Frames==519){Number(Route==2?1:2);Require(Trail.Shunt>0&&Trail.Heat>98&&!HasMenu()&&!S->Companion);}
        if(Frames==528)Shot(TEXT("Snow"));
        if(Frames==536){Room(FVector(934,50,90),90);Use(5);Require(Panel==EPanel::Service&&S->Trail.Drive==0&&!S->bMainPower&&!S->Companion);}
        if(Frames==548){Require(S->Trail.History==Route&&S->Trail.Drive==1);Room(FVector(791,2009,90),90);Use(23);Require(Panel==EPanel::Coolant);Activate(87);Require(!Trail.Cooled());}
        if(Frames==555)Shot(TEXT("Coolant"));
        if(Frames==563){for(int i:{4,5,5,5,1,2,2,6,6,6,7})Activate(75+i);Require(Trail.Cooled());}
        if(Frames==568)Shot(TEXT("Circuit"));
        if(Frames==578){Activate(87);Require(Trail.Drive==2);Room(FVector(-629,1825,90),180);Tool();Require(Rover&&!bDrone);Use(24);}
        if(Frames==591)Shot(TEXT("Bore"));
        if(Frames==627){
            Require(S->ValveIce.UnderPhysics==S->ValveIce.Cells.Num()&&S->ValveIce.Freed>0);
            if(Rover)Rover->SetActorLocation(S->Aboard(-1335,1926,64));Use(25);
            StopTool();Require(Trail.Drive==4 && !S->bMainPower);
        }
        if(Frames==695){Room(FVector(-2456,1800,98),180);Use(26);Require(Trail.Drive==5&&!S->bMainPower);}
        if(Frames==697)Shot(TEXT("Flywheel"));
        if(Frames==539)UE_LOG(LogTemp,Display,TEXT("RIFT_EXPEDITION suit=%d calibrated=%d energy=%d shunt=%d logs=%d"),Trail.Suit,Trail.Uplink,Trail.Cell,Trail.Shunt,Trail.Records);

    }
    if(TestStep==13){
        if(Frames==8)Require(!Action());
        if(Frames==61){Require(Stable()&&SurveyLock>=1.4f);Shot(TEXT("Anchor"));}
        if(Frames==66)PressUse();
        if(Frames==155){Require(S->Trail.Mast&&!HeldAction);StopTool();
            Place(S->Station(PPField::Cache)+FVector(0,-190,115));Use(21);Require(S->Trail.Cache && !S->Guest);}
        if(Frames==162){Room(FVector(965,65,95));Use(9);}
    }
    if(TestStep==10&&Frames==6)Shot(TEXT("Field"));
    if(TestStep==16 || TestStep==19){
        if(TestStep==16 || S->ToDeck(GetActorLocation()-S->GetActorLocation()).X<2070)Forward(1);
    }
    if(++Frames>=(TestStep==6?707:TestStep==13?169:TestStep==0?32:TestStep==16||TestStep==19?58:TestStep==5||TestStep==14||TestStep==18?62:10)){
        UE_LOG(LogTemp,Display,TEXT("SIGNAL step=%d route=%d mission=%d position=%s"),TestStep,Route,S->Mission,*(GetActorLocation()-S->GetActorLocation()).ToString());
        Frames=0;
        switch(TestStep++){
        case 0: Require(Panel==EPanel::Title);Shot(TEXT("Title"));break;
        case 1: Activate(1);Shot(TEXT("Select"));break;
        case 2: Number(Route==1?2:1);break;
        case 3:
            if(S->Trail.Aux==3){Require(S->Stage()==ERepairStage::Powered);Room(FVector(230,193,89));break;}
            TestStep=3;
            if(S->Trail.Aux==1){
                Room(FVector(-526,121,89),90);Use(40);Require(S->Trail.Aux==2);
                Room(FVector(-40,-125,89),-90);
            }else{
                Controller->SetControlRotation((S->Aboard(-40,-255,124)-Camera->GetComponentLocation()).Rotation());
                Use(1);Require(Panel==EPanel::Service);
            }
            break;
        case 4: Controller->SetControlRotation((S->Aboard(352,193,128)-Camera->GetComponentLocation()).Rotation());Use(2);break;
        case 5:
            Room(FVector(1210,-183,95),-90);S->CheckCrossing(GetActorLocation());Require(!Action());
            Room(FVector(690,116,94),90);Use(16);Require(S->Trail.Suit);
            Room(FVector(1210,-183,95),-90);Use(3);break;
        case 6: Room(FVector(934,50,90),90);Use(27);Shot(TEXT("Wake"));break;
        case 7: Number(Route==3?2:1);Use(6);Require(S->Companion==Route && !S->Guest);RadioDelay=-.1f;break;
        case 8: Place(FVector(1225,-1390,135),-90);Tool();DeployDrone();Require(bDrone==(Route==3));
            if(bDrone)Ascend();break;
        case 9:{
            const FVector Here=S->Site(1)+FVector(0,0,bDrone?1250:54);
            if(Rover){if(!bDrone)Place(Here+FVector(1145,0,145));Rover->SetActorLocation(S->GetActorLocation()+Here+FVector(-158,0,0));}else Place(Here+FVector(126,0,0));
            break;}
        case 10: Use(8);StopTool();Require(S->Mission==2 && SaveSlot(1));Menu(EPanel::Read);Activate(31);Activate(99);break;
        case 11: Require(S->Mission==2&&S->Companion==Route&&S->bOutside&&!Rover&&S->Trail.Records==1
                &&S->Trail.Suit&&S->Trail.Uplink&&S->Trail.Cell&&S->Trail.Shunt==(Route==2?1:2)&&S->Trail.Grid==21 && S->Trail.Drive==5 && S->Trail.Cooled());
            Place(S->Site(2)+FVector(0,-219,60),90);DeployDrone();
            if(bDrone)Descend();
            if(Rover)Rover->SetActorLocation(S->GetActorLocation()+S->Site(2)+FVector(0,-202,bDrone?400:67));else Place(S->Site(2)+FVector(0,-209,70),90);
            break;
        case 12:
            Use(8);StopTool();Require(S->Mission==3&&!S->Guest);
            Room(FVector(965,65,95));Require(!Action());
            Place(S->Station(PPField::Mast)+FVector(0,-237,110),90);DeployDrone();
            if(bDrone){Ascend();Ascend();Ascend();Rover->SetActorLocation(S->GetActorLocation()+S->Station(PPField::Mast)+FVector(150,-383,1800));}
            break;
        case 13: Room(FVector(1130,0,92));Use(10);break;
        case 14: Require(S->Mission==5&&!S->Guest);Shot(TEXT("Gate"));break;
        case 15: Room(FVector(1210,0,90));break;
        case 16: Require(S->ToDeck(GetActorLocation()-S->GetActorLocation()).X>1600 && S->ToDeck(GetActorLocation()-S->GetActorLocation()).X<1890);Use(11);break;
        case 17: Require(S->Guest&&!S->Guest->IsVisible());break;
        case 18: Require(S->Guest&&S->Guest->IsVisible());Shot(TEXT("Open"));break;
        case 19: Require(S->ToDeck(GetActorLocation()-S->GetActorLocation()).X>=2010);Use(12);break;
        case 20: Require(S->Mission==7);Shot(TEXT("Meet"));break;
        case 21: Menu(EPanel::Pause);Shot(TEXT("Pause"));break;
        case 22:
            Require(UGameplayStatics::IsGamePaused(this));
            if(FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))Activate(4);
            else {Down();Down();Down();Enter();}
            Require(Panel==EPanel::Graphics);Shot(TEXT("Graphics"));break;
        case 23: Back();Activate(3);Shot(TEXT("Slots"));break;
        case 24: Back();Back();Require(!UGameplayStatics::IsGamePaused(this));break;
        case 25:
            UE_LOG(LogTemp,Display,TEXT("SIGNAL_PASS %d"),Route);
            if(--Route==0||FParse::Param(FCommandLine::Get(),TEXT("RouteOnly"))){FPlatformMisc::RequestExit(false);return;}
            TestStep=0;UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true);break;
        }
    }
}
#endif
