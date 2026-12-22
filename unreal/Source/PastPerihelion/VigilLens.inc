#if WITH_EDITOR
if(FParse::Param(FCommandLine::Get(),TEXT("FilmCheck"))){
    static double Began=FPlatformTime::Seconds();
    static int Shot=0;
    static bool Started=false,Paused=false,Resumed=false;
    static float SavedSecond=0;
    static int HoldFrames=0;
    FApp::SetVolumeMultiplier(0);
    if(!Started){
        Activate(1);Number(1);Started=true;
        return;
    }
    if(!bCut && Ready()){
        if(CinemaViewport.IsValid()){
            UE_LOG(LogTemp,Error,TEXT("FILM_FAIL world rendering still disabled"));
            FPlatformMisc::RequestExitWithStatus(false,9);return;
        }
        UE_LOG(LogTemp,Display,TEXT("FILM_CHECK_END frames=%d resumed=%d awake=%d"),Shot,int(Resumed),int(Ready()));
        FPlatformMisc::RequestExit(false);return;
    }
    if(!Resumed && bHadFrame && Elapsed>4.f){
        if(!Paused){Paused=true;SavedSecond=Elapsed;Back();return;}
        if(++HoldFrames<28)return;
        Back();Resumed=true;
        UE_LOG(LogTemp,Display,TEXT("FILM_RESUME second=%.2f"),SavedSecond);
    }
    static const float When[]={7.1f,26.f,37.f,49.28f,59.1f,73.5f,85.f,92.8f,95.f,99.24f,101.73f,105.6f,113.f,123.6f,137.f,144.5f,155.f,167.2f,176.4f};
    if(Shot<UE_ARRAY_COUNT(When)&&Elapsed>When[Shot]&&bHadFrame){
        auto Filename=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Cinema-%02d.png"),Shot));
        FScreenshotRequest::RequestScreenshot(Filename,false,false,false,FIntRect(),true);
        UE_LOG(LogTemp,Display,TEXT("FILM_STILL %d second=%.2f"),Shot++,Elapsed);
    }
    if(FPlatformTime::Seconds()-Began>217 || (bCut&&!Projection&&Elapsed>0)){
        UE_LOG(LogTemp,Error,TEXT("FILM_FAIL shot=%d time=%.3f"),Shot,Elapsed);
        FPlatformMisc::RequestExitWithStatus(false,8);return;
    }
    if(Shot==1 && bCut && Elapsed>=7.7f && FParse::Param(FCommandLine::Get(),TEXT("SkipFilm")))Ascend();
}
if(FParse::Param(FCommandLine::Get(),TEXT("WatchLens"))){
    static int Frame=0;
    static int Route=3;
    FApp::SetVolumeMultiplier(0);
    if(!Frame){
        FParse::Value(FCommandLine::Get(),TEXT("WalkRoute="),Route);
        Wake=Route==1?EWake::Female:EWake::Male;Intro=6;Menu(EPanel::None);
        auto* R=NewObject<UPPLogbook>();
        R->Hero=int(Wake);R->Crew=Route;R->Progress=7;R->Stage=3;R->Flags=1+4+8+16+64;
        R->Trail.Suit=true;R->Trail.Uplink=true;R->Trail.Cell=true;R->Trail.Shunt=2;
        R->Trail.Cache=true;R->Trail.Mast=true;R->Trail.Drive=5;
        S->Restore(R);S->Partner->Salute=0;bClearView=true;
    }
    ++Frame;
    auto Loc=[&](FVector Where,FVector Aim){
        SetActorLocation(S->GetActorLocation()+Where,false,nullptr,ETeleportType::TeleportPhysics);
        Controller->SetControlRotation((Aim-Where-FVector(0,0,59)).Rotation());
        GetCharacterMovement()->StopMovementImmediately();
    };
    auto Shot=[&](const TCHAR* Slug){
        auto Filename=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("W%d-%s.png"),Route,Slug));
        FScreenshotRequest::RequestScreenshot(Filename,false,false,false,FIntRect(),true);
    };
    auto Deck=[&](FVector PlayerAt,FVector CompanionAt,FVector LookAt){
        S->bOutside=false;Loc(S->Deck(PlayerAt),S->Deck(LookAt));
        S->Partner->Recover(S->GetActorLocation()+S->Deck(CompanionAt));
        S->Partner->Stationed=true;
    };
    if(Frame==1)Deck({1995,0,93},{2227,0,97},{2227,0,127});
    if(Frame==65)Shot(TEXT("Hello"));
    if(Frame==70){S->Partner->Salute=1.835f;}
    if(Frame==96)Shot(TEXT("Signal"));
    if(Frame==101)Deck({2174,1132,96},{2367,1821,94},{2691,2644,147});
    if(Frame==154)Shot(TEXT("Ward"));
    if(Frame==160)Deck({2687,2211,94},{3079,2444,97},{2946,2641,134});
    if(Frame==195)Shot(TEXT("Sleeper"));
    if(Frame==199){
        Deck({2550,1651,93},{1957,1916,94},{1671,1941,127});
        S->SetMission(9);
    }
    if(Frame==275)Shot(TEXT("Hold"));
    if(Frame==281){
        Deck({3158,1924,96},{3334,1662,94},{3213,1187,134});
        S->SetMission(18);S->Allocation=1;
    }
    if(Frame==316)Shot(TEXT("Nursery"));
    if(Frame==320){
        S->SetMission(13);S->bOutside=true;S->Allocation=0;
        auto H=S->Station(S->FieldSite());
        Loc(H+FVector(357,521,125),H+FVector(0,0,127));
        S->Partner->Recover(S->GetActorLocation()+H+FVector(171,179,115));S->Partner->Stationed=true;
    }
    if(Frame==361)Shot(TEXT("Well"));
    if(Frame==367){S->SetMission(14);S->Partner->Assign(true);}
    if(Frame==438)Shot(TEXT("Assist"));
    if(Frame==447){
        S->SetMission(19);S->Partner->Assign(false);
        auto H=S->Station(PPField::Uplink)+FVector(0,829,0);H.Z=S->Height(H.X,H.Y)+95;
        Loc(H,H+FVector(435,647,219));
        S->Partner->Recover(S->GetActorLocation()+H+FVector(222,266,19));
    }
    if(Frame==484)Shot(TEXT("Basin"));
    if(Frame==488){bClearView=false;}
    if(Frame==503)Shot(TEXT("HUD"));
    if(Frame==517){UE_LOG(LogTemp,Display,TEXT("WATCH_LENS_PASS"));FPlatformMisc::RequestExit(false);return;}
}
#endif
