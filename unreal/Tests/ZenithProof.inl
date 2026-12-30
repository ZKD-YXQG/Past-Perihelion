// SPDX-License-Identifier: MIT
// Isolated visual fixtures. Force a fixed flight angle independent of the
// desktop pointer. No edits to stored in-game history outside the QA profile.
if(FParse::Param(FCommandLine::Get(),TEXT("ZenithProof"))){
    const int f=TickCount-10;
    if(f==0){J={};J.BeginVoyage(230119);Go(P::Checklist);}
    if(f==7){Act(U::SkipEcho);PhaseAge=13;}
    if(f==24)still(TEXT("00-Yard"));
    if(f==26)Act(U::Inspect,1);
    if(f==64)still(TEXT("01-Drive"));
    if(f==111)still(TEXT("02-Nozzle"));
    if(f==155)still(TEXT("03-Field"));
    if(f==169){Go(P::Pilotage);TapAssist=false;PilotPlan=false;}
    if(f==190)still(TEXT("04-Earth"));
    if(f>=191&&FParse::Param(FCommandLine::Get(),TEXT("ZenithPower"))){
        const int k=(f-191)/51;
        if(k>=10){pass();return;}
        BenchCamera=k%5+1;QuietHUD=true;J.Throttle=k<5?0.f:1.f;
        if((f-191)%51==49){
            UE_LOG(LogTemp,Display,TEXT("ZENITH_BURN %d power=%.2f visibility=%d eye=%.1f"),k,J.Throttle,
                int(Jets[0]->IsVisible()),LastEye.Z);
            still(*FString::Printf(TEXT("%02d-Hot"),5+k));
        }
        return;
    }
    if(f==197)PilotPlan=true;
    if(f>=197&&f<=224)J.Throttle=.99f;
    if(f==222)still(TEXT("05-Planet"));
    if(f==111||f==222){
        auto* cell=Jets[0].Get();const auto lens=cell->GetComponentTransform().InverseTransformPositionNoScale(LastEye)/1736.;
        UE_LOG(LogTemp,Display,TEXT("ZENITH_PLASMA %d read=%d shot=%d duty=%.2f lit=%d scale=%.3f eye=%.1f,%.1f,%.1f"),
            f,J.Readout,int(J.Testing()),J.Throttle,int(cell->IsVisible()),cell->GetRelativeScale3D().X,lens.X,lens.Y,lens.Z);
    }
    if(f==228){Go(P::LastBurn);J.Seconds=1.f;}
    if(f==243)still(TEXT("06-Eos"));
    if(f==246){
        if(FParse::Param(FCommandLine::Get(),TEXT("OnlyOrbit"))){pass();return;}
        BeginMeridian(true);
        J.BeginVoyage(12345*1440u+497u);
    }
    if(f==266)still(TEXT("07-Ice"));
    if(f==271||f==278||f==287)MeridianCommand(M11::Listen);
    if(f==318)still(TEXT("08-Lift"));
    if(f==322){MeridianCommand(M11::Adapt,1);if(J.Planet.Build){fail(TEXT("premature loading"));return;}SwitchAge=6.f;PlanetAge=6.f;}
    if(f==323)MeridianCommand(M11::Adapt,1);
    if(f==338)still(TEXT("09-Keel"));
    if(f==386)SwitchAge=4.1f;
    if(f==389)MeridianCommand(M11::Adapt,0);
    if(f==423)still(TEXT("10-Mount"));
    if(f==494)still(TEXT("11-Lock"));
    if(f==561)MeridianCommand(M11::Adapt,1);
    if(f==611)still(TEXT("12-Feed"));
    if(f==776){MeridianCommand(M11::Lift);MeridianCommand(M11::Assist);}
    if(f==781&&J.Planet.Stage!=M11::Transfer){fail(TEXT("Departure check"));return;}
    if(f>=794){
        constexpr float t[]={1.33f,3.10f,5.6f,7.8f,8.8f,9.6f,10.3f,11.56f,12.21f,13.3f,15.7f,17.f,22.f,29.f,
            38.3f,39.85f,40.75f,41.68f,42.47f,43.24f,44.27f,47.6f,49.2f,51.6f,53.4f};
        int at=(f-794)/6;
        auto& n=J.Planet;
        if(at<UE_ARRAY_COUNT(t)){
            if((f-794)%6==0){
                const float goal=t[at]-.126f;
                while(n.Stage==M11::Transfer&&n.Hop.Seconds<goal-.0001f)n.Update(FMath::Min(.1f,goal-n.Hop.Seconds),{});
            }
            if((f-794)%6==4)still(*FString::Printf(TEXT("%02d-Sky"),13+at));
        }else if(f==969)still(TEXT("38-Touch"));
        if(f>=975){
            // Deliver events through the same controller queue as SceneViewport.
            // No Windows messages, global input or direct gimbal assignments.
            auto* pc=Cast<APlayerController>(GetController());
            auto axis=[&](FKey key,float movement){
                pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),key,
                    movement,1.f/30,1,FPlatformTime::Cycles64()));
            };
            auto press=[&](FKey key,bool pushed){
                pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),key,
                    pushed?IE_Pressed:IE_Released,pushed?1.f:0.f,false,FPlatformTime::Cycles64()));
            };
            if(f==975)still(TEXT("39-Aft"));
            if(f>=976&&f<1000){axis(EKeys::MouseX,38);axis(EKeys::MouseY,-9);}
            if(f==1001||f==1005||f==1010||f==1020||f==1030)
                UE_LOG(LogTemp,Display,TEXT("ZENITH_EYE %d captured=%d yaw=%.2f pitch=%.2f"),f,int(PilotCaptured),EyeOffset,EyeTilt);
            if(f==1001){
                if(!PilotCaptured||EyeOffset<105||EyeTilt>-20){fail(TEXT("relative look"));return;}
                still(TEXT("40-Pan"));press(EKeys::LeftAlt,true);
            }
            if(f==1005){
                if(PilotCaptured){fail(TEXT("pointer release"));return;}
                press(EKeys::LeftAlt,false);
            }
            if(f==1010)press(EKeys::MiddleMouseButton,true);
            if(f==1011)press(EKeys::MiddleMouseButton,false);
            if(f==1014)press(EKeys::V,true);
            if(f==1015)press(EKeys::V,false);
            if(f==1018)still(TEXT("41-Onboard"));
            if(f==1020){
                if(!PilotCaptured||EyeOffset!=0||!MeridianSeat){fail(TEXT("centre and board"));return;}
            }
            if(f>=1021&&f<1029)axis(EKeys::MouseX,-40);
            if(f==1030){
                if(EyeOffset>-20){fail(TEXT("lens aim"));return;}
                still(TEXT("42-Gimbal"));press(EKeys::Escape,true);
            }
            if(f==1031)press(EKeys::Escape,false);
            if(f==1034){
                if(PilotCaptured||!Page){fail(TEXT("menu cursor"));return;}
                Back();
            }
            if(f==1045){
                if(!PilotCaptured||Page){fail(TEXT("pilot cursor"));return;}
                press(EKeys::M,true);
            }
            if(f==1046)press(EKeys::M,false);
            if(f==1053){
                if(!LocalChart||PilotCaptured||!ChartSheet){fail(TEXT("chart capture"));return;}
                still(TEXT("43-Chart"));
                const auto size=ChartBounds.GetSize();
                Pointer=ChartBounds.GetCenter()+FVector2D(-218.,-208.)*(size.X/3200.);
                DropMarker();
                if(!MarkerSet||FMath::Abs(MarkHere.Y+218.f)>.01f||FMath::Abs(MarkHere.X-208.f)>.01f){
                    fail(TEXT("chart origin"));return;
                }
                press(EKeys::MouseScrollUp,true);
            }
            if(f==1054)press(EKeys::MouseScrollUp,false);
            if(f==1062){
                if(ChartGain<1.49f){fail(TEXT("chart scale"));return;}
                still(TEXT("44-Pin"));press(EKeys::Escape,true);
            }
            if(f==1063)press(EKeys::Escape,false);
            if(f==1073){
                if(!PilotCaptured||Page||LocalChart||!MarkerSet){fail(TEXT("map back"));return;}
                still(TEXT("45-Guide"));
            }
            if(f==1078)pass();
        }
    }
    return;
}
