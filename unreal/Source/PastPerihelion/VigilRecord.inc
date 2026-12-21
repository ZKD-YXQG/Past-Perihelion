// Round-trip the chapter through the real save API and map reload.
// This editor-only fixture has its own four slots and its own legacy namespace.
if(FParse::Param(FCommandLine::Get(),TEXT("VigilRecord"))){
    FApp::SetVolumeMultiplier(0);
    static int32 Pass=0;
    static TWeakObjectPtr<APPPilot> LastRecordPilot;
    if(LastRecordPilot.Get()==this)return;
    LastRecordPilot=this;
    auto Check=[&](bool Ok,const TCHAR* Meaning){
        if(!Ok){
            UE_LOG(LogTemp,Error,TEXT("VIGIL_RECORD_FAIL step=%d reason=%s"),Pass,Meaning);
            FPlatformMisc::RequestExitWithStatus(false,9);
        }
        return Ok;
    };
    auto Reload=[&](int32 Slot){
        ++Pass;
        UGameplayStatics::SetGamePaused(this,false);
        UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,FString::Printf(TEXT("PPSlot=%d"),Slot));
    };
    if(!Pass){
        auto* R=NewObject<UPPLogbook>();
        R->Schema=4;R->Hero=int32(EWake::Female);R->Crew=1;R->Progress=7;R->Stage=3;
        R->Flags=1+4+8+16+64;R->Position=S->Deck({1995,0,93});
        R->Trail.Suit=true;R->Trail.Uplink=true;R->Trail.Cell=true;R->Trail.Shunt=2;
        R->Trail.Cache=true;R->Trail.Mast=true;R->Trail.Drive=5;
        if(UGameplayStatics::DoesSaveGameExist(TEXT("VigilRecordQA_3"),0))
            UGameplayStatics::DeleteGameInSlot(TEXT("VigilRecordQA_3"),0);
        if(!Check(UGameplayStatics::SaveGameToSlot(R,TEXT("VigilLegacyQA_3"),0),TEXT("legacy fixture")))return;
        Reload(3);return;
    }
    if(!Check(Ready()&&Wake==EWake::Female&&S->Companion==1&&S->Partner&&S->Guest&&S->Guest->IsVisible(),TEXT("spawn companion")))return;
    switch(Pass){
    case 1:
        if(!Check(S->Mission==7&&S->WardLift>0.9f,TEXT("old chapter boundary")))return;
        PartnerOrder();
        if(!Check(S->Partner->Stationed&&SaveSlot(3),TEXT("wait command")))return;
        Reload(3);return;
    case 2:{
        auto* Untouched=Cast<UPPLogbook>(UGameplayStatics::LoadGameFromSlot(TEXT("VigilLegacyQA_3"),0));
        if(!Check(Untouched&&Untouched->Schema==4&&!Untouched->HasPartner&&S->Partner->Stationed,TEXT("legacy untouched and wait restored")))return;
        PartnerOrder();
        S->SetMission(9);S->MedicalPins=2;S->Partner->Assign(true);
        if(!Check(SaveSlot(2),TEXT("write pins")))return;
        Reload(2);return;
    }
    case 3:{
        if(!Check(S->Mission==9&&S->MedicalPins==2&&S->Partner->Ordered&&!S->Partner->Stationed,TEXT("valve task")))return;
        S->MedicalPins=3;S->SetMission(14);S->bOutside=true;S->FieldJob=4.25f;
        const FVector Field=S->Station(S->FieldSite());
        SetActorLocation(S->GetActorLocation()+Field+FVector(0,241,94),false,nullptr,ETeleportType::TeleportPhysics);
        S->Partner->Recover(S->GetActorLocation()+Field+FVector(130,137,100));
        if(!Check(SaveSlot(1),TEXT("write field job")))return;
        Reload(1);return;
    }
    case 4:
        if(!Check(S->Mission==14&&S->bOutside&&S->Partner->Ordered&&FMath::IsNearlyEqual(S->FieldJob,4.25f,.15f),TEXT("field progress")))return;
        S->bOutside=false;S->SetMission(19);S->Allocation=1;S->FieldJob=8;
        S->Partner->Assign(false);
        SetActorLocation(S->GetActorLocation()+S->Deck({2687,2211,94}),false,nullptr,ETeleportType::TeleportPhysics);
        S->Partner->Recover(S->GetActorLocation()+S->Deck({3079,2444,97}));
        if(!Check(SaveSlot(0),TEXT("nursery")))return;
        Reload(0);return;
    case 5:
        if(!Check(S->Mission==19&&S->Allocation==1&&!S->bOutside&&!S->Partner->Ordered,TEXT("nursery restored")))return;
        S->Allocation=2;
        if(!Check(SaveSlot(0),TEXT("beacon")))return;
        Reload(0);return;
    default:
        if(!Check(S->Mission==19&&S->Allocation==2&&!S->Partner->Stationed,TEXT("beacon restored")))return;
        UE_LOG(LogTemp,Display,TEXT("VIGIL_RECORD_PASS reloads=%d"),Pass);
        FPlatformMisc::RequestExit(false);return;
    }
}
