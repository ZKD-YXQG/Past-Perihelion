// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PPShip.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerInput.h"

#include "Misc/App.h"
#include "PrismVerify.h"

// A pilot and an operator share the same viewport. Outside the seat restore
// Slate hit tests and the unconfined pointer, even if a job ended by itself.
void APrismPawn::SetPilotLook(bool captureLook){
    auto* pc=Cast<APlayerController>(GetController());
    if(!pc||PilotCaptured==captureLook)return;
    PilotCaptured=captureLook;
    FreshLook=true;
    Down={};Hover={};HoldTime=0;WasDown=false;WasHeld=true;
#if WITH_EDITOR
    if(Capture||QA||FastQA)return; // Offline image tests never move the desktop pointer.
#endif
    if(PrismVerify::Active())return;
    pc->bShowMouseCursor=!captureLook;pc->bEnableClickEvents=!captureLook;
    if(captureLook){
        FInputModeGameOnly pilot;
        pilot.SetConsumeCaptureMouseDown(false);
        pc->SetInputMode(pilot);
    }else{
        FInputModeGameAndUI panel;
        panel.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        panel.SetHideCursorDuringCapture(false);
        pc->SetInputMode(panel);
        if(CurrentPointer(Pointer))LastPointer=Pointer;
    }
}

void APrismPawn::Gimbal(float dt,bool drag,FVector2D delta,bool inspection){
    auto* pc=Cast<APlayerController>(GetController());if(!pc)return;
    auto tap=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
    const bool onboard=inspection||MeridianSeat;
    const int notch=int(tap(EKeys::MouseScrollDown))-int(tap(EKeys::MouseScrollUp));
    if(notch)DollyGoal=FMath::Clamp(DollyGoal+.104f*notch,.67f,1.47f);
    if(tap(EKeys::Home)||tap(EKeys::MiddleMouseButton)||tap(EKeys::Gamepad_RightThumbstick)){
        EyeOffset=EyeTilt=0;DollyGoal=1;ManualView=false;FreshLook=true;return;
    }
    const float mx=pc->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
    const float my=pc->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    auto response=[](float v){return FMath::Sign(v)*FMath::Max(0.f,(FMath::Abs(v)-.18f)/.82f);};
    float dx=response(mx)*dt*136.f,dy=response(my)*dt*101.f;
    if(!FreshLook&&PilotCaptured&&pc->PlayerInput){
        // SceneViewport sends screen-up as positive Y. Raw mouse samples are
        // already integrated over this frame. Never multiply them by dt.
        dx+=pc->PlayerInput->GetRawKeyValue(EKeys::MouseX)*.133f;
        dy+=pc->PlayerInput->GetRawKeyValue(EKeys::MouseY)*.113f;
    }else if(!FreshLook&&drag){
        const float h=FMath::Max(1.f,float(Screen.Y));
        dx+=float(delta.X*183./h);dy-=float(delta.Y*121./h);
    }
    FreshLook=false;
    if(FMath::Abs(dx)+FMath::Abs(dy)>.0001f){
        const float scale=onboard?.833f*FMath::Min(1.f,Dolly):1.f;
        EyeOffset=FMath::UnwindDegrees(EyeOffset+FMath::Clamp(dx,-86.f,86.f)*scale);
        if(onboard)EyeOffset=FMath::Clamp(EyeOffset,inspection?-118.f:-108.f,inspection?118.f:108.f);
        EyeTilt=FMath::Clamp(EyeTilt+FMath::Clamp(dy,-72.f,72.f)*scale,onboard?-51.f:-52.f,onboard?59.f:38.f);
        ManualView=true;
    }
}

