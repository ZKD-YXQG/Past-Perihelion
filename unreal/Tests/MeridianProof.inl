// SPDX-License-Identifier: MIT
// Deterministic visual tour in a disposable profile. Click the buttons offered by
// the previous frame. Only the long passages between readouts are advanced faster.
if(FParse::Param(FCommandLine::Get(),TEXT("MeridianProof"))){
    auto& n=J.Planet;
    const int f=TickCount-10;
    auto button=[&](int op,int arg=0,int aux=0){
        U::Button match;
        for(auto& b:Buttons)if(b.Op==op&&b.Arg==arg&&b.Aux==aux)match=b;
        if(!match.Op||!match.Hit(match.Rect.GetCenter())){
            UE_LOG(LogTemp,Error,TEXT("MERIDIAN_TARGET frame=%d action=%d arg=%d aux=%d mode=%d"),f,op,arg,aux,n.Stage);
            fail(TEXT("missing button"));return;
        }
        WasHeld=false;HoldTime=0;Hold(match.Op,match.Arg,match.Aux,match.Hold,1.75f);
    };
    auto send=[&](int op,int arg=0){button(U::MeridianAct,op,arg);};
    auto travel=[&](float seconds){
        while(n.Stage==M11::Transfer&&n.Hop.Seconds<seconds-.00005f){
            if(n.Update(FMath::Min(.125f,seconds-n.Hop.Seconds),{}))MeridianChanged(M11::Transfer,true);
        }
    };
    auto course=[&](){
        if(!n.Car.Cruise)MeridianCommand(M11::Assist);
        for(int i=0;i<1500&&n.InRange()!=M11::Ok;++i)n.Update(.1f,{});
        if(n.InRange()!=M11::Ok){fail(TEXT("missed relay"));return;}
        n.Car.Contact=.325f;
    };
    auto finish=[&](){
        DriveKeys.Use=true;
        for(int i=0;i<20&&n.Car.Contact>0;++i)MeridianStep(.1f);
        DriveKeys={};
        if(n.Car.Contact>0){fail(TEXT("connection timed out"));return;}
    };
    if(f==12)still(TEXT("00-Menu"));
    if(f==14){button(U::QuickMeridian);TapAssist=false;}
    if(f==39)still(TEXT("01-Hail"));
    if(f==42)send(M11::Listen);
    if(f==57)still(TEXT("02-Contact"));
    if(f==59)send(M11::Listen);
    if(f==78)still(TEXT("03-Tug"));
    if(f==81)send(M11::Listen);
    if(f==92){PlanetAge=5.98f;SwitchAge=5.98f;}
    if(f==107)still(TEXT("04-Refit"));
    if(f==109)send(M11::Adapt,1);
    if(f==121)SwitchAge=4.05f;
    if(f==125)still(TEXT("05-Frame"));
    if(f==127)send(M11::Adapt,0);
    if(f==129)SwitchAge=3.76f;
    if(f==148)still(TEXT("06-Pods"));
    if(f==150)send(M11::Adapt,1);
    if(f==153)SwitchAge=4.42f;
    if(f==166)send(M11::Manifest,2);
    if(f==180)still(TEXT("07-Payload"));
    if(f==185){send(M11::Lift);MeridianCommand(M11::Assist);}
    if(f==201)travel(1.36f);
    if(f==207)still(TEXT("08-Release"));
    if(f==210)travel(5.22f);
    if(f==219)still(TEXT("09-Climb"));
    if(f==221)travel(11.4f);
    if(f==230)still(TEXT("10-Gate"));
    if(f==231){
        if(!StoreSlot(2,true)||!ReadSlot(2)||!n.Hop.Auto){fail(TEXT("hop restore"));return;}
        travel(19.7f);
    }
    if(f==242)still(TEXT("11-Orbit"));
    if(f==243)button(U::MeridianControl,0);
    if(f==256)still(TEXT("12-Optical"));
    if(f==258){button(U::MeridianControl,0);travel(39.51f);}
    if(f==270)still(TEXT("13-Entry"));
    if(f==272)travel(46.8f);
    if(f==279)still(TEXT("14-Approach"));
    if(f==281)travel(50.9f);
    if(f==292)still(TEXT("15-Touchdown"));
    if(f==294)travel(54.f);
    if(f==310)still(TEXT("16-Morrow"));
    if(f==313)PlanetAge=5.41f;
    if(f==325)still(TEXT("17-Surface"));
    if(f==326){
        send(M11::Assist);
        for(int i=0;i<67;++i)n.Update(.111f,{});
    }
    if(f==343)still(TEXT("18-Car"));
    if(f==345)button(U::MeridianControl,0);
    if(f==357)still(TEXT("19-Canopy"));
    if(f==358){button(U::MeridianControl,0);course();}
    if(f>=358&&f<=374)DriveKeys.Use=true;
    if(f==373)still(TEXT("20-Bind"));
    if(f==375)finish();
    if(f==397)still(TEXT("21-Takeover"));
    if(f==399)send(M11::Listen);
    if(f==416)still(TEXT("22-Morrow"));
    if(f==418)send(M11::Listen);
    if(f==450)still(TEXT("23-Planet"));
    if(f==452)button(U::MeridianControl,1,1);
    if(f==467)still(TEXT("24-Fleet"));
    if(f==469)send(M11::Field,1);
    if(f==473){send(M11::Assist);for(int i=0;i<36;++i)n.Update(.1f,{});}
    if(f==491)still(TEXT("25-Heron"));
    if(f==495){course();finish();}
    if(f==502)still(TEXT("26-Peaks"));
    if(f==505)send(M11::Helm,2);
    if(f==521)still(TEXT("27-Petrel"));
    if(f==522){send(M11::Assist);for(int i=0;i<84;++i)n.Update(.087f,{});}
    if(f==540)still(TEXT("28-Wake"));
    if(f==545){
        float mx=n.Car.X;
        if(!StoreSlot(1,true)||!ReadSlot(1)||mx!=n.Car.X||n.Car.Frame!=2){
            fail(TEXT("maritime save"));return;
        }
    }
    if(f==552){course();finish();}
    if(f==571)still(TEXT("29-Buoy"));
    if(f==576)send(M11::TakeMap);
    if(f==588)send(M11::Focus,1);
    if(f==621)still(TEXT("30-Adjacent"));
    if(f==624)send(M11::Dispatch);
    if(f==631)send(M11::Shift);
    if(f==643)send(M11::Focus,2);
    if(f==665)send(M11::Field,2);
    if(f==684)still(TEXT("31-Brine"));
    if(f==691){course();finish();}
    if(f==697)send(M11::TakeMap);
    if(f==721)still(TEXT("32-Assembly"));
    if(f==728)send(M11::Vote,0);
    if(f==745)button(U::MeridianControl,1,2);
    if(f==762)still(TEXT("33-Labs"));
    if(f==764)send(M11::Research,0);
    if(f==772)button(U::MeridianControl,1,3);
    if(f==797)still(TEXT("34-Objectives"));
    if(f==798)send(M11::Shift);
    if(f==806)still(TEXT("35-Forecast"));
    if(f==811){send(M11::Protect);Open(U::Help);}
    if(f==822)still(TEXT("36-Guide"));
    if(f==824)Back();
    if(f==832)Open(U::Load);
    if(f==845)still(TEXT("37-Records"));
    if(f==847){Back();if(!ReadSlot(4)||!n.Reserve){fail(TEXT("separate autosave"));return;}}
    auto joinPost=[&](int dest){
        MeridianCommand(M11::Focus,dest);
        MeridianCommand(M11::Field,0);
        course();finish();
        if(!(n.Joined&M11::Bit(dest)))fail(TEXT("post offline"));
    };
    if(f==852){MeridianCommand(M11::Shift);joinPost(3);}
    if(f==869)still(TEXT("38-Gardens"));
    if(f==870)send(M11::TakeMap);
    if(f==886)joinPost(4);
    if(f==909)still(TEXT("39-Forge"));
    if(f==911)send(M11::TakeMap);
    if(f==933)still(TEXT("40-Floodgate"));
    if(f==935)send(M11::Vote,1);
    if(f==947)joinPost(5);
    if(f==968)still(TEXT("41-Vigil"));
    if(f==970)send(M11::TakeMap);
    if(f==981){send(M11::Develop);MeridianCommand(M11::Focus,0);}
    if(f==992)send(M11::Develop);
    if(f==1007)button(U::MeridianControl,1,3);
    if(f==1037)still(TEXT("42-Ready"));
    if(f==1039){
        if(!n.IsReady()){fail(TEXT("orbital signal absent"));return;}
        send(M11::Rejoin);
    }
    if(f==1060)still(TEXT("43-Yard"));
    if(f==1062)send(M11::Vote,0);
    if(f==1077)still(TEXT("44-Open"));
    if(f==1080){
        if(!n.Completed()||n.Population()!=469||n.Hop.Cleared!=7||n.Trust<40){fail(TEXT("network not live"));return;}
        Go(P::Atrium);
    }
    if(f==1110)still(TEXT("45-Home"));
    if(f==1114){button(U::QuickMeridian);if(!n.Completed()){fail(TEXT("resume"));return;}}
    if(f==1125)button(U::MeridianControl,1,4);
    if(f==1131)button(U::MeridianControl,5,0);
    if(f==1152)still(TEXT("46-Memory"));
    if(f==1154)send(M11::Route,0);
    if(f==1170)still(TEXT("47-Returns"));
    if(f==1172){
        if(n.Service(0)!=0||!ReadSlot(4)||n.Service(0)!=0){fail(TEXT("route persistence"));return;}
        MeridianCommand(M11::Teach,0);
    }
    if(f==1188)still(TEXT("48-Instructor"));
    if(f==1190){course();finish();MeridianCommand(M11::TakeMap);}
    if(f==1201)button(U::MeridianControl,1,3);
    auto fund=[&](int id){
        for(int j=0;j<17&&n.Check(M11::Commission,id)!=M11::Ok;++j)MeridianCommand(M11::Shift);
        send(M11::Commission,id);
        if(n.Running!=id)fail(TEXT("flight not funded"));
    };
    auto finishFlight=[&](){
        for(int j=0;j<11&&n.Running>=0;++j)MeridianCommand(M11::Shift);
        if(n.Running!=-1)fail(TEXT("launch stalled"));
    };
    if(f==1221)fund(0);
    if(f==1234)still(TEXT("49-Orbit"));
    if(f==1236){finishFlight();button(U::MeridianControl,7,1);}
    if(f==1247)fund(1);
    if(f==1254){finishFlight();button(U::MeridianControl,7,2);}
    if(f==1264)fund(2);
    if(f==1283)still(TEXT("50-Lantern"));
    if(f==1285)finishFlight();
    if(f==1299){if(n.Agenda!=M11::ReplyAtDawn||!StoreSlot(3,true)){fail(TEXT("queue unanswered"));return;}}
    if(f==1306)still(TEXT("51-Letter"));
    if(f==1309)send(M11::Vote,1);
    if(f==1323)still(TEXT("52-Marsh"));
    if(f==1325){if(!ReadSlot(3)||!n.Star(2)||n.Answered()){fail(TEXT("restore signal"));return;}}
    if(f==1338)send(M11::Vote,0);
    if(f==1355)still(TEXT("53-Earth"));
    if(f==1357){button(U::MeridianControl,8);if(n.Answer(M11::ReplyAtDawn)!=1){fail(TEXT("broadcast"));return;}}
    if(f==1366){MeridianCommand(M11::Field,0);}
    if(f==1381){
        if(!n.NeedsEcho()){fail(TEXT("hidden return site required"));return;}
        Act(U::MeridianControl,2);
        if(n.NeedsEcho()){fail(TEXT("no field return"));return;}
    }
    if(f==1396)still(TEXT("54-Sweep"));
    if(f==1398){course();finish();if(n.Finds!=1){fail(TEXT("field note absent"));return;}}
    if(f==1405)still(TEXT("55-Core"));
    if(f==1408)send(M11::TakeMap);
    if(f==1418)button(U::MeridianControl,1,4);
    if(f==1436)still(TEXT("56-Map"));
    if(f==1441&&n.Service(0)!=0)send(M11::Route,0);
    if(f==1450)send(M11::Monitor,0);
    if(f==1455){
        for(int j=0;j<81;++j)n.Update(.1f,{});
        if(!n.Rider||n.Car.Speed<9.f||!StoreSlot(1,true)){fail(TEXT("no live fleet"));return;}
    }
    if(f==1470)still(TEXT("57-Monitor"));
    if(f==1473)send(M11::Assist);
    if(f==1478){
        if(n.Rider||n.Car.Cruise||!ReadSlot(1)||!n.Rider){fail(TEXT("handoff restore"));return;}
    }
    if(f==1482)button(U::MeridianControl,0);
    if(f==1495)still(TEXT("58-Cabin"));
    if(f==1498){
        DriveKeys.Turn=.67f;MeridianStep(.02f);DriveKeys={};
        if(n.Rider||n.Service(0)!=0||n.Car.Speed<7){fail(TEXT("lost momentum"));return;}
        Act(U::AcceptRetire);
    }
    if(f==1527)still(TEXT("59-Menu"));
    if(f==1529)button(U::QuickMeridian,1);
    if(f==1546)still(TEXT("60-New"));
    if(f==1548)button(U::Close);
    if(f==1566)button(U::QuickMeridian,0);
    if(f==1570){
        if(n.Rider||!n.Driving()||n.Service(0)!=0||!n.Answered()){fail(TEXT("restart cancellation"));return;}
    }
    if(f==1579)send(M11::TakeMap);
    // Use the physical craft, operation buttons and the two-way link to commission all works.
    for(int job=0;job<3;++job){
        const int at=f-1600-job*273;
        const auto& pair=M11::Coasts[job];
        if(!at)send(M11::Focus,pair.First);
        if(at==10)button(U::MeridianControl,1,5);
        if(at==27)still(*FString::Printf(TEXT("%02d-Proposal"),61+job*4));
        for(int side=0;side<2;++side){
            const int moment=at-side*86;
            const int craft=side?pair.CraftB:pair.CraftA;
            const int site=side?pair.Second:pair.First;
            if(moment==31)button(U::MeridianControl,9,side);
            if(moment==46){
                if(n.Site!=site||!n.Driving()||n.Car.Frame!=craft){fail(TEXT("wrong partner"));return;}
                if(n.Task()==M11::Record){course();finish();}
                if(n.NeedsEcho())MeridianCommand(M11::Sweep);
                if(n.Task()!=M11::ReturnVisit||n.NeedsEcho()){fail(TEXT("receiver locked"));return;}
                course();finish();
                if(!(n.Finds&n.Channel(craft))){fail(TEXT("partner log"));return;}
            }
            if(moment==60)still(*FString::Printf(TEXT("%02d-Evidence"),62+job*4+side));
            if(moment==64)send(M11::TakeMap);
            if(moment==84)button(U::MeridianControl,1,5);
        }
        if(at==183){
            for(int j=0;j<10&&n.Check(M11::Pair,job)!=M11::Ok;++j)MeridianCommand(M11::Shift);
            send(M11::Pair,job);
            if(!n.JoinedWork(job)){fail(TEXT("agreement missed"));return;}
        }
        if(at==212)still(*FString::Printf(TEXT("%02d-Bypass"),64+job*4));
        if(at==218)button(U::MeridianControl,1,0);
        if(at==235)still(*FString::Printf(TEXT("%02d-Partner"),73+job));
        if(at==237)MeridianCommand(M11::Field,M11::Badger);
        if(at==241){
            MeridianCommand(M11::Recall);
            for(int turn=0;turn<26;++turn)n.Update(.1f,{1,0,0,false,false});
            EyeOffset=41;DriveLatch=4.f;
        }
        if(at==255)still(*FString::Printf(TEXT("%02d-Works"),76+job));
        if(at==260)MeridianCommand(M11::TakeMap);
    }
    if(f==2427){
        if(n.JointWorks!=7||!ReadSlot(4)||n.JointWorks!=7){fail(TEXT("agreements persistence"));return;}
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_PROOF_OK posts=6 population=%d code=%d direct=%d"),n.Population(),n.Pacts,n.JointWorks);
        pass();
    }
    return;
}
