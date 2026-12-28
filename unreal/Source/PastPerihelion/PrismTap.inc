// SPDX-License-Identifier: MIT
// Editor-only contact test. Find controls emitted by the real HUD. On the
// following frames use their pixel positions in Handle's Touch1 branch.
// No OS-level cursor or keyboard injection.
if(TouchTest){
    auto next=[&](){
        ++Check;Finger=false;TouchTimer=-.34f;
    };
    auto find=[&](int op,int arg)->int{
        for(int n=Buttons.Num()-1;n>=0;--n){
            const auto& b=Buttons[n];
            if(b.Op==op&&b.Arg==arg)return n;
        }
        return INDEX_NONE;
    };
    auto press=[&](int op,int arg=0,int span=0){
        if(Finger){
            if(span==2&&TouchTimer>.21f)FingerPoint=FVector2D(1,1);
            if(TouchTimer>FingerLength)next();
            return;
        }
        const int index=find(op,arg);
        if(index==INDEX_NONE){
            if(TouchTimer>1.5f){
                UE_LOG(LogTemp,Error,TEXT("PRISM_BUTTON missing action=%d arg=%d"),op,arg);
                fail(TEXT("missing touch control"));
            }
            return;
        }
        const auto& b=Buttons[index];
        FingerPoint=b.Rect.GetCenter();
        if(FingerPoint.X<0||FingerPoint.Y<0||FingerPoint.X>Screen.X||FingerPoint.Y>Screen.Y){
            fail(TEXT("control off screen"));return;
        }
        Finger=true;TouchTimer=0;
        FingerLength=span==1?.40f:b.Hold+.093f;
        UE_LOG(LogTemp,Display,TEXT("PRISM_TOUCH step=%d action=%d arg=%d at=%.1f,%.1f hold=%.3f"),
            Check,op,arg,FingerPoint.X,FingerPoint.Y,FingerLength);
    };
    // Use the final HUD rectangles, not just the projected site centres.
    for(const auto& marker:Buttons){
        if(marker.Op!=U::SelectSite&&marker.Op!=U::FocusAgent)continue;
        for(const auto& tool:Buttons){
            if(tool.Op!=U::Zoom&&tool.Op!=U::ResetMap&&tool.Op!=U::View)continue;
            if(marker.Rect.Intersect(tool.Rect)){fail(TEXT("map target under camera controls"));return;}
        }
    }
    TouchTimer+=dt;
    if(TouchTimer<0||Inhibit>.001f)return;
    if(TickCount>2410){fail(TEXT("touch timeout"));return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("PrismShipTouch"))){
        switch(Check){
        case 0:press(U::PickPage,U::Works);break;
        case 1:
            if(Scene!=6||Page!=U::Works||WorkMissing){fail(TEXT("open touch atlas"));return;}
            press(U::WorksLayer,3);break;
        case 2:
            if(WorkMode!=3){fail(TEXT("nozzle plate tap"));return;}
            Finger=true;FingerPoint=FVector2D(Screen.X*.42,Screen.Y*.46);++Check;break;
        case 3:
            if(Down.Op){fail(TEXT("drag start under label"));return;}
            FingerPoint.X+=.10*Screen.Y;++Check;break;
        case 4:
            if(!FMath::IsNearlyEqual(WorkAzimuth,-108.4f,.22f)){fail(TEXT("orbit drag"));return;}
            SecondFinger=true;SecondPoint=FingerPoint+FVector2D(.086*Screen.Y,0.);++Check;break;
        case 5:
            if(!Pinching){fail(TEXT("pinch in archive"));return;}
            SecondPoint=FingerPoint+FVector2D(.172*Screen.Y,0.);++Check;break;
        case 6:
            if(!FMath::IsNearlyEqual(WorkRange,289.f,.3f)){fail(TEXT("pinch scale"));return;}
            SecondFinger=false;++Check;break;
        case 7:next();break;
        case 8:press(U::WorksAdjust,0);break;
        case 9:press(U::WorksMark,1);break;
        case 10:
            if(WorkPoint!=1||WorkTarget.X!=201.){fail(TEXT("locator FP"));return;}
            press(U::Close);break;
        case 11:press(U::PickPage,U::DeckRegister);break;
        case 12:press(U::PickDeck,102);break;
        case 13:press(U::PickDeck,114);break;
        case 14:press(U::PickPage,U::Works);break;
        case 15:
            if(!Finger&&(WorkPoint!=12||WorkMode!=6||DeckIndex!=114)){fail(TEXT("open selected deck"));return;}
            press(U::WorksAdjust,8);break;
        case 16:
            if(!Finger&&(DeckIndex!=144||!WorkParts.IsValidIndex(19)||!WorkParts[19])){fail(TEXT("move down a deck"));return;}
            press(U::WorksAdjust,12);break;
        case 17:
            if(!Finger&&WorkTrace!=1){fail(TEXT("touch access"));return;}
            press(U::WorksAdjust,100);break;
        case 18:
            if(!Finger&&DeckIndex!=142){fail(TEXT("touch passage"));return;}
            press(U::WorksAdjust,13);break;
        case 19:press(U::WorksAdjust,16);break;
        case 20:
            if(!Finger&&(WorkTrace!=2||WorkAnchor!=2)){fail(TEXT("touch power outlet"));return;}
            press(U::WorksAdjust,14);break;
        case 21:
            if(!Finger&&(WorkTrace!=3||WorkAnchor)){fail(TEXT("touch ductwork"));return;}
            press(U::Close);break;
        case 22:press(U::Close);break;
        case 23:
            if(Page||Scene||!WorldOff){fail(TEXT("title after atlas"));return;}
            Go(P::Pilotage);next();break;
        case 24:press(U::PilotCamera);break;
        case 25:
            if(!PilotPlan){fail(TEXT("camera touch"));return;}
            press(U::NavPad,1,1);break;
        case 26:
            if(J.Yaw<=.02||J.Rigid.Valve[1]<=.001f){fail(TEXT("finger steer then automatic brake"));return;}
            UE_LOG(LogTemp,Display,TEXT("PRISM_SHIP_TOUCH_OK"));pass();return;
        default:fail(TEXT("touch inspection state"));return;
        }
        return;
    }
    switch(Check){
    case 0:press(U::Landing);break;
    case 1:if(Page==U::Fresh||Finger)press(U::AcceptFresh);else next();break;
    case 2:if(find(U::Boot,0)>=0)next();else press(U::FastForward);break;
    case 3:press(U::Boot);break;
    case 4:press(U::PickUnit,P::Pilot);break;
    case 5:
        if(Scene!=5||!BedTags.IsValidIndex(P::Pilot)||!BedTags[P::Pilot]||
           !BedTags[P::Pilot]->IsVisible()||Cleaner->IsVisible()){fail(TEXT("wrong pilot bay"));return;}
        press(U::Wake,P::Pilot,1);break; // release early
    case 6:
        if(s.Started||Choice!=P::Pilot||Page!=U::Crew){fail(TEXT("short hold woke pilot"));return;}
        press(U::Wake,P::Pilot,2);break; // drag away with finger down
    case 7:
        if(!Finger&&(s.Started||Warmth>.12f)){fail(TEXT("dragged off wake"));return;}
        if(Finger&&TouchTimer>.606f&&TouchTimer<.64f){
            if(Warmth<.25f){fail(TEXT("unpowered revival indicator"));return;}
            still(TEXT("00-Prime073"));
        }
        press(U::Wake,P::Pilot);break;
    case 8:
        if(Scene!=3||s.AwakeCount()!=1||s.First!=P::Pilot||s.LinaEver){fail(TEXT("crew start"));return;}
        if(Page==U::Help||Finger)press(U::Close);else next();break;
    case 9:press(U::PickPage,U::Machine);break;
    case 10:press(U::Offer);break;
    case 11:
        if(Page!=U::ChooseLina&&!Finger){fail(TEXT("review locked"));return;}
        if(find(U::AssignLina,0)!=INDEX_NONE||s.LinaEver){fail(TEXT("early consent"));return;}
        press(U::Close);break;
    case 12:press(U::Close);break;
    case 13:
        if(Page||s.Lina||s.LinaEver){fail(TEXT("failed dismissal"));return;}
        // Independent powered-rack fixture. Do not skip a consent step.
        for(int site=0;site<P::Sites;++site){s.D[site]={};s.D[site].Tier=1;}
        for(auto& a:s.A){a={};a.Awake=1;}
        s.Attuned=63;s.Stage=2;s.Seen=(1<<P::Crises)-1;s.Command=P::NoDecision;s.Clock=P::Hours*37;
        s.Metal=60;s.Charge=134;s.Returns=1;Pace=0;Selected=Follow=-1;MoveTo(0,true);
        if(!s.Valid()||s.Consent()!=P::Accepted){fail(TEXT("invalid consent fixture"));return;}
        next();break;
    case 14:press(U::PickPage,U::Machine);break;
    case 15:press(U::Offer);break;
    case 16:press(U::AssignLina,0,1);break;
    case 17:
        if(s.Lina||s.LinaEver||s.Auto||s.Charge!=134.f){fail(TEXT("consent leaked"));return;}
        press(U::Close);break;
    case 18:press(U::Close);break;
    case 19:
        if(Page||s.Lina||s.LinaEver||s.Auto||!s.Running(P::Kite)||s.Charge!=134.f){fail(TEXT("decline changed state"));return;}
        if(!StoreSlot(2,true)){fail(TEXT("off snapshot"));return;}
        next();break;
    case 20:press(U::PickPage,U::Machine);break;
    case 21:press(U::Offer);break;
    case 22:
        if(Finger&&TouchTimer>.644f&&TouchTimer<.674f)still(TEXT("01-ConsentHold"));
        press(U::AssignLina);break;
    case 23:
        if(!s.Lina||!s.LinaEver||s.Auto||s.Charge!=126.f||s.Running(P::Kite)||s.Threads()!=2){fail(TEXT("consent cost"));return;}
        press(U::Chat,2);break;
    case 24:press(U::AutoPolicy);break;
    case 25:
        if(!s.Auto||!(s.Conversed&4)||!StoreSlot(3,true)){fail(TEXT("voluntary automation"));return;}
        next();break;
    case 26:press(U::AutoPolicy);break;
    case 27:
        if(s.Auto||!s.Lina){fail(TEXT("revoke policy"));return;}
        press(U::Close);break;
    case 28:press(U::PickPage,U::Machine);break;
    case 29:press(U::LinaOff);break;
    case 30:
        if(s.Lina||s.Auto||!s.LinaEver||s.Charge!=126.f||!s.Running(P::Kite)){fail(TEXT("suspend"));return;}
        if(!ReadSlot(3)||!s.Lina||!s.Auto||s.Running(P::Kite)){fail(TEXT("reload on"));return;}
        next();break;
    case 31:
        if(!ReadSlot(2)||s.LinaEver||s.Auto||!s.Running(P::Kite)){fail(TEXT("reload off"));return;}
        next();break;
    case 32:still(TEXT("02-KeepRack"));next();break;
    case 33:press(U::PickPage,U::SwitchRoom);break;
    case 34:press(U::FlipContact,0);break;
    case 35:press(U::FlipContact,3);break;
    case 36:
        if(Contacts!=9||find(U::CloseBus,0)!=INDEX_NONE||s.Spent(0)){fail(TEXT("live incorrect output"));return;}
        still(TEXT("03-Transfer"));next();break;
    case 37:press(U::FlipContact,0);break;
    case 38:press(U::FlipContact,1);break;
    case 39:press(U::CloseBus,0,1);break;
    case 40:
        if(!Finger&&(s.Spent(0)||s.Charge!=134.f)){fail(TEXT("partial discharge"));return;}
        if(Finger&&TouchTimer>.765f&&TouchTimer<.81f)still(TEXT("04-Latch"));
        press(U::CloseBus);break;
    case 41:
        if(s.Charge!=152.f||s.Spent(0)!=1||s.LinaEver){fail(TEXT("wrong discharge"));return;}
        press(U::PickCell,1);break;
    case 42:press(U::RouteCell,2);break;
    case 43:press(U::FlipContact,2);break;
    case 44:press(U::FlipContact,0);break;
    case 45:press(U::CloseBus,1);break;
    case 46:
        if(s.Temp!=16.f||s.Spent(1)!=2||s.Spent(2)!=0||s.LinaEver){fail(TEXT("heating"));return;}
        press(U::Close);break;
    case 47:
        if(!ReadSlot(0)||s.Spent(0)!=1||s.Spent(1)!=2||s.Spent(2)!=0||s.LinaEver||Scene!=3){
            fail(TEXT("reserve reload"));return;
        }
        next();break;
    case 48:press(U::PickPage,U::ForecastPanel);break;
    case 49:press(U::TrialHeat,2);break;
    case 50:
        if(!Finger&&(s.Heater!=1||TestHeat!=2||s.Clock!=222||s.Charge!=152.f)){fail(TEXT("forecast changed reality"));return;}
        press(U::AdoptHeat,2);break;
    case 51:
        if(Page||s.Clock!=222||s.Heater!=2||s.LinaEver){fail(TEXT("apply forecast"));return;}
        Act(U::ResetMap);Finger=true;SecondFinger=true;
        FingerPoint=Screen*.46;SecondPoint=FingerPoint+FVector2D(100,0);
        ++Check;break;
    case 52:
        if(!Pinching||Page||s.Clock!=222){fail(TEXT("pinch start"));return;}
        SecondPoint=FingerPoint+FVector2D(173.20508075,100.);
        ++Check;break;
    case 53:
        if(!FMath::IsNearlyEqual(MapZoom,.5f,.003f)||!FMath::IsNearlyEqual(MapAngle,-30.f,.03f)){
            fail(TEXT("tablet pinch or yaw"));return;
        }
        SecondFinger=false;FingerPoint=FVector2D(76,76);++Check;break;
    case 54:
        if(!DrainTouches||Pinching||Down.Op||!Center.Equals(FVector2D(0,-8200),.1)){
            fail(TEXT("stray pan after pinch"));return;
        }
        Finger=false;++Check;break;
    case 55:
        if(DrainTouches||Pinching||Page||s.Clock!=222||s.Charge!=152.f){
            fail(TEXT("gesture changed simulation"));return;
        }
        Act(U::ResetMap);next();break;
    case 56:
        Act(U::SelectSite,P::Switchyard);next();break;
    case 57:
        if(TouchTimer<.5f)return;
        if(Selected!=P::Switchyard||StationFold||find(U::Zoom,-1)==INDEX_NONE||
            find(U::SelectSite,P::Switchyard)==INDEX_NONE){fail(TEXT("missing map controls"));return;}
        still(TEXT("05-StationLabels"));next();break;
    case 58:press(U::Zoom,-1);break;
    case 59:
        if(!FMath::IsNearlyEqual(MapZoom,.71f*.787f,.001f)||Selected!=P::Switchyard||Page||s.Clock!=222||s.Charge!=152.f){
            fail(TEXT("zoom changed dispatch"));return;
        }
        next();break;
    case 60:
        if(!LockToSite){fail(TEXT("dropped site after button zoom"));return;}
        Finger=true;SecondFinger=true;FingerPoint=Screen*.4;
        SecondPoint=FingerPoint+FVector2D(Screen.Y*.082,0.);
        ++Check;break;
    case 61:
        if(!Pinching){fail(TEXT("selected gesture start"));return;}
        SecondPoint=FingerPoint+FVector2D(.644*Screen.Y,0.).GetRotated(-17.);
        ++Check;break;
    case 62:
        if(!FMath::IsNearlyEqual(MapZoom,.089f,.0004f)||!FMath::IsNearlyEqual(MapAngle,17.f,.05f)){
            fail(TEXT("focused pinch"));return;
        }
        SecondFinger=false;++Check;break;
    case 63:next();break;
    case 64:{
        if(TouchTimer<.66f)return;
        const int mark=find(U::SelectSite,P::Switchyard);
        if(mark==INDEX_NONE||Selected!=P::Switchyard||!LockToSite||
           !CameraCenter.Equals(FrameSite(CamZoom,CamAngle),5.0)){
            fail(TEXT("selected site outside close camera"));return;
        }
        const FVector2D at=Buttons[mark].Rect.GetCenter();
        if(at.X<.19*Screen.X||at.X>.62*Screen.X||at.Y<.19*Screen.Y||at.Y>.75*Screen.Y){
            fail(TEXT("site behind overlay"));return;
        }
        still(TEXT("06-Anchored"));next();break;}
    case 65:
        FingerPoint=FVector2D(Screen.X*.557,Screen.Y*.69);Finger=true;++Check;break;
    case 66:
        if(Down.Op){fail(TEXT("need open ice for drag"));return;}
        FingerPoint.X+=.064*Screen.X;++Check;break;
    case 67:{
        if(LockToSite){fail(TEXT("free pan locked"));return;}
        const auto before=Center;
        const auto pan=(before-FrameSite(MapZoom,MapAngle)).GetRotated(-MapAngle);
        if(pan.X<1.0||FMath::Abs(pan.Y)>1.0){fail(TEXT("drag direction"));return;}
        Act(U::Zoom,1);
        if(!Center.Equals(before,.1)){fail(TEXT("detached camera snapped back"));return;}
        next();break;}
    case 68:
        if(DrainTouches||Pinching||Page||s.Clock!=222||s.Charge!=152.f){
            fail(TEXT("focus changes orders"));return;
        }
        pass();break;
    default:fail(TEXT("invalid contact stage"));break;
    }
    return;
}
