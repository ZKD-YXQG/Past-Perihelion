// SPDX-License-Identifier: MIT
// A quick framing pass with an explicit sensor timestamp on each proof.
if(FParse::Param(FCommandLine::Get(),TEXT("RelayProof"))){
    const int f=TickCount-10;
    // Use the targets actually published by the previous HUD draw. The
    // fixture has its own user directory and never sends desktop input.
    auto activate=[&](int op,int arg){
        U::Button b;
        for(const auto& offered:Buttons)if(offered.Op==op&&offered.Arg==arg&&offered.Hold==0.f){
            b=offered;break;
        }
        if(!b.Op||b.Rect.GetSize().GetMin()<=0||!b.Hit(b.Rect.GetCenter()))return false;
        WasHeld=false;HoldTime=0;
        Hold(b.Op,b.Arg,b.Aux,b.Hold,1.f/60.f);
        return true;
    };
    if(f==0)J={};
    if(f==12)still(TEXT("00-Arrival"));
    if(f==14){J.BeginVoyage(16138342);Go(P::Checklist);Act(U::SkipEcho);PhaseAge=9.63f;}
    if(f==26){
        if(!ReliefBuilt||InspectionParts.Num()!=19||!InspectionGlass||!ShieldGlass){fail(TEXT("scan components missing"));return;}
        still(TEXT("01-Ready"));
    }
    auto station=[&](int frame,int row,float offset,const TCHAR* name){
        if(f==frame){
            if(!J.Testing()&&(!activate(U::Inspect,row))){
                fail(TEXT("inspection row unavailable"));return;
            }
            if(J.Console.Running!=row||!J.Testing()){fail(TEXT("cannot start service test"));return;}
            J.Console.Elapsed=offset;
        }
        if(f==frame+6){
            for(const auto& b:Buttons)if(b.Op==U::Inspect||b.Op==U::Depart){fail(TEXT("premature test target"));return;}
            if((row!=1&&!GlassActive)||(row==1&&GlassActive)){fail(TEXT("unexpected hull mode"));return;}
            if(row==1&&offset<4.f&&!Jets[0]->IsVisible()){fail(TEXT("no test plume"));return;}
            if(row==1&&offset>4.2f&&offset<6.15f){
                bool lit=false;for(auto& light:TrimLamps)lit|=light->IsVisible();
                if(!lit){fail(TEXT("no test jets"));return;}
            }
            if(row==1&&offset>6.5f&&!ShieldGlass->IsVisible()){fail(TEXT("missing test field"));return;}
            if(row==1&&offset>6.5f)UE_LOG(LogTemp,Display,TEXT("FIELD_WITNESS base=%s relative=%s size=%s actor=%d shader=%s gain=%.2f"),
                *Vessel->GetActorLocation().ToString(),*ShieldGlass->GetRelativeLocation().ToString(),*ShieldGlass->Bounds.BoxExtent.ToString(),
                int(ShieldGlass->GetOwner()->IsHidden()),*GetNameSafe(ShieldGlass->GetMaterial(0)),InspectionRim->K2_GetScalarParameterValue(TEXT("Gain")));
            still(name);
        }
    };
    auto leave=[&](int frame,int row){
        if(f==frame)J.Console.Elapsed=PP7::Commissioning::Duration[row]-.013;
        if(f==frame+4&&(!(J.Marks&(1<<row))||J.Testing()||GlassActive)){fail(TEXT("pulse did not settle"));return;}
    };
    station(30,0,1.36f,TEXT("02-Purge"));
    station(40,0,3.23f,TEXT("03-Bulkheads"));
    station(50,0,5.84f,TEXT("04-Sealed"));
    leave(59,0);
    if(f==66)still(TEXT("05-Sound"));
    station(70,1,2.06f,TEXT("06-Ignition"));
    station(80,1,3.42f,TEXT("07-Drive"));
    station(90,1,4.83f,TEXT("08-Jets"));
    station(100,1,6.97f,TEXT("09-Deflector"));
    leave(109,1);
    station(120,2,1.78f,TEXT("10-Water"));
    station(130,2,2.75f,TEXT("11-Filter"));
    station(140,2,3.97f,TEXT("12-Air"));
    station(150,2,5.63f,TEXT("13-Climate"));
    leave(159,2);
    if(f==170)still(TEXT("14-Clear"));
    if(f==174){
        if(KeyButton.Op!=U::Depart||!activate(U::Depart,0)){fail(TEXT("no trial target"));return;}
    }
    if(f==193){
        if(J.PhaseId!=P::Pilotage||GlassActive){fail(TEXT("test exit"));return;}
        still(TEXT("15-Attitude"));
    }
    if(f==197)Go(P::Destination);
    if(f==208)still(TEXT("16-Orbit"));
    if(f==211)Go(P::Handoff);
    if(f==222)still(TEXT("17-Watch"));
    if(f==225){Go(P::LastBurn);J.Seconds=4.52f;}
    if(f==240)still(TEXT("18-Strike"));
    if(f==247)Go(P::Safing);
    if(f==268)still(TEXT("19-Reserve"));
    if(f==271)J.Console.ReserveUsed=8.24;
    if(f==285)still(TEXT("20-Online"));
    if(f==290)J.Console.ReserveUsed=27.6;
    if(f==302)still(TEXT("21-Emergency"));
    if(f==305)Go(P::SelfCheck);
    if(f==319)still(TEXT("22-Startup"));
    if(f==326){StartRun(true);Act(U::FastForward);Act(U::Boot);}
    if(f==343)still(TEXT("23-Revive"));
    if(f==346){Tutorial=false;Act(U::Wake,P::Mechanic);Open(0);}
    if(f==371)still(TEXT("24-Atlas"));
    if(f==375){Act(U::SelectSite,P::Switchyard);}
    if(f==393)still(TEXT("25-Order"));
    if(f==397)Open(U::Pause);
    if(f==417)still(TEXT("26-Pause"));
    if(f==422)Open(U::Settings);
    if(f==442)still(TEXT("27-Preferences"));
    if(f==448&&(!activate(U::SettingsTab,1)||SettingsGroup!=1)){fail(TEXT("audio tab"));return;}
    if(f==463)still(TEXT("28-Audio"));
    if(f==467&&(!activate(U::SettingsTab,2)||SettingsGroup!=2)){fail(TEXT("controls tab"));return;}
    if(f==485)still(TEXT("29-Input"));
    if(f==489){Open(U::Closed);Open(U::Directory);}
    if(f==505)still(TEXT("30-Directory"));
    if(f==508){if(!activate(U::PickPage,U::Inventory)||Page!=U::Inventory){fail(TEXT("missing supply page"));return;}}
    if(f==523){Back();if(Page!=U::Directory){fail(TEXT("cannot restore desk"));return;}}
    static double asleep=0.;
    if(f==531){Open(0);Go(P::Safing);}
    if(f==540){
        if(J.Interlocks||KeyButton.Op==U::Shutdown||!activate(U::SetLatch,1)||J.Interlocks!=2){
            fail(TEXT("wrong initial contactor"));return;}
    }
    if(f==544&&(!activate(U::SetLatch,0)||J.Interlocks!=3)){fail(TEXT("manual wake failed"));return;}
    if(f==549){
        if(KeyButton.Op!=U::Shutdown||KeyButton.Hold<.9f){fail(TEXT("missing guarded shutdown"));return;}
        Open(U::Pause);asleep=J.Console.ReserveUsed;
    }
    if(f==566){
        if(J.Console.ReserveUsed!=asleep){fail(TEXT("timer leaked during pause"));return;}
        Back();
    }
    // Drive the existing virtual finger through Handle(). Release halfway
    // then press again. Only a fresh, uninterrupted hold can trip the rail.
    static int releaseAt=0,secondAt=0,cutAt=0,verifyAt=0;
    if(f==579){
        if(KeyButton.Op!=U::Shutdown){fail(TEXT("lost early cutoff after pause"));return;}
        TouchTest=true;FingerPoint=KeyButton.Rect.GetCenter();Finger=true;
        releaseAt=f+FMath::RoundToInt(.53f/dt);
        secondAt=releaseAt+4;
        cutAt=secondAt+FMath::CeilToInt(.99f/dt);
        verifyAt=cutAt+FMath::CeilToInt(.63f/dt);
    }
    if(releaseAt>0&&f==releaseAt){
        if(HoldTime<.4f||J.Console.Closing){fail(TEXT("tap bypassed hold"));return;}
        still(TEXT("31-Hold"));Finger=false;
    }
    if(secondAt>0&&f==secondAt){
        if(HoldTime||J.Console.Closing){fail(TEXT("release did not cancel"));return;}
        Finger=true;
    }
    if(cutAt>0&&f==cutAt){
        Finger=false;
        if(!J.Console.Closing||J.Console.Remaining()>.54f){fail(TEXT("long press ignored"));return;}
    }
    if(verifyAt>0&&f==verifyAt){
        TouchTest=false;
        if(J.PhaseId!=P::DescentFilm){fail(TEXT("manual contactor did not trip"));return;}
        UE_LOG(LogTemp,Display,TEXT("RELAY_CONTROLS_OK key rows, tabs, manual latches, pause, release and cutoff"));
        pass();
    }
    return;
}
