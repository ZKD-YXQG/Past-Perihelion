#if WITH_EDITOR
#include "UnrealClient.h"
#include "Misc/App.h"
#endif
#include "PPShip.h"
#include "PrismPawn.h"
#include "RiftMap.h"
#include "VigilCrew.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Parse.h"
#if WITH_EDITOR
#include "AudioMixerBlueprintLibrary.h"
#endif
#include "Components/AudioComponent.h"

APPGameMode::APPGameMode(){
    DefaultPawnClass=APPPilot::StaticClass(); HUDClass=APPHud::StaticClass();
    bStartPlayersAsSpectators=false;
}
void APPGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage){
    Super::InitGame(MapName,Options,ErrorMessage);
    bool Archive=UGameplayStatics::HasOption(Options,TEXT("Helmet"))||UGameplayStatics::HasOption(Options,TEXT("PPSlot"))||FParse::Param(FCommandLine::Get(),TEXT("PPLegacy"));
#if WITH_EDITOR
    for(const TCHAR* QAName:{TEXT("EquatorCheck"),TEXT("FilmCheck"),TEXT("SignalCheck"),TEXT("TraverseCheck"),
        TEXT("RecordDescent"),TEXT("ShortFlight"),TEXT("WatchLens"),TEXT("VigilRecord"),TEXT("BenchRecord"),TEXT("AcousticCheck")})
        Archive|=FParse::Param(FCommandLine::Get(),QAName);
#endif
    DefaultPawnClass=Archive?APPPilot::StaticClass():APrismPawn::StaticClass();
    HUDClass=Archive?APPHud::StaticClass():APrismHUD::StaticClass();
    FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Origin(0,0,10000);
    Ship=GetWorld()->SpawnActor<APPShip>(APPShip::StaticClass(),Origin,FRotator::ZeroRotator,P);
    // InitGame runs before BeginPlay. The terrain and wreck are common,
    // while the original walkable compartments belong to the helmet record.
    if(Ship)Ship->bSurveyOnly=!Archive;
    Dock=GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),Origin+APPShip::Deck(FVector(-515,-35,110)),FRotator(-4,19,0),P);
}
AActor* APPGameMode::ChoosePlayerStart_Implementation(AController* Player){
    return Dock?Dock.Get():Super::ChoosePlayerStart_Implementation(Player);
}
APPPilot::APPPilot(){
    PrimaryActorTick.bCanEverTick=true;
#if WITH_EDITOR
    PrimaryActorTick.bTickEvenWhenPaused=FParse::Param(FCommandLine::Get(),TEXT("EquatorCheck"))||FParse::Param(FCommandLine::Get(),TEXT("FilmCheck"))||FParse::Param(FCommandLine::Get(),TEXT("SignalCheck"))||FParse::Param(FCommandLine::Get(),TEXT("TraverseCheck"));
#endif
    // Third-person booms leave from inside the operator's capsule on deployment.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    GetCapsuleComponent()->InitCapsuleSize(32.f,86.f); BaseEyeHeight=66.f;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("HelmetCamera"));Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));Camera->bUsePawnControlRotation=true;Camera->SetFieldOfView(86);
    bUseControllerRotationYaw=true;bUseControllerRotationPitch=false;
    auto* Movement=GetCharacterMovement();Movement->bOrientRotationToMovement=false;Movement->MaxWalkSpeed=315;Movement->MaxStepHeight=33;
}
void APPPilot::SetupPlayerInputComponent(UInputComponent* Input){
    Super::SetupPlayerInputComponent(Input);
    auto Key=[&](FKey K,void(APPPilot::*Fn)()){Input->BindKey(K,IE_Pressed,this,Fn).bExecuteWhenPaused=true;};
    Key(EKeys::L,&APPPilot::Language);
    Key(EKeys::Escape,&APPPilot::Back);Key(EKeys::Android_Back,&APPPilot::Back);
    Key(EKeys::Up,&APPPilot::Up);Key(EKeys::Down,&APPPilot::Down);
    Key(EKeys::Left,&APPPilot::LeftKey);Key(EKeys::Right,&APPPilot::RightKey);
    Key(EKeys::Enter,&APPPilot::Enter);Key(EKeys::LeftMouseButton,&APPPilot::Click);
    Input->BindTouch(IE_Pressed,this,&APPPilot::Tap).bExecuteWhenPaused=true;
    Input->BindKey(EKeys::SpaceBar,IE_Pressed,this,&APPPilot::Ascend);
    Input->BindKey(EKeys::C,IE_Pressed,this,&APPPilot::Descend);
    Input->BindKey(EKeys::E,IE_Pressed,this,&APPPilot::DeployDrone);
    Input->BindKey(EKeys::Q,IE_Pressed,this,&APPPilot::Tool);
    Input->BindKey(EKeys::Tab,IE_Pressed,this,&APPPilot::ToggleView);

    Key(EKeys::One,&APPPilot::WakeMale);Key(EKeys::Two,&APPPilot::WakeFemale);
    Key(EKeys::Three,&APPPilot::ThirdKey);Key(EKeys::Four,&APPPilot::FourthKey);Key(EKeys::Five,&APPPilot::FifthKey);
    Key(EKeys::M,&APPPilot::Chart);Key(EKeys::T,&APPPilot::PartnerOrder);
    Input->BindKey(EKeys::LeftShift,IE_Pressed,this,&APPPilot::Run);
    Input->BindKey(EKeys::LeftShift,IE_Released,this,&APPPilot::Walk).bExecuteWhenPaused=true;
    Input->BindAxis(TEXT("MoveForward"),this,&APPPilot::Forward);Input->BindAxis(TEXT("MoveRight"),this,&APPPilot::Strafe);
    Input->BindAxis(TEXT("Turn"),this,&APPPilot::Turn);Input->BindAxis(TEXT("Look"),this,&APPPilot::Look);
    Input->BindAction(TEXT("Use"),IE_Pressed,this,&APPPilot::PressUse).bExecuteWhenPaused=true;
    Input->BindAction(TEXT("Use"),IE_Released,this,&APPPilot::ReleaseUse);
    Input->BindAction(TEXT("RestartSlice"),IE_Pressed,this,&APPPilot::Replay);
}
void APPPilot::Forward(float V){
    if(HasMenu()||!Ready()||Selecting()||!Controller||V==0)return;
    if(!Rover)AddMovementInput(GetActorForwardVector(),V);
    else if(bDrone)Rover->AddMovementInput(GetActorForwardVector(),V,true);
    else DrivePower=V;
}
void APPPilot::Strafe(float V){
    if(HasMenu()||!Ready()||Selecting()||!Controller||V==0)return;
    if(!Rover)AddMovementInput(GetActorRightVector(),V);
    else if(bDrone)Rover->AddMovementInput(GetActorRightVector(),V,true);
    else DriveTurn=V;
}
void APPPilot::Turn(float V){
    if(HasMenu()||!Ready()||Selecting()||!V)return;
    if(Rover&&!bDrone){GimbalTime=1.1f;GimbalYaw=FMath::UnwindDegrees(GimbalYaw+V*1.9f);}
    else AddControllerYawInput(V*1.45f);
}
void APPPilot::Look(float V){
    if(HasMenu()||!Ready()||Selecting()||!V)return;
    if(Rover&&!bDrone)GimbalPitch=FMath::Clamp(GimbalPitch-1.65f*V,-63.f,14.f);
    else AddControllerPitchInput(V*1.45f);
}
APPShip* APPPilot::Ship() const{
    const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<APPGameMode>():nullptr;return Mode?Mode->Ship.Get():nullptr;
}
int32 APPPilot::AimTarget() const{
    auto* S=Ship();return S && Camera && Controller?S->Target(Camera->GetComponentLocation(),Controller->GetControlRotation().Vector()):0;
}

