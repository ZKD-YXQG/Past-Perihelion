// SPDX-License-Identifier: MIT
// Let the winch clocks run in real simulation time. Ground contacts come from
// the actual eight shoe transforms, not an expected animation frame number.
if(FParse::Param(FCommandLine::Get(),TEXT("ZenithDock"))){
    const int f=TickCount-10;
    auto& net=J.Planet;
    if(f==0){BeginMeridian(true);J.BeginVoyage(12345*1440u+497u);}
    if(f<0)return;
    if(f==7||f==20||f==116)MeridianCommand(M11::Listen);
    if(f==290||f==411||f==532)MeridianCommand(M11::Adapt,f!=411);
    if(f==669)MeridianCommand(M11::Manifest,2);
    if(f==690){MeridianCommand(M11::Lift);MeridianCommand(M11::Assist);}
    if(f>=119&&f<280&&(!Fitting()||net.Build)){fail(TEXT("heave time"));return;}
    if(f==808&&net.Stage!=M11::Transfer){fail(TEXT("undock lock"));return;}
    if(f!=411&&MeridianArt&&MeridianArt->Ready&&((net.Stage==M11::Workshop&&net.Build>=2)||net.Stage==M11::Transfer||net.Driving())){
        auto& rig=*MeridianArt;
        if(net.Stage==M11::Transfer){
            const float t=net.Hop.Seconds;
            if(t>4.f&&t<16.&&(!rig.Boosters[0].Shell->IsVisible()||!rig.Boosters[1].Shell->IsVisible())){
                fail(TEXT("Repaired pair not firing"));return;
            }
            if(t>33.f&&(rig.Boosters[0].Shell->IsVisible()||rig.Boosters[1].Shell->IsVisible())){
                fail(TEXT("Stern jets fighting the approach"));return;
            }
            for(const auto& lift:rig.Downdraft){
                const auto dir=lift.Shell->GetRelativeRotation().Vector();
                if(t>41.f&&t<45.f&&(!lift.Shell->IsVisible()||dir.X<.34||dir.Z>-.88)){
                    fail(TEXT("Lift pod vector missing"));return;
                }
                if(t>50.f&&FMath::Abs(dir.Z+1.)>.001){fail(TEXT("Thrust not centred over shoes"));return;}
            }
        }
        double closest=100000.,high=-100000.;
        for(int i=0;i<8;++i){
            const auto& leg=rig.Landing[i];
            if(!leg.Shoe->IsVisible()||leg.Stroke<25.72||leg.Stroke>47.91||leg.Fold<7.||leg.Fold>80.){
                UE_LOG(LogTemp,Error,TEXT("ZENITH_JOINT f=%d i=%d stroke=%.3f fold=%.3f"),f,i,leg.Stroke,leg.Fold);
                fail(TEXT("invalid stroke"));return;
            }
            if(net.Driving()){
                const auto measured=leg.Shoe->GetComponentTransform().TransformPosition(FVector(0,0,-M11Ferry::ToeZ)*100.)*.01;
                const auto expected=M11Ferry::Footprint(i/2,(i%2)?1:-1);
                // The same two uniforms feed the actual projected paint shader.
                const FLinearColor datum=rig.Earth->K2_GetVectorParameterValue(TEXT("Berth"));
                const FLinearColor split=rig.Earth->K2_GetVectorParameterValue(TEXT("Hardpoint"));
                const double dx=FMath::Abs(FMath::Abs(measured.X-datum.R)-split.R)-split.B;
                const double dy=FMath::Abs(measured.Y-datum.G)-split.G;
                if(FVector::Dist2D(measured,expected)>.011||FMath::Abs(dx)>.011||FMath::Abs(dy)>.011||datum.B<.999f){
                    UE_LOG(LogTemp,Error,TEXT("Z12_SHORE i=%d at %.4f %.4f meant %.4f %.4f centre %.4f %.4f"),
                        i,measured.X,measured.Y,expected.X,expected.Y,datum.R,datum.G);
                    fail(TEXT("shoe off painted target"));return;
                }
                if(f==2324)UE_LOG(LogTemp,Display,TEXT("Z12_PAD i=%d x=%.3f y=%.3f err=%.5f"),i,measured.X,measured.Y,FMath::Sqrt(dx*dx+dy*dy));
            }
            if(net.Stage!=M11::Transfer||net.Hop.Height()<112){
                for(double a:{-4.61,0.,3.976})for(double b:{-4.645,0.,4.645}){
                    auto pos=leg.Shoe->GetComponentTransform().TransformPosition(FVector(a,b,-M11Ferry::ToeZ)*100.)*.01;
                    const double gap=pos.Z-M11Landscape::Contact(rig.Region,pos.X,pos.Y);
                    closest=FMath::Min(closest,gap);high=FMath::Max(high,gap);
                }
            }
        }
        const bool rest=(net.Stage==M11::Workshop&&net.Build>=2&&((net.Build==2&&!Fitting())||net.Build==3))||net.Driving();
        if(closest<-.011||(rest&&high>.012)){
            UE_LOG(LogTemp,Error,TEXT("ZENITH_FOOT f=%d low=%.5f high=%.5f"),f,closest,high);
            fail(TEXT("shoe contact"));return;
        }
        if(f%62==0||f==2324)UE_LOG(LogTemp,Display,TEXT("ZENITH_GEAR f=%d stage=%d toe=%.4f stroke=%.2f fold=%.2f"),
            f,int(net.Stage),closest,rig.Landing[0].Stroke,rig.Landing[0].Fold);
    }
    constexpr int poses[]={8,85,122,148,177,194,216,254,281,310,336,365,401,417,435,447,467,478,487,493,
            501,519,539,573,606,629,649,671,698,729,770,805,826,852,882,937,989,1036,1121,1280,1629,1903,
            1991,2046,2091,2128,2160,2212,2250,2292,2322};
    for(int i=0;i<UE_ARRAY_COUNT(poses);++i)if(f==poses[i])still(*FString::Printf(TEXT("%02d-Contact"),i));
    if(f==2325){
        if(!net.Driving()){fail(TEXT("failed to land"));return;}
        pass();
    }
    return;
}