bool APrismPawn::CurrentPointer(FVector2D& Where)const{
    auto* pc=Cast<APlayerController>(GetController());
    if(!pc)return false;
    float x=0,y=0;bool finger=false;
    pc->GetInputTouchState(ETouchIndex::Touch1,x,y,finger);
    if(!finger&&!pc->GetMousePosition(x,y))return false;
    Where=FVector2D(x,y);return true;
}
void APrismPawn::Hold(int32 op,int32 arg,int32 aux,float required,float dt){
    if(WasHeld||!op)return;
    if(required<=0||((HoldTime+=dt)>=required)){
        WasHeld=true;HoldTime=0;PressAt=Pointer;Ripple=0;
        Act(op,arg,aux);
    }
}
// Use the ratio and signed angle of the two contacts. The camera's
// interpolation still handles zoom and rotation, including on a paused map.
void APrismPawn::MapGesture(const FVector2D& span){
    const double minimum=FMath::Max(18.,.032*Screen.Y);
    const double after=span.Size(),before=PinchVector.Size();
    if(Pinching&&after>=minimum&&before>=minimum){
        const double sine=PinchVector.X*span.Y-PinchVector.Y*span.X;
        const double cosine=PinchVector.X*span.X+PinchVector.Y*span.Y;
        const double degrees=FMath::RadiansToDegrees(FMath::Atan2(sine,cosine));
        // If two fingers cross, start again without jumping half a revolution.
        if(FMath::Abs(degrees)<75.){
            // Screen Y increases downwards. Orbit the lens against the
            // twist so the ice follows the fingers on the display.
            AdjustSurvey(float(MapZoom*before/after),MapAngle-float(degrees));
        }
    }
    PinchVector=span;
    Pinching=true;
}
void APrismPawn::Handle(float dt){
    namespace U=PrismUI;
    auto* pc=Cast<APlayerController>(GetController());if(!pc)return;
    auto tap=[&](FKey key){return pc->WasInputKeyJustPressed(key);};
    auto on=[&](FKey key){return pc->IsInputKeyDown(key);};
    float tx=0,ty=0;bool touch=false;
    pc->GetInputTouchState(ETouchIndex::Touch1,tx,ty,touch);
    float tx2=0.f,ty2=0.f;bool second=false;
    pc->GetInputTouchState(ETouchIndex::Touch2,tx2,ty2,second);
    bool cursor=CurrentPointer(Pointer);
#if WITH_EDITOR
    if(TouchTest){
        touch=Finger;Pointer=FingerPoint;cursor=true;
        second=SecondFinger;tx2=float(SecondPoint.X);ty2=float(SecondPoint.Y);
    }
#endif
    const bool aboard=J.Planet.Active()?(J.Planet.Driving()||J.Planet.Stage==M11::Transfer):Surface()&&Remote>=0;
    // In orbit a left drag still commands the RCS. Hold the right button
    // for a sensor-only move. Never feed the same delta to both systems.
    const bool optical=J.IsFlight()&&on(EKeys::RightMouseButton);
    bool canLook=!Page&&!LocalChart&&(aboard||optical)&&!Handheld&&!touch&&!on(EKeys::LeftAlt)&&!on(EKeys::RightAlt);
#if WITH_EDITOR
    if(!Capture&&!QA&&!FastQA)
#endif
    canLook=canLook&&(FApp::HasFocus()||PrismVerify::Active());
    SetPilotLook(canLook);
    if(PilotCaptured)cursor=false;
    Dolly=FMath::FInterpTo(Dolly,DollyGoal,dt,11.f);
    const auto old=Hover;Hover={};
    if(cursor&&!QuietHUD)for(int32 i=Buttons.Num()-1;i>=0;--i)if(Buttons[i].Hit(Pointer)){Hover=Buttons[i];break;}
    if(old==Hover)HoverAge+=dt;
    else HoverAge=0; // Pointer movement is quiet. Press and release have separate mechanical cues.
    const bool active=touch||(!PilotCaptured&&on(EKeys::LeftMouseButton));
    const bool edge=touch?!WasTouch:!PilotCaptured&&(tap(EKeys::LeftMouseButton)||(active&&!WasDown));
    const bool key=on(EKeys::F)||on(EKeys::Enter)||on(EKeys::Gamepad_FaceButton_Bottom);
    const bool strike=tap(EKeys::F)||tap(EKeys::Enter)||tap(EKeys::Gamepad_FaceButton_Bottom);
    const bool drag=on(EKeys::RightMouseButton)||on(EKeys::MiddleMouseButton);
    const auto delta=Pointer-LastPointer;
    LastPointer=Pointer;WasTouch=touch;WasDown=active;
    ControlAxis={0,0};
    if(tap(EKeys::Escape)||tap(EKeys::Android_Back)||tap(EKeys::Gamepad_FaceButton_Right)){Back();return;}
    if(tap(EKeys::L)){Act(U::ToggleLocale);return;}
    const bool pair=touch&&second;
    if(Page==U::Works&&(pair||Pinching||DrainTouches)){
        Down={};WasHeld=true;HoldTime=0;Hover={};
        const auto span=FVector2D(tx2,ty2)-Pointer;
        if(pair&&Inhibit<=0){
            if(Pinching&&PinchVector.Size()>16&&span.Size()>16)
                WorkRange=FMath::Clamp(float(WorkRange*PinchVector.Size()/span.Size()),23.f,1060.f);
            PinchVector=span;Pinching=true;DrainTouches=false;
        }else{Pinching=false;DrainTouches=touch||second;}
        return;
    }
    if((pair&&Surface()&&!Page&&Remote<0&&!FlightCamera)||Pinching||DrainTouches){
        Down={};HoldTime=0;WasHeld=true;Hover={};HoverAge=0;ControlAxis=FVector2D::ZeroVector;
        if(pair&&Surface()&&!Page&&Remote<0&&!FlightCamera&&Inhibit<=0){
            MapGesture(FVector2D(tx2,ty2)-Pointer);
            DrainTouches=false;
        }else{
            // Lifting either finger must not dispatch a team under the other
            // one, or turn the tail end of a pinch into a one-finger pan.
            Pinching=false;
            DrainTouches=touch||second;
        }
        return;
    }
    if(Inhibit>0)return;
    if(!Page&&!J.Planet.Active()&&tap(EKeys::Tab)&&!InFilm()&&Campaign()){QuietHUD=!QuietHUD;Hover={};return;}
    if(QuietHUD&&touch&&edge){QuietHUD=false;return;}
    if(!Page&&InFilm()&&!Reading&&!MediaBad&&edge)CaptionToolsUntil=Uptime+3.f;
    if(edge&&cursor){
        Down=Hover;CursorStart=Pointer;PressAt=Pointer;Ripple=0;HoldTime=0;WasHeld=false;
        if(Down.Hold>0)Sound(TEXT("P7_Tick"),.32f);
    }
    if(strike&&KeyButton.Op&&!active){
        Down=KeyButton;HoldTime=0;WasHeld=false;
        if(Down.Hold>0)Sound(TEXT("P7_Tick"),.32f);
    }
    if(!active&&!key&&!edge&&!strike){Down={};WasHeld=false;HoldTime=0;}
    if(Down.Op&&(active||key||edge||strike)){
        if((active||edge)&&!(Down==Hover)&&Down.Op!=U::NavPad&&Down.Op!=U::Engage){
            Down={};HoldTime=0;WasHeld=true;
        }else if(Down.Op==U::NavPad)ControlAxis=FVector2D(Down.Arg,Down.Aux);
        else if(Down.Op!=U::Engage&&Down.Op!=U::ManualBurn&&Down.Op!=U::MeridianTouch){
            const bool done=WasHeld;Hold(Down.Op,Down.Arg,Down.Aux,Down.Hold,dt);
            if(!done&&WasHeld)return;
        }
    }
    auto num=[&](){
        if(tap(EKeys::One))return 0;if(tap(EKeys::Two))return 1;if(tap(EKeys::Three))return 2;
        if(tap(EKeys::Four))return 3;if(tap(EKeys::Five))return 4;if(tap(EKeys::Six))return 5;
        return -1;
    };
    int32 n=num();
    if(Page){
        if(Page==U::Works){
            const float sx=float(FMath::Max(1.,Screen.Y));
            if((active&&!Down.Op&&!WasHeld&&!edge)||drag){
                WorkAzimuth-=float(delta.X*174./sx);
                WorkElevation=FMath::Clamp(WorkElevation+float(delta.Y*136./sx),-83.f,88.f);
            }
            const float across=(on(EKeys::Right)||on(EKeys::D))-(on(EKeys::Left)||on(EKeys::A));
            const float vertical=(on(EKeys::Up)||on(EKeys::W))-(on(EKeys::Down)||on(EKeys::S));
            WorkAzimuth+=across*59.f*dt;
            WorkElevation=FMath::Clamp(WorkElevation+vertical*53.f*dt,-83.f,88.f);
            if(tap(EKeys::MouseScrollUp))AdjustWorks(1);
            if(tap(EKeys::MouseScrollDown))AdjustWorks(2);
            if(tap(EKeys::Home)||tap(EKeys::R))AdjustWorks(0);
            if(WorkMode==6&&WorkPoint>=0){
                if(tap(EKeys::H))Act(U::WorksAdjust,12);
                if(tap(EKeys::B))Act(U::WorksAdjust,13);
                if(tap(EKeys::T))Act(U::WorksAdjust,14);
            }
            if(tap(EKeys::Q))Act(U::WorksLayer,(WorkMode+6)%7);
            if(tap(EKeys::E))Act(U::WorksLayer,(WorkMode+1)%7);
            return;
        }
        if(Page==U::EndConfirm&&Coda()&&CodaAge<15.f){
            if(tap(EKeys::SpaceBar))Act(U::EndShot);
            else if(tap(EKeys::C))Act(U::ToggleCaptions);
            return;
        }
        if(Page==U::ForecastPanel){
            if(n>=0&&n<3)Act(U::TrialHeat,n);
            if(tap(EKeys::N))Back();
        }
        else if(Page==U::SwitchRoom){
            if(n>=0&&n<4)Act(U::FlipContact,n);
            if(tap(EKeys::I))Back();
            if(tap(EKeys::Q))Act(U::PickCell,(Bank+2)%3);
            if(tap(EKeys::E))Act(U::PickCell,(Bank+1)%3);
            if(tap(EKeys::SpaceBar))Act(U::RouteCell,3-BusRoute);
        }
        else if(Page==U::Crew&&n>=0&&n<3)Act(U::PickUnit,n);
        else if(Page==U::Router&&n>=0&&n<3)Act(U::TapNode,n);
        else if(Page==U::Bill&&n>=0&&n<PP7::Charters)Act(U::PickVote,n);
        else if(Page==U::Crisis&&n>=0&&n<2)Act(U::Decide,n);
        else if(Page==U::Entries){
            if(tap(EKeys::MouseScrollDown)||tap(EKeys::Down))Sheet=FMath::Min(Sheet+1,PP7::LogLength-1);
            if(tap(EKeys::MouseScrollUp)||tap(EKeys::Up))Sheet=FMath::Max(0,Sheet-1);
        }
        return;
    }
    if(InFilm()){
        if(tap(EKeys::SpaceBar))Act(U::SkipClip);
        else if(!Reading&&!MediaBad&&!NativeReel&&tap(EKeys::C))Act(U::ToggleCaptions);
        else if(Reading&&(tap(EKeys::Right)||tap(EKeys::PageDown)))Act(U::LogAdvance,1);
        else if(Reading&&(tap(EKeys::Left)||tap(EKeys::PageUp)))Act(U::LogAdvance,-1);
        return;
    }
    if(!Campaign())return;
    if(tap(EKeys::F5)&&!J.S.Finish){if(Occupied[1]){Slot=1;Open(U::Overwrite);}else StoreSlot(1);return;}
    if(tap(EKeys::F9)){if(Occupied[1])ReadSlot(1);else Open(U::Load);return;}
    if(J.Planet.Active()){MeridianInput(dt,n,active,drag,delta);return;}
    if(n>=0){
        if(J.PhaseId==PP7::Checklist&&n<3)Act(U::Inspect,n);
        if(J.PhaseId==PP7::Safing&&n<2)Act(U::SetLatch,n);
        if(InPrism())Act(U::GoPortal,n);
        if(Surface()&&n<4&&Remote<0)Act(U::Speed,1<<n);
    }
    if(Detecting()&&tap(EKeys::SpaceBar)){Act(U::SkipEcho);return;}
    if(J.PhaseId==PP7::SelfCheck&&tap(EKeys::SpaceBar)){Act(U::FastForward);return;}
    ControlAxis+=FVector2D(int(on(EKeys::D)||on(EKeys::Right))-int(on(EKeys::A)||on(EKeys::Left)),
        int(on(EKeys::W)||on(EKeys::Up))-int(on(EKeys::S)||on(EKeys::Down)));
    if(J.IsFlight()&&tap(EKeys::V))Act(U::PilotCamera);
    if(J.IsFlight()&&!Handheld&&!touch){
        Gimbal(dt,false,delta,!PilotPlan);
        if(!PilotPlan)EyeTilt=FMath::Clamp(EyeTilt,-24.f,58.f);
    }
    if(J.IsFlight()||(InPrism()&&!Page)){
        if(active&&!Down.Op)ControlAxis+=FVector2D(Pointer.X-CursorStart.X,CursorStart.Y-Pointer.Y)/FMath::Max(42.,Screen.Y*.11);
    }
    if(Surface()){
        if(Remote>=0){
            Gimbal(dt,drag,delta,true);
            if(tap(EKeys::R))DriveRig(Remote);
            if(tap(EKeys::E))LeaveRig(false);
            return;
        }
        if(tap(EKeys::E)&&Follow>=PP7::Rook){DriveRig(Follow);return;}
        if(tap(EKeys::N)){Open(U::ForecastPanel);return;}
        if(tap(EKeys::I)){Open(U::SwitchRoom);return;}
        if(tap(EKeys::B)){Open(U::Options);return;}
        if(tap(EKeys::SpaceBar)){Act(U::Speed,-1);return;}
        if(tap(EKeys::R)){Act(U::ResetMap);return;}
        if(tap(EKeys::M)){Act(U::PickPage,U::Machine);return;}
        if(tap(EKeys::Tab)){Act(U::Visibility);return;}
        if(tap(EKeys::P)){Act(U::EnterCore,-1);return;}
        if(tap(EKeys::X)){Act(U::PickPage,U::Crew);return;}
        if(tap(EKeys::C)){Act(U::PickPage,U::Bill);return;}
        if(tap(EKeys::H)){Act(U::PickPage,U::Help);return;}
        if(tap(EKeys::J)){Act(U::PickPage,U::Entries);return;}
        if(tap(EKeys::V)){Act(U::View);return;}
        if(tap(EKeys::MouseScrollUp)||tap(EKeys::Equals))Act(U::Zoom,-1);
        if(tap(EKeys::MouseScrollDown)||tap(EKeys::Hyphen))Act(U::Zoom,1);
        const float orbit=(float(on(EKeys::E))-float(on(EKeys::Q)))*dt*39.f;
        if(orbit!=0.f)AdjustSurvey(MapZoom,MapAngle+orbit);
        // At base heading the camera faces +Y. Screen right is world -X.
        // Keys move the camera. Dragging moves the ground the other way.
        FVector2D move=FVector2D(-ControlAxis.X,ControlAxis.Y).GetSafeNormal()*(dt*18600.*MapZoom);
        if(drag||(active&&!Down.Op&&!edge&&(Pointer-CursorStart).Size()>6)){
            move+=FVector2D(delta.X,delta.Y)*MapZoom*34210./FMath::Max(512.,Screen.Y);
        }
        if(!move.IsNearlyZero()){
            Follow=-1;LockToSite=false;
            Center+=move.GetRotated(MapAngle);
            Center.X=FMath::Clamp(Center.X,-30800.,30800.);Center.Y=FMath::Clamp(Center.Y,-30100.,16800.);
        }
    }
}
void APrismPawn::Activity(float dt){
    using PP7::Field;
    if(J.Planet.Active()){MeridianStep(dt);return;}
    if(J.Testing()){
        const int done=J.TestTick(dt);
        if(done>=0){
            FeedbackTime=.61f;SequenceAudio(done);Stamp();
            UE_LOG(LogTemp,Display,TEXT("RELAY_PASSED row=%d complete=%d"),done,J.Marks);
        }
        return;
    }
    if(J.PhaseId==Field){
        if(Remote>=0){DriveStep(dt);return;}
        if(StageHint==2&&!J.S.Command){StageHint=0;Open(PrismUI::Editorial);Slide=1;return;}
        Advance(dt);return;
    }
    if(!J.IsFlight()||J.Attempt)return;
    auto* pc=Cast<APlayerController>(GetController());
    const bool aid=TapAssist||Down.Op==PrismUI::Engage||
        (pc&&(pc->IsInputKeyDown(EKeys::F)||pc->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)));
    const bool boost=Down.Op==PrismUI::ManualBurn||(pc&&(pc->IsInputKeyDown(EKeys::SpaceBar)||pc->IsInputKeyDown(EKeys::LeftShift)));
    if(J.Steer(dt,float(ControlAxis.X),float(ControlAxis.Y),boost,aid)){
        Sound(TEXT("P7_Lock"),.81f);Blink=.62f;
        if(J.FlyingComplete())Go(J.Emergency()?PP7::HullFilm:PP7::SleepFilm);
        else Tell(PP_FORMAT("航向 %02d 已记录","Vector %02d recorded",J.Track),false,1.36f);
    }
}