bool APPPilot::Selecting()const{
    auto* S=Ship();return S && S->bMainPower && !S->Companion;
}
int32 APPPilot::Candidate(int32 Choice)const{
    return Choice==2?3:Wake==EWake::Female?1:2;
}
void APPPilot::Number(int32 Choice){
    if(Panel==EPanel::Service){BenchKey(Choice);return;}
    if(Panel==EPanel::Switchboard&&Choice<=2){WardButton(104+Choice);return;}
    if(Panel==EPanel::Pulse&&Choice==1){WardButton(102);return;}
    if(Panel==EPanel::Tuner&&Choice<=3){Activate(49+Choice);return;}
    if(Panel==EPanel::Grid&&Choice<=5){Activate(54+Choice);return;}
    if(Panel==EPanel::Shelter&&Choice<=2){Activate(60+Choice);return;}
    if(Choice>2)return;
    if(HasMenu())return;
    if(Selecting()){ReleaseUse();Cue(TEXT("Tap"));Pick=Choice;return;}
    if(Wake==EWake::Waiting)Choose(Choice==1?EWake::Male:EWake::Female);
}
void APPPilot::WakeMale(){Number(1);}
void APPPilot::WakeFemale(){Number(2);}
void APPPilot::Choose(EWake Who){
    if(!Controller||!Ship()||Wake!=EWake::Waiting)return;
    Cursor(false);Wake=Who;bCut=true;Elapsed=0;
    if(!StartFilm())StartSimulation();
    SetActorLocation(Ship()->Aboard(-515,Who==EWake::Female?65:-65,96),false,nullptr,ETeleportType::TeleportPhysics);

    if(auto* PC=Cast<APlayerController>(Controller);PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,.65f,FLinearColor::Black,false,false);
}
int32 APPPilot::Action()const{
    auto* S=Ship();
    if(!S||!Ready()||HasMenu())return 0;
    if(S->Mission>=7){
        if(int Id=WatchPrompt())return Id;
        return !Rover && S->bOutside && RecordNear()>=0?22:0;
    }
    FVector Local=ViewPosition()-S->GetActorLocation();
    if(S->bOutside){
        const auto& Trail=S->Trail;
        const bool Person=!Rover;
        if(Person && !Trail.Uplink && PPField::Distance(PPField::Uplink,Local)<331)return 17;
        if(S->bSurveyed && Trail.Carrier<4){
            if(const int Id=SalvageAction())return Id;
        }
        if(Person && Trail.Uplink && S->bSurveyed && Trail.Carrier==4 && !Trail.Cell && PPField::Distance(PPField::Transformer,Local)<316)return 18;
        if(Person && Trail.Cell && !Trail.Shunt && PPField::Distance(PPField::Refuge,Local)<277)return 19;
        if(S->Mission==3 && !Trail.Mast && Stable() && SurveyLock>=1.4f)return 20;
        if(Person && S->Mission==3 && Trail.Mast && !Trail.Cache && PPField::Distance(PPField::Cache,Local)<313)return 21;
        if(Person && RecordNear()>=0)return 22;
        if(Trail.Uplink && !S->bSurveyed && FVector::Dist2D(Local,S->Beacon())<345){
            if(!S->bDecoded)return (Wake==EWake::Male ? (Rover!=nullptr && !bDrone) : bScanning)?7:0;
            return Rover?0:4;
        }
        if(S->Mission==1||S->Mission==2){
            const double Alt=Local.Z-APPShip::Height(Local.X,Local.Y);
            const bool ToolOk=S->Companion==3?(bDrone && (S->Mission==1?Alt>=1199.:Alt<=601.)):
                S->Companion==2?bScanning:(Rover!=nullptr && !bDrone);
            if(ToolOk && FVector::Dist2D(Local,S->Site(S->Mission))<(bDrone?590:276))return 8;
        }
        return 0;
    }
    Local=S->ToDeck(Local);
    if(S->Trail.Drive && !S->bMainPower){
        const int Step=S->Trail.Drive;
        auto Beside=[&](double X,double Y,double Radius){return FVector::Dist2D(Local,FVector(X,Y,0))<Radius;};
        if(Step==1 && !Rover && Beside(783,2187,240))return 23;
        if(Step==2 && Rover && Beside(-812,1825,256) && Local.X>-829)return 24;
        if(Step==3 && Rover && Local.X<-955 && Beside(-1344,2089,230))return 25;
        if(Step==4 && !Rover && Beside(-2602,1810,239))return 26;
        if(Step==5 && !Rover && Beside(965,220,232))return 27;
        return 0;
    }
    if(Rover)return 0;
    if(S->Mission==3 && S->Trail.Cache && FVector::Dist2D(Local,FVector(965,220,0))<225)return 9;
    if(S->Mission==4 && FVector::Dist2D(Local,FVector(1230,152,0))<193)return 10;
    if(S->Mission==5 && Local.X>1420 && FVector::Dist2D(Local,FVector(1770,81,0))<215)return 11;
    if(S->Mission==6 && Local.X>1980 && Local.X<2340 && FMath::Abs(Local.Y)<120)return 12;

    if(Selecting())return Pick?6:0;
    if(S->Stage()==ERepairStage::Dark){
        if(S->Trail.Aux==1){
            return Local.Y>38 && Local.Y<293 && Local.X<-389 && FVector::Dist2D(Local,{-526,264,120})<206?40:0;
        }
        return AimTarget()==1?1:0;
    }
    if(S->Stage()==ERepairStage::Powered)return AimTarget()==2?2:0;
    if(S->Stage()!=ERepairStage::Safe)return 0;
    if(!S->Trail.Suit)return FVector::Dist2D(Local,FVector(621,277,70))<211?16:0;
    if(!S->bAirlock){
        if(S->Jam==1)return FVector::Dist2D(Local,FVector(545,-318,0))<184?14:0;
        if(S->RangeToDoor(GetActorLocation())<226)return S->Jam==2?15:3;
    }

    if(!S->bOutside&&S->Trail.Shunt&&S->bSurveyed&&!S->bMainPower&&FVector::Dist2D(GetActorLocation(),S->Aboard(965,220,90))<235)return 5;
    return 0;
}
void APPPilot::PressUse(){
    if(Panel==EPanel::Service){Enter();return;}
    if(Panel==EPanel::Pulse){WardButton(102);return;}
    if(HasMenu()||bHeld)return;
    HeldAction=Action();Hold=0;bHeld=HeldAction!=0;if(bHeld)Cue(TEXT("Tap"),.55f);
}
void APPPilot::ReleaseUse(){
    if(auto* S=Ship()){
        if(HeldAction==40 && S->Trail.Aux==1)S->DrawTray(0.f);
        if(HeldAction==14 && S->Jam==1)S->ValvePose(0.f);
        if(HeldAction==45 && S->Trail.Carrier<4)S->PickupTime=0;
    }
    bHeld=false;HeldAction=0;Hold=0;
}
void APPPilot::Answer(){
    auto* S=Ship();if(!S||!HeldAction||HeldAction!=Action())return;
    if(HeldAction==1||HeldAction==2||HeldAction==5){Inspect(HeldAction==5?3:HeldAction);return;}
    if(HeldAction==40){
        S->Trail.Aux=2;S->DrawTray(1.f);S->DressBus();
        for(int i=0;i<3;i++)S->Wire(i,0.f);
        Source(TEXT("Lock"),S->Aboard(-526,267,119),.74f,.88f);
        Notify(Wake==EWake::Male?PP_WORD("线还完好。泵和门控共用 3 A，给加热器通电就会跳闸。","Wiring looks good. The pump and door share 3 A. The heater would trip the breaker."):
            PP_WORD("两只休眠舱还靠冷却液保命。先接循环泵，余下的电只够开门。","The other pods need coolant. Connect the pump first. That leaves just enough for the door."));
        AutoSave();return;
    }
    static const FName Effects[]={NAME_None,NAME_None,NAME_None,TEXT("Jammed"),TEXT("Accept"),NAME_None,TEXT("Revive")};
    if(HeldAction>0 && HeldAction<UE_ARRAY_COUNT(Effects))Cue(Effects[HeldAction],HeldAction==6?.51f:1.f);
    if(HeldAction>6){Resolve(HeldAction);}
    else if(HeldAction==3){S->Jam=1;S->Report(PP_WORD("外门卡死。门框已变形，到观测窗左侧打开液压旁通阀。","The outer door is warped. Open the hydraulic bypass left of the window."));}
    else if(HeldAction==4){
        S->bSurveyed=true;SelectedLog=5;
        S->Message=Wake==EWake::Female?PP_WORD("我们偏离赤道太远了。去断廊找保温箱，电芯在这里会冻裂。M 查看航迹。","We're far north. Find an insulated case in the tube or the cell will freeze. M for the flight path."):PP_WORD("左舷推进器被击穿了。先去 07 号断廊找保温箱，再取电芯。M 查看航迹。","Port drive pierced. Get the case in Tube 07 before lifting the cell. M for the flight path.");
        S->MessageUntil=GetWorld()->GetTimeSeconds()+6;
    }
    else if(HeldAction==6){
        S->Companion=Candidate(Pick);RadioDelay=5.85f;S->SetMission(1);Cursor(false);
        S->Message=PP_WORD("舰载 AI   /   第二人复苏完成。仅开放舱间通讯。","Ship AI   /   Second crew member awake. Internal radio only.");
        S->MessageUntil=GetWorld()->GetTimeSeconds()+6;
    }
    AutoSave();
}
void APPPilot::Replay(){
    if(!HasMenu()&&Ready()){Pending=1;Menu(EPanel::Confirm);}
}
void APPPilot::Tick(float Delta){
    Super::Tick(Delta);
    auto* S=Ship();if(!S || !Controller)return;
    if(!bStarted){bStarted=true;BeginSession();}
#if WITH_EDITOR
#include "EquatorCheck.inc"
#include "AcousticCheck.inc"
#include "VigilLens.inc"
#include "VigilRecord.inc"
#include "ColdRecord.inc"
#include "SurveyArt.inc"
#include "SignalCheck.inc"
#include "TraverseCheck.inc"
#endif
    if(Panel==EPanel::Service){BenchStep(Delta);return;}
    if(HasMenu())return;
    if(bCut){Cut(Delta);return;}
    Touch();
    if(HasMenu())return;
    if(Ready())S->CheckCrossing(GetActorLocation());
    if(S->Shock>=0){
        S->Shock+=Delta;
        const double Jolt=FMath::Exp(-S->Shock*5.7);
        Camera->SetRelativeLocation(FVector(0,Jolt*FMath::Sin(S->Shock*43)*3,BaseEyeHeight+Jolt*FMath::Cos(S->Shock*58)*3.7));
        if(S->Shock>1.35f){S->Shock=-1;Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));}
    }
    Mix(Delta,*S);
    S->Weather(ViewPosition()-S->GetActorLocation(),Delta);
    if(Wake==EWake::Waiting)return;
    if(!Ready()){
        Intro=FMath::Min(6.f,Intro+Delta);
        const float T=FMath::SmoothStep(0.f,1.f,Intro/6.f);
        const float Lift=FMath::SmoothStep(0.f,1.f,(Intro-1.3f)/3.5f);
        Camera->SetRelativeLocation(FVector(-19*(1-T),0,BaseEyeHeight-53*(1-Lift)));
        Camera->SetFieldOfView(60+26*T);
        Controller->SetControlRotation(FRotator(64*(1-Lift)+3*FMath::Sin(4*Intro)*(1-T),47-65*T,-7*(1-T)));
        return;
    }
    const FVector L=GetActorLocation()-S->GetActorLocation();
    if(Rover){
        if(bDrone)Rover->SetActorRotation(FRotator(0,GetControlRotation().Yaw,0));
        else DriveTick(Delta,*S);
        const FVector R=Rover->GetActorLocation()-S->GetActorLocation();
        if(bDrone)FlightTick(Delta);
        else if(R.Size2D()>S->Tether-100 || R.Z < -3700 || FVector::Dist2D(R,L)>Reach() || (S->bOutside&&S->Inside(R)) || (!S->bOutside&&!S->InGallery(S->ToDeck(R)))){
            StopTool();S->Message=PP_WORD("超出检修链路范围，已切回头盔视角。","Rover link lost. Back on helmet view.");S->MessageUntil=GetWorld()->GetTimeSeconds()+4;
        }
    }
    if(!S->bOutside)bScanning=false;
    if(S->Mission==1 && RadioDelay<0 && RadioDelay>-1.f){
        RadioDelay=-1.f;
        if(S->Trail.History && S->Trail.History==S->Companion){
            Notify(S->Companion==3?PP_WORD("驾驶员   /   你把我的姿态表找回来了？好，放无人机出去，我来找断掉的龙骨。","Pilot   /   You found my trim chart! Launch the drone. I'll look for breaks in the keel."):
                S->Companion==2?PP_WORD("地质学家   /   温室的记录还在！先别把支架打进蓝冰，给我一点时间测盐度。","Geologist   /   The greenhouse log survived! Don't anchor in blue ice. Let me check salinity."):
                                PP_WORD("机械师   /   那是我写的中继表。小车现在应该能跑得更远了，接入东侧泵组试试。","Mechanic   /   My relay plan! The rover should reach farther now. Try the east pump."));
        }else Notify(S->Companion==3?PP_WORD("驾驶员   /   我看了记录器，制动没点火。把无人机交给我，我们得找出还能承重的龙骨。","Pilot   /   The log shows no braking burn. Give me the drone. I'll check what can bear weight."):
            S->Companion==2?PP_WORD("地质学家   /   我听得见。等一下，别把支架打进蓝冰里。先让我测一测。","Geologist   /   I hear you. Wait. Don't drive a support into that blue ice. Let me test it first."):
                             PP_WORD("机械师   /   天花板压着我的门。能把小车借我一下吗？我们得让绞盘转起来。","Mechanic   /   The ceiling came down on my door. Can I borrow the rover? We need the winch."));
    }
    if(S->bOutside && (L.Size2D()>S->Tether || L.Z < -3700)){
        StopTool();SetActorLocation(S->Position(1190,-1910,S->Height(1190,-1910)+121),false,nullptr,ETeleportType::TeleportPhysics);
        GetCharacterMovement()->StopMovementImmediately();
        S->Message=PP_WORD("超出系留范围，已回到外门。","Tether limit exceeded. Returned to the outer hatch.");S->MessageUntil=GetWorld()->GetTimeSeconds()+4;
    }
    WalkIce(Delta);
    if(bHeld){
        if(HeldAction!=Action()){ReleaseUse();return;}
        const float Period=HeldAction==33?3.1f:HeldAction==37?2.5f:HeldAction==26?3.2f:HeldAction==20?2.f:HeldAction==5?2.4f:HeldAction==6?1.8f:1.25f;
        Hold=FMath::Min(1.f,Hold+Delta/Period);
        if(HeldAction==40)S->DrawTray(Hold);
        if(HeldAction==14)S->ValvePose(Hold);
        if(HeldAction==45)S->PickupTime=Hold;
        if(Hold>=1.f){Answer();ReleaseUse();}
    }
}
void APPPilot::ToggleView(){if(!HasMenu()&&Ready()&&!Selecting())bClearView=!bClearView;}
void APPPilot::StopTool(){
    bScanning=false;bDrone=false;if(!Rover)return;
    Camera->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));Camera->bUsePawnControlRotation=true;
    Wheels.Reset();Carriage=nullptr;RobotBoom=nullptr;
    DrivePower=DriveTurn=SpinRate=0.f;
    Rover->Destroy();Rover=nullptr;
}
bool APPPilot::CanService()const{
    auto* S=Ship();
    if(!S||S->bOutside||S->bMainPower||S->Trail.Drive<2||S->Trail.Drive>3)return false;
    const FVector P=S->ToDeck(GetActorLocation()-S->GetActorLocation());
    return P.X>-835 && P.X<1298 && P.Y>1270 && P.Y<2510;
}
void APPPilot::Tool(){
    auto* S=Ship();if(!S||!Controller||!Ready()||HasMenu())return;
    if(!S->bOutside){
        if(Rover)StopTool();
        else if(CanService()){Deploy(false);Notify(PP_WORD("舱内检修机已连接。Q 可随时返回本人视角。","Bay rover linked. Press Q for helmet view."));}
        return;
    }
    if((Rover&&!bDrone&&Wake==EWake::Male)||(bScanning&&Wake==EWake::Female)){StopTool();return;}
    if(Rover||bScanning)StopTool();
    if(Wake==EWake::Female){bScanning=!bScanning;Cue(bScanning?TEXT("Scan"):TEXT("Tap"));return;}
    Deploy(false);
}
void APPPilot::DeployDrone(){
    auto* S=Ship();if(!S||!S->bOutside||!S->Companion||!Ready()||HasMenu()||RadioDelay>0)return;
    if(S->Mission>=13&&S->Mission<=15){Notify(PP_WORD("同伴的设备正在作业。按 Q 使用自己的工具。","Your partner is using their gear. Press Q for your own tool."));return;}
    if(bDrone||(Rover&&S->Companion==1)||(bScanning&&S->Companion==2)){StopTool();return;}
    if(Rover||bScanning)StopTool();
    if(S->Companion==2){bScanning=true;Cue(TEXT("Scan"));return;}
    Deploy(S->Companion==3);
}
void APPPilot::Ascend(){if(bCut&&!HasMenu()){FinishCut();return;}if(bDrone&&!HasMenu())FlightHeight=FMath::Min(5600.f,FlightHeight+300);}
void APPPilot::Descend(){
    if(bCut&&!HasMenu()){if(!NativeReel)Activate(16);return;}
    if(bDrone&&!HasMenu())FlightHeight=FMath::Max(300.f,FlightHeight-300);
}
void APPPilot::FlightTick(float Delta){
    const FVector R=Rover->GetActorLocation()-Ship()->GetActorLocation();
    if(R.Size2D()>Ship()->Tether-150 || (R.Y>-710 && R.X>-5100 && R.X<4250 && R.Y<3300)){
        StopTool();Notify(PP_WORD("驾驶员   /   进入舰体盲区，已自动返航。","Pilot   /   Lost sight behind the hull. Drone returning."));return;
    }
    FVector Target=Rover->GetActorLocation();
    Target.Z=FMath::FInterpTo(Target.Z,Ship()->GetActorLocation().Z+APPShip::Height(R.X,R.Y)+FlightHeight,Delta,3.1f);
    Rover->SetActorLocation(Target,true);
}
void APPPilot::Deploy(bool Air){
    auto* S=Ship();bScanning=false;FlightHeight=900;

    FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Rover=GetWorld()->SpawnActor<ACharacter>(ACharacter::StaticClass(),GetActorLocation()+FVector(0,0,Air?246:20),GetActorRotation(),Params);
    if(!Rover)return;
    bDrone=Air;
    Rover->GetCapsuleComponent()->SetCapsuleSize(32,36);
    Rover->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    auto* Move=Rover->GetCharacterMovement();
    Move->bRunPhysicsWithNoController=true;Move->MaxWalkSpeed=S->Trail.Shunt==2?819:650;Move->MaxStepHeight=33;Move->MaxFlySpeed=S->Trail.Shunt==2?1480:1100;Move->BrakingDecelerationFlying=3200;Move->SetMovementMode(Air?MOVE_Flying:MOVE_Walking);
    GetCharacterMovement()->StopMovementImmediately();
    if(Air)S->MountModel(Rover,TEXT("Skiff"));
    else SetupDrive(*S);
    Cue(TEXT("Deploy"),.52f);
    auto* Arm=NewObject<USpringArmComponent>(Rover);
    Rover->AddInstanceComponent(Arm);Arm->SetupAttachment(Rover->GetRootComponent());
    Arm->TargetArmLength=Air?325:!S->bOutside?179:271;
    Arm->SetRelativeLocation(FVector(0,0,Air?56:S->bOutside?19:13));Arm->SetRelativeRotation(FRotator(Air?-41:-17,0,0));
    Arm->ProbeSize=8;Arm->RegisterComponent();
    if(!Air)RobotBoom=Arm;
    Camera->bUsePawnControlRotation=false;
    Camera->AttachToComponent(Arm,FAttachmentTransformRules::SnapToTargetNotIncludingScale,USpringArmComponent::SocketName);
}
void APPPilot::Touch(){
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    auto* PC=Cast<APlayerController>(Controller);if(!PC)return;
    int Width=0,Height=0;PC->GetViewportSize(Width,Height);if(!Width||!Height)return;
    for(int I=0;I<10;I++){
        float X=0,Y=0;bool Pressed=false;
        PC->GetInputTouchState(static_cast<ETouchIndex::Type>(I),X,Y,Pressed);
        if(!Pressed){if(Fingers[I]==1)bSprint=false;if(Fingers[I]==3)ReleaseUse();Fingers[I]=0;continue;}
        FVector2D P(X/Width,Y/Height);
        if(!Fingers[I]){
            TouchStart[I]=TouchPos[I]=P;Fingers[I]=5;
            if(Wake==EWake::Waiting || Selecting()){
                if(Selecting()&&P.Y>=.73){Fingers[I]=3;PressUse();}
            }else if(Ready()){
                if(Ship()->Mission>=7 && P.X>.79 && P.Y>.256 && P.Y<.406){PartnerOrder();continue;}
                if(P.X>.73 && P.Y>=.15 && P.Y<=.245 && Ship()->bOutside){Chart();return;}
                else if(bDrone && P.X<.72 && P.X>.56 && P.Y>.64){if(P.Y<.79)Ascend();else Descend();}
                else if(P.X>.76&&P.Y>.66){Fingers[I]=3;PressUse();}
                else if(P.X>.86&&P.Y>.43){Tool();}
                else if(P.X>.70&&P.Y>.43){DeployDrone();}
                else if(P.X>.82&&P.Y<.15){Back();}
                else Fingers[I]=P.X<.42?1:2;
            }
        }
        const FVector2D Change=P-TouchPos[I];TouchPos[I]=P;
        if(Fingers[I]==1){
            FVector2D Stick=(P-TouchStart[I])*8.; if(Stick.Size()>1.) Stick.Normalize();
            bSprint=Stick.Size()>.96;Forward(-Stick.Y);Strafe(Stick.X);
        }else if(Fingers[I]==2){
            Turn(Change.X*84);Look(Change.Y*56);
        }else if(Fingers[I]==3 && P.Y<.62)ReleaseUse();
    }
#endif
}
