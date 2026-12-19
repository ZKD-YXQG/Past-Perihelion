#include "PPShip.h"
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

APPGameMode::APPGameMode(){
    DefaultPawnClass=APPPilot::StaticClass(); HUDClass=APPHud::StaticClass();
    bStartPlayersAsSpectators=false;
}
void APPGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage){
    Super::InitGame(MapName,Options,ErrorMessage);
    FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Origin(0,0,10000);
    Ship=GetWorld()->SpawnActor<APPShip>(APPShip::StaticClass(),Origin,FRotator::ZeroRotator,P);
    Dock=GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),Origin+FVector(-515,-35,110),FRotator(-4,19,0),P);
}
AActor* APPGameMode::ChoosePlayerStart_Implementation(AController* Player){
    return Dock?Dock.Get():Super::ChoosePlayerStart_Implementation(Player);
}
APPPilot::APPPilot(){
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(32.f,86.f); BaseEyeHeight=66.f;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("HelmetCamera"));Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));Camera->bUsePawnControlRotation=true;Camera->SetFieldOfView(86);
    bUseControllerRotationYaw=true;bUseControllerRotationPitch=false;
    auto* Movement=GetCharacterMovement();Movement->bOrientRotationToMovement=false;Movement->MaxWalkSpeed=315;Movement->MaxStepHeight=33;
}
void APPPilot::SetupPlayerInputComponent(UInputComponent* Input){
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(EKeys::Q,IE_Pressed,this,&APPPilot::Tool);
    Input->BindKey(EKeys::Tab,IE_Pressed,this,&APPPilot::ToggleView);

    Input->BindKey(EKeys::One,IE_Pressed,this,&APPPilot::WakeMale);
    Input->BindKey(EKeys::Two,IE_Pressed,this,&APPPilot::WakeFemale);
    Input->BindAxis(TEXT("MoveForward"),this,&APPPilot::Forward);Input->BindAxis(TEXT("MoveRight"),this,&APPPilot::Strafe);
    Input->BindAxis(TEXT("Turn"),this,&APPPilot::Turn);Input->BindAxis(TEXT("Look"),this,&APPPilot::Look);
    Input->BindAction(TEXT("Use"),IE_Pressed,this,&APPPilot::PressUse);
    Input->BindAction(TEXT("Use"),IE_Released,this,&APPPilot::ReleaseUse);
    Input->BindAction(TEXT("RestartSlice"),IE_Pressed,this,&APPPilot::Replay);
}
void APPPilot::Forward(float V){if(Ready()&&!Selecting()&&Controller&&V!=0){if(Rover)Rover->AddMovementInput(GetActorForwardVector(),V,true);else AddMovementInput(GetActorForwardVector(),V); }}
void APPPilot::Strafe(float V){if(Ready()&&!Selecting()&&Controller&&V!=0){if(Rover)Rover->AddMovementInput(GetActorRightVector(),V,true);else AddMovementInput(GetActorRightVector(),V); }}
void APPPilot::Turn(float V){if(Ready()&&!Selecting())AddControllerYawInput(V*1.45f);}
void APPPilot::Look(float V){if(Ready()&&!Selecting())AddControllerPitchInput(V*1.45f);}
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
    if(Selecting()){ReleaseUse();Cue(TEXT("Tap"));Pick=Choice;return;}
    if(Wake==EWake::Waiting)Choose(Choice==1?EWake::Male:EWake::Female);
}
void APPPilot::WakeMale(){Number(1);}
void APPPilot::WakeFemale(){Number(2);}
void APPPilot::Choose(EWake Who){
    if(!Controller||!Ship()||Wake!=EWake::Waiting)return;
    Wake=Who;Cue(TEXT("Revive"));
    SetActorLocation(Ship()->Position(-515,Who==EWake::Female?65:-65,89),false,nullptr,ETeleportType::TeleportPhysics);
    Controller->SetControlRotation(FRotator(64,47,-7));Camera->SetFieldOfView(60);
    if(auto* PC=Cast<APlayerController>(Controller);PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,2.2f,FLinearColor::Black,false,false);
}
int32 APPPilot::Action()const{
    auto* S=Ship();
    if(!S||!Ready()||Rover)return 0;
    if(Selecting())return Pick?6:0;
    if(S->Stage()==ERepairStage::Dark)return AimTarget()==1?1:0;
    if(S->Stage()==ERepairStage::Powered)return AimTarget()==2?2:0;
    if(S->Stage()!=ERepairStage::Safe)return 0;
    if(!S->bOutside && !S->bAirlock && S->RangeToDoor(GetActorLocation())<285)return 3;
    if(S->bOutside&&!S->bSurveyed && FVector::Dist(GetActorLocation(),S->GetActorLocation()+S->Beacon())<350)return 4;
    if(!S->bOutside&&S->bSurveyed&&!S->bMainPower&&FVector::Dist2D(GetActorLocation(),S->Position(965,220,90))<235)return 5;
    return 0;
}
void APPPilot::PressUse(){
    if(bHeld)return;
    HeldAction=Action();Hold=0;bHeld=HeldAction!=0;if(bHeld)Cue(TEXT("Tap"),.55f);
}
void APPPilot::ReleaseUse(){bHeld=false;HeldAction=0;Hold=0;}
void APPPilot::Answer(){
    auto* S=Ship();if(!S||HeldAction!=Action())return;
    static const FName Effects[]={NAME_None,TEXT("Accept"),TEXT("Seal"),TEXT("Lock"),TEXT("Accept"),TEXT("Reactor"),TEXT("Revive")};
    if(HeldAction>0 && HeldAction<UE_ARRAY_COUNT(Effects))Cue(Effects[HeldAction],HeldAction==6?.51f:1.f);
    if(HeldAction<=2){
        S->BeginUse(HeldAction);S->UpdateUse(HeldAction,2.f);S->StopUse();
    }else if(HeldAction==3)S->CycleAirlock();
    else if(HeldAction==4){
        S->bSurveyed=true;
        S->Message=Wake==EWake::Female?TEXT("冰芯中有金属碎片。主电源密钥仍可读取。"):TEXT("检修总线已接通。主电源密钥恢复。");
        S->MessageUntil=GetWorld()->GetTimeSeconds()+6;
    }else if(HeldAction==5)S->RestoreMain();
    else if(HeldAction==6){
        S->Companion=Candidate(Pick);RadioDelay=5.85f;
        S->Message=TEXT("舰载 AI   /   第二人复苏完成。仅开放舱间通讯。");
        S->MessageUntil=GetWorld()->GetTimeSeconds()+6;
    }
}
void APPPilot::Replay(){
    if(auto* S=Ship();S&&S->Stage()==ERepairStage::Safe)
        UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"));
}
void APPPilot::Tick(float Delta){
    Super::Tick(Delta);
    auto* S=Ship();if(!S || !Controller)return;
    Touch();
    if(Ready())S->CheckCrossing(GetActorLocation());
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
        Rover->SetActorRotation(FRotator(0,GetControlRotation().Yaw,0));
        const FVector R=Rover->GetActorLocation()-S->GetActorLocation();
        if(R.Size2D()>14900 || R.Z < -1800 || FVector::Dist2D(R,L)>6400 || (R.Y>-399 && R.Y<375 && R.X>-705 && R.X<1350)){
            StopTool();S->Message=TEXT("超出检修链路范围，已切回头盔视角。");S->MessageUntil=GetWorld()->GetTimeSeconds()+4;
        }
    }
    if(!S->bOutside)bScanning=false;
    if(S->bOutside && (L.Size2D()>15000 || L.Z < -1800)){
        StopTool();SetActorLocation(S->Position(1225,-1060,145),false,nullptr,ETeleportType::TeleportPhysics);
        GetCharacterMovement()->StopMovementImmediately();
        S->Message=TEXT("超出系留范围，已回到外门。");S->MessageUntil=GetWorld()->GetTimeSeconds()+4;
    }
    GetCharacterMovement()->MaxWalkSpeed=S->bOutside?480:315;
    if(bHeld){
        if(HeldAction!=Action()){ReleaseUse();return;}
        const float Period=HeldAction==5?2.4f:HeldAction==6?1.8f:1.25f;
        Hold=FMath::Min(1.f,Hold+Delta/Period);
        if(Hold>=1.f){Answer();ReleaseUse();}
    }
}
void APPPilot::ToggleView(){if(Ready()&&!Selecting())bClearView=!bClearView;}
void APPPilot::StopTool(){
    bScanning=false;if(!Rover)return;
    Camera->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));Camera->bUsePawnControlRotation=true;
    Rover->Destroy();Rover=nullptr;
}
void APPPilot::Tool(){
    auto* S=Ship();if(!S||!S->bOutside||!Controller||!Ready())return;
    if(Wake==EWake::Female){bScanning=!bScanning;Cue(bScanning?TEXT("Scan"):TEXT("Tap"));return;}
    if(Rover){StopTool();return;}
    FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Rover=GetWorld()->SpawnActor<ACharacter>(ACharacter::StaticClass(),GetActorLocation()+FVector(0,0,20),GetActorRotation(),Params);
    if(!Rover)return;
    Rover->GetCapsuleComponent()->SetCapsuleSize(32,36);
    Rover->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    auto* Move=Rover->GetCharacterMovement();
    Move->bRunPhysicsWithNoController=true;Move->MaxWalkSpeed=650;Move->MaxStepHeight=23;Move->SetMovementMode(MOVE_Walking);
    GetCharacterMovement()->StopMovementImmediately();
    S->MountRover(Rover);Cue(TEXT("Deploy"));
    auto* Arm=NewObject<USpringArmComponent>(Rover);
    Rover->AddInstanceComponent(Arm);Arm->SetupAttachment(Rover->GetRootComponent());
    Arm->TargetArmLength=209;Arm->SetRelativeLocation(FVector(0,0,56));Arm->SetRelativeRotation(FRotator(-17,0,0));
    Arm->ProbeSize=8;Arm->RegisterComponent();
    Camera->bUsePawnControlRotation=false;
    Camera->AttachToComponent(Arm,FAttachmentTransformRules::SnapToTargetNotIncludingScale,USpringArmComponent::SocketName);
}
void APPPilot::Touch(){
#if PLATFORM_ANDROID
    auto* PC=Cast<APlayerController>(Controller);if(!PC)return;
    int Width=0,Height=0;PC->GetViewportSize(Width,Height);if(!Width||!Height)return;
    for(int I=0;I<10;I++){
        float X=0,Y=0;bool Down=false;
        PC->GetInputTouchState(static_cast<ETouchIndex::Type>(I),X,Y,Down);
        if(!Down){if(Fingers[I]==3)ReleaseUse();Fingers[I]=0;continue;}
        FVector2D P(X/Width,Y/Height);
        if(!Fingers[I]){
            TouchStart[I]=TouchPos[I]=P;Fingers[I]=5;
            if(Wake==EWake::Waiting || Selecting()){
                if(P.Y>.37 && P.Y<.73)Number(P.X<.5?1:2);
                else if(Selecting()&&P.Y>=.73){Fingers[I]=3;PressUse();}
            }else if(Ready()){
                if(P.X>.76&&P.Y>.66){Fingers[I]=3;PressUse();}
                else if(P.X>.78&&P.Y>.46){Tool();}
                else if(P.X>.91&&P.Y<.15){ToggleView();}
                else Fingers[I]=P.X<.42?1:2;
            }
        }
        const FVector2D Change=P-TouchPos[I];TouchPos[I]=P;
        if(Fingers[I]==1){
            FVector2D Stick=(P-TouchStart[I])*8.; if(Stick.Size()>1.) Stick.Normalize();
            Forward(-Stick.Y);Strafe(Stick.X);
        }else if(Fingers[I]==2){
            Turn(Change.X*84);Look(Change.Y*56);
        }else if(Fingers[I]==3 && P.Y<.62)ReleaseUse();
    }
#endif
}

