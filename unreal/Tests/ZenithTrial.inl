// Same viewport and audio path as the full coastal take. Start immediately
// after the opening, perform the three tests and command an off-axis burn.
auto* pilot=Cast<APlayerController>(GetController());
auto key=[&](FKey code,bool on){
    pilot->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
        code,on?IE_Pressed:IE_Released,on?1.f:0.f,false,FPlatformTime::Cycles64()));
};
auto motion=[&](FKey code,float amount){
    pilot->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
        code,amount,1.f/60,1,FPlatformTime::Cycles64()));
};
if(f==549)Act(U::Inspect,0);
if(f==1005)Act(U::Inspect,1);
if(f==1608)Act(U::Inspect,2);
if(f==2128)Act(U::Depart);
if(f==2160&&(J.PhaseId!=P::Pilotage||J.Marks!=7)){fail(TEXT("missing inspection"));return;}
if(f==2204)key(EKeys::RightMouseButton,true);
if(f>2210&&f<2314){
    const float arc=FMath::Sin((f-2210)*UE_PI/104.f);
    motion(EKeys::MouseX,3.461f*arc);motion(EKeys::MouseY,.69f*arc);
}
if(f==2317){
    UE_LOG(LogTemp,Display,TEXT("Z12_FLIGHT_SENSOR yaw=%.2f pitch=%.2f rcs=%.4f %.4f"),EyeOffset,EyeTilt,J.Yaw,J.Pitch);
    if(!PilotCaptured||EyeOffset<20.f||EyeTilt<2.47f||FMath::Abs(J.Yaw)+FMath::Abs(J.Pitch)>.002f){
        fail(TEXT("looking fired a thruster"));return;
    }
    key(EKeys::RightMouseButton,false);
}
if(f>2323&&f<2420)ControlAxis.X=.86;
if(f==2440)key(EKeys::MiddleMouseButton,true);
if(f==2441)key(EKeys::MiddleMouseButton,false);
if(f==2476){if(PilotCaptured||ManualView||EyeOffset!=0||FMath::Abs(J.Yaw)<.18f){fail(TEXT("gimbal centre"));return;}Act(U::PilotCamera);}
if(f==2523)key(EKeys::RightMouseButton,true);
if(f>2529&&f<2671){
    const float arc=FMath::Sin((f-2529)*UE_PI/142.f);
    motion(EKeys::MouseX,-1.987f*arc);motion(EKeys::MouseY,.91f*arc);
}
if(f==2680){if(!PilotPlan||EyeOffset> -17.f){fail(TEXT("aft optics"));return;}key(EKeys::RightMouseButton,false);}
if(f==2694)key(EKeys::MouseScrollUp,true);
if(f==2695)key(EKeys::MouseScrollUp,false);
if(f>=2718&&f<3025)Down.Op=U::ManualBurn;
if(f==2940){
    UE_LOG(LogTemp,Display,TEXT("Z12_TRIAL yaw=%.2f power=%.3f duty=%.2f"),J.Yaw,J.Throttle,J.AvailableThrust());
    if(!J.IsFlight()||J.Throttle<.89f||Dolly>.97f){fail(TEXT("burn"));return;}
}
if(f==3082)Act(U::PilotCamera);
if(!sample)still(*FString::Printf(TEXT("M%05d"),f));
else for(int k:{10,116,321,509,660,827,968,1063,1171,1251,1368,1481,1633,1741,1923,2051,2168,2232,2296,2405,
                2473,2494,2588,2669,2710,2813,2944,3004,3041,3090,3134,3226,3295})
    if(f==k)still(*FString::Printf(TEXT("M%05d"),k));
return;
