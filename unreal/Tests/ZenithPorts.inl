// SPDX-License-Identifier: MIT
// Six genuine field runs. Only the cruise clock between observation points
// is accelerated. Never access physical user input or any campaign slot.
if(FParse::Param(FCommandLine::Get(),TEXT("ZenithPorts"))){
    const int tick=TickCount-10;
    auto& net=J.Planet;
    auto post=[&](int op,int arg=0){
        if(net.Apply(op,arg)!=M11::Ok){
            UE_LOG(LogTemp,Error,TEXT("ZENITH_VISIT f=%d op=%d"),tick,op);
            fail(TEXT("fixture order"));
        }
    };
    if(!tick){
        BeginMeridian(true);J.BeginVoyage(12345*1440u+497u);TapAssist=false;
        for(int i=0;i<3;++i)post(M11::Listen);
        for(int i=0;i<3;++i)post(M11::Adapt,i!=1);
        post(M11::Manifest,2);post(M11::Lift);post(M11::Assist);
        for(int i=0;i<600&&net.Stage==M11::Transfer;++i)net.Update(.11f,{});
        if(!net.Driving()){fail(TEXT("bad surface"));return;}
        MeridianChanged(-1,false);
    }
    const int leg=tick/151,f=tick%151;
    if(leg>=6){
        if(net.Online()!=63||net.Stage!=M11::Globe||!net.Valid()){fail(TEXT("offline address"));return;}
        UE_LOG(LogTemp,Display,TEXT("Z12_VISITS_OK online=%d live=%d"),net.Online(),net.Population());
        pass();return;
    }
    auto snap=[&](int k,const TCHAR* tag){
        still(*FString::Printf(TEXT("%02d-%s"),leg*7+k,tag));
    };
    auto* pc=Cast<APlayerController>(GetController());
    auto axis=[&](FKey key,float movement){
        pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),key,
            movement,1.f/30,1,FPlatformTime::Cycles64()));
    };
    if(f==1&&leg){
        if(net.Stage!=M11::Globe){fail(TEXT("lost chart desk"));return;}
        MeridianCommand(M11::Focus,leg);
        MeridianCommand(M11::Field,M11::Atlas[leg].Pilot);
    }
    if(f==6){
        if(!net.Driving()||net.Site!=leg||net.Car.Frame!=M11::Atlas[leg].Pilot){
            fail(TEXT("craft"));return;
        }
        MeridianCommand(M11::Assist);
        const float gap=net.Gap();
        for(int i=0;i<840&&net.Gap()>.172f*gap+3.f;++i)net.Update(.059f,{});
    }
    if(f==19)snap(0,TEXT("Approach"));
    if(f>=21&&f<40){axis(EKeys::MouseX,leg==2?-27.f:27.f);axis(EKeys::MouseY,-5.9f);}
    if(f==44){
        if(!PilotCaptured||FMath::Abs(EyeOffset)<58.f||EyeTilt>-10.f){fail(TEXT("camera yaw or pitch"));return;}
        UE_LOG(LogTemp,Display,TEXT("Z12_VISIT site=%d model=%d yaw=%.3f elevation=%.3f"),leg,net.Car.Frame,EyeOffset,EyeTilt);
        snap(1,TEXT("View"));
    }
    if(f==46){
        ShowLocalChart(true);
        if(SheetPort!=leg||!ChartSheet||!LocalChart){fail(TEXT("wrong harbour"));return;}
    }
    if(f==54)snap(2,TEXT("Local"));
    if(f==56){
        ShowLocalChart(false);
        MeridianCommand(M11::Orders+MeridianText::Camera);
        for(int i=0;i<800&&net.InRange()!=M11::Ok;i++)net.Update(.082f,{});
        if(net.InRange()!=M11::Ok){fail(TEXT("no contact"));return;}
    }
    if(f==66)snap(3,TEXT("Receiver"));
    if(f==69)MeridianCommand(M11::Orders+MeridianText::Camera);
    if(f>=70&&f<=115&&(net.Task()==M11::Retune||net.Task()==M11::FirstMile))DriveKeys.Use=true;
    if(f==96)snap(4,TEXT("Contact"));
    if(f==116){
        if(!(net.Online()&M11::Bit(leg))){fail(TEXT("receiver offline"));return;}
        snap(5,TEXT("Synced"));
    }
    if(f==118){
        if(leg==0){MeridianCommand(M11::Listen);MeridianCommand(M11::Listen);}
        else MeridianCommand(M11::TakeMap);
        if(net.Stage==M11::Docket)MeridianCommand(M11::Vote,0);
        if(leg==0)MeridianCommand(M11::Focus,5);
    }
    if(f==139)snap(6,TEXT("Network"));
    if(f==141&&leg==0){
        int pick=net.FirstHop(net.Site);
        MeridianCommand(M11::Orders+MeridianText::PlotLink);
        if(net.Site!=pick||pick==5||!net.Requested(pick)){fail(TEXT("plot relay"));return;}
    }
    return;
}
