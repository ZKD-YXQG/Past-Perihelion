#if WITH_EDITOR
// Continuous moves, not teleport tests. Use actual CharacterMovement collision,
// button hold time and thermal integration. A blocked waypoint fails with its
// current world and deck positions, never by placing the character past it.
if(FParse::Param(FCommandLine::Get(),TEXT("TraverseCheck"))){
    static int Step=0,Frame=0,LastMove=0,Route=3,Since=0;
    static FVector Track=FVector::ZeroVector;
    static double Travelled=0.,Remote=0.;
    ++Frame;++Since;
    if(Frame==1){
        FApp::SetFixedDeltaTime(1./30.);FApp::SetUseFixedTimeStep(true);
        FApp::SetVolumeMultiplier(0);
        FParse::Value(FCommandLine::Get(),TEXT("WalkRoute="),Route);
    }
    const auto P=GetActorLocation()-S->GetActorLocation();
    const auto V=ViewPosition()-S->GetActorLocation();
    const auto Local=S->ToDeck(P);
    auto Next=[&](){
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE route=%d node=%d t=%.1f heat=%.1f at %s action=%d"),Route,Step,Frame/30.,S->Trail.Heat,*P.ToString(),Action());
        Step++;Since=0;LastMove=Frame;Track=V;
    };
    if(!HasMenu()&&Ready()){
        Travelled+=GetVelocity().Size2D()*Delta;
        if(Rover)Remote+=Rover->GetVelocity().Size2D()*Delta;
    }
    if(FVector::Dist2D(Track,V)>20){LastMove=Frame;Track=V;}
    if(Frame-LastMove>370||Since>2700||Frame>29500){
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE_status pawn=%d cut=%d intro=%f paused=%d delta=%f global=%f"),int(Wake),bCut,Intro,UGameplayStatics::IsGamePaused(this),Delta,GetWorld()->GetTimeSeconds());
        UE_LOG(LogTemp,Error,TEXT("TRAVERSE_FAIL route=%d node=%d frame=%d pos=%s deck=%s tool=%s outside=%d held=%d available=%d panel=%d hot=%.1f"),Route,Step,Frame,*P.ToString(),*Local.ToString(),*V.ToString(),S->bOutside,HeldAction,Action(),int(Panel),S->Trail.Heat);
        FPlatformMisc::RequestExitWithStatus(false,8);return;
    }
    auto Towards=[&](FVector Goal,double Radius){
        const FVector D=Goal-V;
        if(D.Size2D()<=Radius)return true;
        auto* Walker=Rover?Rover.Get():static_cast<ACharacter*>(this);
        Controller->SetControlRotation(FRotator(0,D.Rotation().Yaw,0));
        Walker->AddMovementInput(D.GetSafeNormal2D(),FMath::Clamp((D.Size2D()-Radius)/60.,.23,1.),Rover!=nullptr);
        return false;
    };
    auto Head=[&](FVector Dest,double Radius=51.){if(Towards(Dest,Radius))Next();};
    auto D=[&](double x,double y){return S->Deck(FVector(x,y,91));};
    auto Room=[&](double x,double y,double Radius=27.){Head(D(x,y),Radius);};
    auto ToUse=[&](int Id,FVector Dest){
        if(bHeld)return;
        if(Action()==Id){PressUse();return;}
        Towards(Dest,12.);
    };
    auto Act=[&](int Id,FVector Dest,bool Done){if(Done){Next();return;}ToUse(Id,Dest);};
    auto Aim=[&](int Id,FVector PanelPos,bool Done){
        if(Done){Next();return;}
        Controller->SetControlRotation((S->GetActorLocation()+S->Deck(PanelPos)-Camera->GetComponentLocation()).Rotation());
        if(Action()==Id&&!bHeld)PressUse();
    };
    const auto& T=S->Trail;
    switch(Step){
    case 0: if(Frame==5){Activate(1);Number(Route==1?2:1);Ascend();Next();}break;
    case 1: if(Ready())Next();break;
    case 2: Room(-41,-121);break;
    case 3: Aim(1,{-40,-255,124},S->Stage()!=ERepairStage::Dark);break;
    case 4: Room(219,157);break;
    case 5: Aim(2,{352,193,128},S->Stage()>=ERepairStage::HatchOpen);break;
    case 6: Room(256,-11);break;
    case 7: Room(726,7);break;
    case 8: Act(16,D(622,196),T.Suit);break;
    case 9: Act(3,D(1210,-228),S->Jam==1);break;
    case 10: Act(14,D(545,-234),S->Jam==2);break;
    case 11: Act(15,D(1210,-237),S->bAirlock);break;
    case 12: Room(1220,-246,22);break;
    case 13: Head({1223,-960,0},51);break;
    case 14: Head({1211,-2170,0},60);break;
    case 15: if(Panel==EPanel::Tuner){Number(1);Number(1);Number(2);Number(3);Number(3);Activate(53);}
        else Act(17,S->Station(PPField::Uplink),T.Uplink);
        break;
    case 16: Head(S->Station(PPField::Recorder),Route==1?495.:2204.);break;
    case 17: Tool();Next();break;
    case 18: Act(7,S->Station(PPField::Recorder),S->bDecoded);break;
    case 19: StopTool();Next();break;
    case 20: Act(4,S->Station(PPField::Recorder),S->bSurveyed);break;
    case 21: if(Panel==EPanel::Grid){Number(1);Number(2);Number(5);Activate(60);}
        else Act(18,S->Station(PPField::Transformer),T.Cell);
        break;
    case 22: Head(S->Station(PPField::Refuge)+FVector(0,-576,0));break;
    case 23: if(Panel==EPanel::Shelter)Number(Route==2?1:2);
        else Act(19,S->Station(PPField::Refuge),T.Shunt!=0);
        break;
    case 24:{
        const auto Offset=V-S->Station(PPField::Refuge);
        if(Offset.Y<-74 && Offset.X<168)Towards(S->Station(PPField::Refuge)+FVector(179,-99,0),9);
        else if(Offset.Y<82)Towards(S->Station(PPField::Refuge)+FVector(181,104,0),17);
        else if(Offset.Y<154&&Offset.X>35)Towards(S->Station(PPField::Refuge)+FVector(12,143,0),11);
        else Head(S->Station(PPField::Refuge)+FVector(0,522,0));
        break;}
    case 25: Head({1211,-2062,0},47);break;
    case 26: Head({1220,-1224,0},42);break;
    case 27: Room(1214,-142,28);break;
    case 28: Act(5,D(982,128),T.Drive>=1);break;
    case 29: Room(795,175);break;
    case 30: Room(797,1638);break;
    case 31:
        if(Panel==EPanel::Coolant){
            for(int i:{4,5,5,5,1,2,2,6,6,6,7})Activate(75+i);
            Activate(87);
        }else Act(23,D(785,2168),T.Drive>=2);
        break;
    case 32: Room(-451,1807);break;
    case 33: Tool();Next();break;
    case 34: Act(24,D(-827,1826),T.Drive>=3);break;
    case 35: Room(-1102,1825);break;
    case 36: Act(25,D(-1344,2073),T.Drive>=4);break;
    case 37: StopTool();Next();break;
    case 38: Room(-1241,1811);break;
    case 39: Act(26,D(-2589,1810),T.Drive>=5);break;
    case 40: Room(776,1802);break;
    case 41: Room(794,103);break;
    case 42: Act(27,D(982,128),S->bMainPower);break;
    case 43: if(S->Companion==Route)Next();else if(!Pick)Number(Route==3?2:1);else ToUse(6,D(965,95));break;
    case 44: Room(1221,-191);break;
    case 45: Head({1220,-1190,0},58);break;
    case 46: Head({1221,-2120,0},67);break;
    case 47: if(OnRadio()){if(Route==3)Next();else Head(S->Site(1),Route==1?2380:818);}break;
    case 48: DeployDrone();if(bDrone){Ascend();Ascend();}Next();break;
    case 49: Act(8,S->Site(1),S->Mission==2);break;
    case 50: if(bDrone){Descend();Descend();Descend();Descend();}Next();break;
    case 51: Act(8,S->Site(2),S->Mission==3);break;
    case 52: StopTool();Next();break;
    case 53: if(Route==3)Next();else Head(S->Station(PPField::Mast),Route==1?1861:923);break;
    case 54: DeployDrone();if(bDrone){Ascend();Ascend();Ascend();}Next();break;
    case 55: Head(S->Station(PPField::Mast),Route==3?535.:294.);break;
    case 56: if(T.Mast)Next();else if(!bHeld&&Action()==20)PressUse();break;
    case 57: StopTool();Next();break;
    case 58: Act(21,S->Station(PPField::Cache),T.Cache);break;
    case 59: Head({1211,-2062,0},47);break;
    case 60: Head({1220,-1224,0},42);break;
    case 61: Room(1214,-142,28);break;
    case 62: Act(9,D(981,112),S->Mission==4);break;
    case 63: Act(10,D(1184,73),S->Mission==5);break;
    case 64: Room(1210,0);break;
    case 65: Act(11,D(1705,0),S->Mission==6);break;
    case 66: Act(12,D(2095,0),S->Mission==7);break;
    case 67:
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE_PASS route=%d distance=%.1fm remote=%.1fm heat=%.1f seconds=%.1f"),Route,Travelled*.01,Remote*.01,T.Heat,Frame/30.);
        Step++;FPlatformMisc::RequestExit(false);return;
    }
}
#endif
