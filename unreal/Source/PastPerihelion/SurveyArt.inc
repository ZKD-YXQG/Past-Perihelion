#if WITH_EDITOR
if(FParse::Param(FCommandLine::Get(),TEXT("SurveyArt"))){
    // Local inspection cameras, never included in a shipping binary.
    struct FView {const TCHAR* Tag;FVector P; FVector Aim; float Fov;};
    static int Index=0,Frame=0;
    const auto Deck=[](FVector P){return APPShip::Deck(P);};
    const FView Views[]={
        {TEXT("Ark"),{19620,-34210,5250},{-2380,3240,1940},64},
        {TEXT("FromIce"),{1520,-7410,256},{523,-213,1220},80},
        {TEXT("Breach"),{1120,-2380,162},{1170,-397,474},66},
        {TEXT("Wake"),Deck({-533,-56,166}),Deck({-38,-220,120}),89},
        {TEXT("Shield"),Deck({1140,94,151}),Deck({1110,-390,125}),82},
        {TEXT("Edge"),Deck({1231,-236,144}),{1130,-2280,122},91},
        {TEXT("Ice"),{3211,-6930,440},{5950,-15000,1360},75},
        {TEXT("Tail"),{-26400,-17800,3350},{-16500,2440,4010},70},
        {TEXT("Front"),{-9260,-12430,527},{-1040,7340,2250},69},
        {TEXT("Beacon"),APPShip::Station(1)+FVector(350,-717,202),APPShip::Station(1)+FVector(0,0,140),75},
        {TEXT("Shelter"),APPShip::Station(3)+FVector(257,-879,175),APPShip::Station(3)+FVector(0,0,156),71},
        {TEXT("Substation"),APPShip::Station(2)+FVector(-455,-389,202),APPShip::Station(2)+FVector(0,0,120),68},
        {TEXT("Pack"),Deck({715,32,152}),Deck({635,245,118}),71},
        {TEXT("Spire"),APPShip::Station(5)+FVector(978,-1632,325),APPShip::Station(5)+FVector(115,0,484),73},
        {TEXT("Lift"),Deck({765,198,140}),Deck({804,1331,130}),85},
        {TEXT("Pump"),Deck({802,1194,159}),Deck({802,2311,174}),80},
        {TEXT("Valve"),Deck({948,1804,162}),Deck({-902,1826,169}),76},
        {TEXT("Drive"),Deck({-949,1833,154}),Deck({-2321,2060,139}),81},
        {TEXT("Relay"),APPShip::Station(0)+FVector(505,-1010,236),APPShip::Station(0)+FVector(0,0,214),71}
    };
    if(Index>=UE_ARRAY_COUNT(Views)){FPlatformMisc::RequestExit(false);return;}
    if(Index==0 && !Frame){
        Wake=EWake::Male;Intro=6;Menu(EPanel::None);bClearView=true;
        Camera->bUsePawnControlRotation=false;Camera->SetAbsolute(true,true,false);
        FApp::SetVolumeMultiplier(0);
    }
    if(Index==5&&Frame==0){S->Jam=2;S->Seal.Clear();S->bAirlock=true;}
    if(Index==8)S->Tempest=.53f;
    if(Index==14 && !Frame){S->Trail.Drive=1;S->RestoreDrive();}
    const auto& V=Views[Index];
    Camera->SetWorldLocationAndRotation(S->GetActorLocation()+V.P,(V.Aim-V.P).Rotation());Camera->SetFieldOfView(V.Fov);
    S->Weather(V.P,Delta);
    if(++Frame>=(Index==0||Index==5||Index==8?55:16)){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Art-"))+V.Tag+TEXT(".png"))),false,false,false,FIntRect(),true);
        Frame=0;++Index;
    }
    return;
}
#endif
