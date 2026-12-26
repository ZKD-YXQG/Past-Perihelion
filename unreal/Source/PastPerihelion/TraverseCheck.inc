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
    const bool FromLab=Route==1 || (Route==3 && FParse::Param(FCommandLine::Get(),TEXT("FemalePilot")));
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
    if(Step>=66 && S->Partner && (Since==2 || !(Since%113))){
        const auto* Mate=S->Partner.Get();
        UE_LOG(LogTemp,Display,TEXT("WATCH step=%d state=%d gap=%.0f route=%d partner %s local %s walking=%.1f orders=%d active=%d queued=%d here=%s"),Step,S->Mission,FVector::Dist2D(Mate->Anchor(),P),Route,
            *Mate->Anchor().ToString(),*S->ToDeck(Mate->Anchor()).ToString(),Mate->GetVelocity().Size2D(),int(Mate->Ordered),int(Mate->IsWorking),Mate->PathTaken.Num(),*Local.ToString());
    }
    if(Frame-LastMove>476||Since>3400||Frame>36200){
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE_status pawn=%d cut=%d intro=%f paused=%d delta=%f global=%f"),int(Wake),bCut,Intro,UGameplayStatics::IsGamePaused(this),Delta,GetWorld()->GetTimeSeconds());
        UE_LOG(LogTemp,Error,TEXT("TRAVERSE_FAIL route=%d node=%d frame=%d pos=%s deck=%s tool=%s outside=%d held=%d available=%d panel=%d hot=%.1f"),Route,Step,Frame,*P.ToString(),*Local.ToString(),*V.ToString(),S->bOutside,HeldAction,Action(),int(Panel),S->Trail.Heat);
        FPlatformMisc::RequestExitWithStatus(false,8);return;
    }
    auto Towards=[&](FVector Goal,double Radius){
        const FVector D=Goal-V;
        if(D.Size2D()<=Radius)return true;
        if(Rover&&!bDrone){
            const double Angle=FRotator::NormalizeAxis(D.Rotation().Yaw-Rover->GetActorRotation().Yaw);
            const float TurnAxis=FMath::Clamp(float(Angle)/19.f,-1.f,1.f);
            Strafe(TurnAxis);
            if(FMath::Abs(Angle)<25.)Forward(FMath::Clamp(float(D.Size2D()-Radius)/123.f,.125f,1.f));
            return false;
        }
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
    case 0: if(Frame==5){Activate(1);Number(FromLab?2:1);Ascend();Next();}break;
    case 1: if(Ready())Next();break;
    case 2: Room(-41,-121);break;
    case 3:
        if(Panel==EPanel::Service){
            if(CanAdjust())Number(T.Aux==0?1:!(T.Links&1)?1:!(T.Links&4)?3:4);
        }else if(T.Aux==1)ToUse(40,D(-526,142));
        else if(T.Aux==2 && !Towards(D(-41,-121),32))break;
        else Aim(1,{-40,-255,124},S->Stage()!=ERepairStage::Dark);
        break;
    case 4: Room(219,157);break;
    case 5:
        if(Panel==EPanel::Service){
            if(CanAdjust())Number(T.Pressure==96?3:T.Pressure>96?2:1);
        }else Aim(2,{352,193,128},S->Stage()>=ERepairStage::HatchOpen);
        break;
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
    case 16: Head(S->Station(PPField::Recorder),FromLab?495.:2204.);break;
    case 17: Tool();Next();break;
    case 18: Act(7,S->Station(PPField::Recorder),S->bDecoded);break;
    case 19: StopTool();Next();break;
    case 20: Act(4,S->Station(PPField::Recorder),S->bSurveyed);break;
    case 21:{
        static int Bay=0;
        auto Tube=[&](double x,double y){return S->AtTube({x,y,90});};
        auto WalkTo=[&](double x,double y,double R=24.){if(Towards(Tube(x,y),R))++Bay;};
        if(Bay==0){WalkTo(0,1260,49);break;}
        if(Bay==1){WalkTo(0,733);break;}
        if(Bay==2){Tool();++Bay;break;}
        if(Bay<6 && FromLab){
            if(T.Carrier==0)ToUse(42,Tube(-114,267));
            else if(T.Carrier==1)ToUse(43,Tube(109,253));
            else if(T.Carrier==2){
                if(V.X<S->AtTube({-52,216,0}).X)ToUse(44,Tube(-112,262));
                else Towards(Tube(-112,262),23);
            }else Bay=6;
            break;
        }
        if(Bay==3){WalkTo(0,-137);break;}
        if(Bay==4){if(T.Carrier>=3)++Bay;else ToUse(41,Tube(-43,-251));break;}
        if(Bay==5){StopTool();++Bay;break;}
        if(Bay==6){
            if(S->LiftTravel>.88f){
                if(!S->FrostLock.Freed||S->FrostLock.UnderPhysics!=S->FrostLock.Cells.Num()){
                    UE_LOG(LogTemp,Error,TEXT("TRAVERSE_FAIL 07 freeze interlock"));FPlatformMisc::RequestExitWithStatus(false,8);return;
                }
                WalkTo(0,-198);
            }
            break;
        }
        if(Bay==7){if(T.Carrier>=4){++Bay;UE_LOG(LogTemp,Display,TEXT("SALVAGE_PASS route=%d ice=%d"),Route,S->FrostLock.Freed);}
            else ToUse(45,Tube(0,-634));break;}
        if(Bay==8){WalkTo(0,1320,48);break;}
        if(Panel==EPanel::Grid){Number(1);Number(2);Number(5);Activate(60);}
        else Act(18,S->Station(PPField::Transformer),T.Cell);
        break;}
    case 22: Head(S->Station(PPField::Refuge)+FVector(0,-576,0));break;
    case 23: if(Panel==EPanel::Shelter)Number(Route==2?1:2);
        else Act(19,S->Station(PPField::Refuge),T.Shunt!=0);
        break;
    case 24:{
        static int ExitLeg=0;
        const FVector Origin=S->Station(PPField::Refuge);
        if(ExitLeg==0){if(Towards(Origin+FVector(2,-357,0),32))++ExitLeg;}
        else if(ExitLeg==1){if(Towards(Origin+FVector(528,-351,0),44))++ExitLeg;}
        else Head(Origin+FVector(541,548,0));
        break;}
    case 25: Head({1211,-2062,0},47);break;
    case 26: Head({1220,-1224,0},42);break;
    case 27: Room(1214,-142,28);break;
    case 28:
        if(Panel==EPanel::Service){if(CanAdjust())Number(Route);}
        else Act(5,D(982,128),T.Drive>=1);
        break;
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
    case 67:if(S->Partner && S->WardLift>.85f){PartnerOrder();if(S->Partner->Stationed)Next();}break;
    case 68:Room(2143,540,26);break;
    case 69:if(S->Partner->Stationed){PartnerOrder();if(!S->Partner->Stationed)Next();}break;
    case 70:Room(2144,1481,48);break;
    case 71:Act(28,D(2827,2356),S->Mission==8);break;
    case 72:Act(29,D(1855,1902),S->Mission==9);break;
    case 73:Room(3724,1898,29);break;
    case 74:
        if(S->Mission==10){Next();break;}
        if(Panel==EPanel::Pulse){
            if(Missed==0&&S->MedicalPins==0){TapEpoch=FPlatformTime::Seconds();PressUse();break;}
            constexpr float B[]={.283f,.749f,.458f};
            int Index=FMath::Clamp(S->MedicalPins,0,2);
            TapEpoch=FPlatformTime::Seconds()-B[Index]/(.472+Index*.047);PressUse();
        }else ToUse(30,D(3820,1906));
        break;
    case 75:Room(2147,1434,29);break;
    case 76:Room(2145,537,28);break;
    case 77:Room(2142,0,23);break;
    case 78:Room(1211,0);break;
    case 79:Room(1222,-212,28);break;
    case 80:Head({1221,-1184,0},61);break;
    case 81:Head({1221,-2120,0},55);break;
    case 82:Act(31,S->Station(PPField::Kit)+FVector(0,214,0),S->Mission==11);break;
    case 83:Head(S->Station(PPField::Kit)+FVector(-348,119,0),36);break;
    case 84:Act(32,S->Station(PPField::Feed)+FVector(31,183,0),S->Mission==12);break;
    case 85:Head(S->Station(PPField::Feed)+FVector(365,81,0),51);break;
    case 86:Act(33,S->Station(PPField::Valve)+FVector(0,209,0),S->Mission==13);break;
    case 87:Head(S->Station(PPField::Valve)+FVector((Route==3?1.:-1.)*402,33,0),37);break;
    case 88:Act(34,S->Station(PPField::Mech+Route-1)+FVector(0,164,0),S->Mission==14);break;
    case 89:Head(S->Station(PPField::Mech+Route-1)+FVector((Route==3?1.:-1.)*386,59,0),33);break;
    case 90:if(S->FieldJob>=8.f){Tool();Next();}break;
    case 91:Act(35,S->Station(PPField::DriveHead+Route-1)+FVector(0,151,0),S->Mission==15);break;
    case 92:Act(36,S->Station(PPField::DriveHead+Route-1)+FVector(0,214,0),S->Mission==16);break;
    case 93:
        // The supply hut lies directly across the return bearing from the brine well.
        // Swing round its west wall and rejoin the packed approach by the kit.
        if(Route==2 && P.Y<-11350.)Towards({-4510,-10820,0},38.);
        else Head({1211,-2062,0},47);
        break;
    case 94:Head({1220,-1224,0},42);break;
    case 95:Room(1214,-142,28);break;
    case 96:Room(1201,0);break;
    case 97:Room(2140,0);break;
    case 98:Room(2144,1510,39);break;
    case 99:Act(37,D(2827,2356),S->Mission==17);break;
    case 100:if(S->Mission>=18)Next();else if(Panel==EPanel::Switchboard)Number(Route==2?1:2);else ToUse(38,D(2827,2337));break;
    case 101:Act(39,D(2827,2337),S->Mission==19);break;
    case 102:
        if(!S->Partner || S->Partner->Travelled<33000 || !S->Partner->Treads || !S->Allocation || !SaveSlot(3)){UE_LOG(LogTemp,Error,TEXT("TRAVERSE_FAIL missing partner"));FPlatformMisc::RequestExitWithStatus(false,9);return;}
        UE_LOG(LogTemp,Display,TEXT("WATCH_PASS route=%d walked=%.1f steps=%d pins=%d job=%.1f outcome=%d"),Route,S->Partner->Travelled*.01,S->Partner->Treads,S->MedicalPins,S->FieldJob,S->Allocation);
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE_PASS route=%d lab=%d distance=%.1fm remote=%.1fm heat=%.1f seconds=%.1f"),Route,int(FromLab),Travelled*.01,Remote*.01,T.Heat,Frame/30.);
        Step++;FPlatformMisc::RequestExit(false);return;
    }
}
#endif
