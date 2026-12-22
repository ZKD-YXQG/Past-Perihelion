// Headless, game-owned save namespace. Reopen the actual map between operations.
if(FParse::Param(FCommandLine::Get(),TEXT("BenchRecord"))){
    static int Test=0;
    static TWeakObjectPtr<APPPilot> Last;
    if(Last.Get()==this)return;
    Last=this;
    auto Check=[&](bool Pass,const TCHAR* Label){
        if(!Pass){
            UE_LOG(LogTemp,Error,TEXT("PP_BENCH_FAIL step=%d %s"),Test,Label);
            FPlatformMisc::RequestExitWithStatus(false,11);
        }
        return Pass;
    };
    auto Again=[&](){
        ++Test;
        UGameplayStatics::SetGamePaused(this,false);
        UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,TEXT("PPSlot=3"));
    };
    auto& T=S->Trail;
    if(!Test){
        Wake=EWake::Female;Intro=6;Menu(EPanel::None);
        SetActorLocation(S->Aboard(-40,-118,94),false,nullptr,ETeleportType::TeleportPhysics);
        T.Aux=2;T.Links=PPCold::Heater;
        S->BeginUse(1);S->UpdateUse(1,2);
        if(!Check(S->Stage()==ERepairStage::Dark&&SaveSlot(3),TEXT("isolated, overload and save")))return;
        Again();return;
    }
    if(!Check(Ready() && Wake==EWake::Female && !S->Companion && !S->bMainPower,TEXT("remote crew asleep")))return;
    if(Test==1){
        if(!Check(S->Stage()==ERepairStage::Dark && T.Aux==2 && T.Links==2,TEXT("bad circuit preserved")))return;
        Inspect(1);BenchStep(.57f);Number(4);BenchStep(1.17f);
        if(!Check(CanAdjust() && !Feedback.IsEmpty() && T.Aux==2,TEXT("failed breaker")))return;
        Number(2);BenchStep(1.2f);Number(1);BenchStep(1.2f);Back();BenchStep(.8f);
        if(!Check(!HasMenu() && T.Links==1 && SaveSlot(3),TEXT("disconnect, one cable only")))return;
        Again();return;
    }
    if(Test==2){
        if(!Check(T.Links==1 && T.Aux==2,TEXT("one cable restored")))return;
        Inspect(1);BenchStep(.57f);Number(3);BenchStep(1.2f);Number(4);BenchStep(1.f);BenchStep(.6f);
        S->BeginUse(2);S->UpdateUse(2,2.f);
        if(!Check(!HasMenu() && T.Links==5 && T.Aux==3 && S->Stage()==ERepairStage::Powered,TEXT("power, door locked")))return;
        SetActorLocation(S->Aboard(207,164,94),false,nullptr,ETeleportType::TeleportPhysics);
        Inspect(2);BenchStep(.57f);Number(1);BenchStep(.78f);Back();BenchStep(.52f);
        if(!Check(T.Pressure==93 && SaveSlot(3),TEXT("partially pressurised")))return;
        Again();return;
    }
    if(Test==3){
        if(!Check(T.Pressure==93 && S->Stage()==ERepairStage::Powered,TEXT("pressure restored")))return;
        Inspect(2);BenchStep(.57f);Number(1);BenchStep(.8f);Number(2);BenchStep(.8f);Number(3);BenchStep(.8f);BenchStep(.6f);
        if(!Check(T.Pressure==96 && S->Stage()==ERepairStage::HatchOpen && SaveSlot(3),TEXT("equalised")))return;
        Again();return;
    }
    if(Test==4){
        if(!Check(S->Stage()==ERepairStage::HatchOpen && T.Aux==3 && T.Pressure==96,TEXT("door restored")))return;
        auto* Legacy=NewObject<UPPLogbook>();
        Legacy->Schema=5;Legacy->Hero=2;Legacy->Stage=3;Legacy->Flags=1+2+4+16+64;
        Legacy->Trail.Suit=true;Legacy->Trail.Uplink=true;Legacy->Trail.Cell=true;
        Legacy->Position=S->Station(PPField::Transformer)+FVector(293,0,96);
        if(!Check(UGameplayStatics::SaveGameToSlot(Legacy,TEXT("PPColdQA_3"),0),TEXT("v5 fixture")))return;
        Again();return;
    }
    if(Test==5){
        if(!Check(S->Stage()==ERepairStage::Safe && T.Carrier==4 && T.Links==5 && T.Pressure==96 &&
            S->Landmark()==PPField::Refuge,TEXT("no lost progress from 004")))return;
        T.Cell=false;T.Carrier=2;SetActorLocation(S->GetActorLocation()+S->AtTube({0,324,96}),false,nullptr,ETeleportType::TeleportPhysics);
        if(!Check(SaveSlot(3),TEXT("two survey samples")))return;
        Again();return;
    }
    if(!Check(S->Stage()==ERepairStage::Safe && T.Carrier==2 && S->LiftTravel==0 &&
        S->Landmark()==PPField::Salvage && !S->FrostLock.Cells.IsEmpty(),TEXT("salvage progress")))return;
    UE_LOG(LogTemp,Display,TEXT("PP_BENCH_PASS reloads=%d"),Test);
    FPlatformMisc::RequestExit(false);return;
}
