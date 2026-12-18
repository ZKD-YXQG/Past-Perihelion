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
#include "Misc/CommandLine.h"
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
    Input->BindKey(EKeys::F,IE_Pressed,this,&APPPilot::Answer);
    Input->BindKey(EKeys::One,IE_Pressed,this,&APPPilot::WakeMale);
    Input->BindKey(EKeys::Two,IE_Pressed,this,&APPPilot::WakeFemale);
    Input->BindAxis(TEXT("MoveForward"),this,&APPPilot::Forward);Input->BindAxis(TEXT("MoveRight"),this,&APPPilot::Strafe);
    Input->BindAxis(TEXT("Turn"),this,&APPPilot::Turn);Input->BindAxis(TEXT("Look"),this,&APPPilot::Look);
    Input->BindAction(TEXT("Use"),IE_Pressed,this,&APPPilot::PressUse);
    Input->BindAction(TEXT("Use"),IE_Released,this,&APPPilot::ReleaseUse);
    Input->BindAction(TEXT("RestartSlice"),IE_Pressed,this,&APPPilot::Replay);
}
void APPPilot::Forward(float V){if(Wake!=EWake::Waiting&&Controller&&V!=0){if(Rover)Rover->AddMovementInput(GetActorForwardVector(),V,true);else AddMovementInput(GetActorForwardVector(),V); }}
void APPPilot::Strafe(float V){if(Wake!=EWake::Waiting&&Controller&&V!=0){if(Rover)Rover->AddMovementInput(GetActorRightVector(),V,true);else AddMovementInput(GetActorRightVector(),V); }}
void APPPilot::Turn(float V){if(Wake!=EWake::Waiting)AddControllerYawInput(V*1.45f);}
void APPPilot::Look(float V){if(Wake!=EWake::Waiting)AddControllerPitchInput(V*1.45f);}
APPShip* APPPilot::Ship() const{
    const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<APPGameMode>():nullptr;return Mode?Mode->Ship.Get():nullptr;
}
int32 APPPilot::AimTarget() const{
    auto* S=Ship();return S && Camera && Controller?S->Target(Camera->GetComponentLocation(),Controller->GetControlRotation().Vector()):0;
}
void APPPilot::PressUse(){if(Wake==EWake::Waiting)return;bHeld=true;if(auto* S=Ship())S->BeginUse(AimTarget());}
void APPPilot::ReleaseUse(){bHeld=false;if(auto* S=Ship())S->StopUse();}
void APPPilot::Replay(){if(auto* S=Ship(); S && S->Stage()==ERepairStage::Safe)
    UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"));}
void APPPilot::Tick(float Delta){Super::Tick(Delta);
#if !UE_BUILD_SHIPPING
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("PPVerifySlice")); if(Probe)VerifyTick(Delta);
#endif
    if(Wake==EWake::Waiting)return;
    if(auto* S=Ship()){
        const FVector L=GetActorLocation()-S->GetActorLocation();
        if(Rover){
            const FVector R=Rover->GetActorLocation()-S->GetActorLocation();
            if(R.Size2D()>8720 || R.Z < -570 || FVector::Dist2D(R,L)>4200 || (R.Y>-399 && R.Y<375 && R.X>-705 && R.X<1350)){
                StopTool();S->Message=TEXT("超出检修链路范围，已切回头盔视角。");S->MessageUntil=GetWorld()->GetTimeSeconds()+4;
            }
        }
        if(!S->bOutside)bScanning=false;
        if(S->bOutside && (L.Size2D()>8800 || L.Z < -740)){
            SetActorLocation(S->Position(1225,-660,153),false,nullptr,ETeleportType::TeleportPhysics);
            GetCharacterMovement()->StopMovementImmediately();
            S->Message=TEXT("超出系留范围，已回到外门。");S->MessageUntil=GetWorld()->GetTimeSeconds()+4;
        }
        GetCharacterMovement()->MaxWalkSpeed=S->bOutside?460:315;
        if(bHeld)S->UpdateUse(AimTarget(),Delta);S->CheckCrossing(GetActorLocation());}}
void APPPilot::WakeMale(){Choose(EWake::Male);}
void APPPilot::WakeFemale(){Choose(EWake::Female);}
void APPPilot::Choose(EWake Who){
    if(Wake!=EWake::Waiting || !Ship() || !Controller)return;
    Wake=Who;
    const bool Female=Who==EWake::Female;
    SetActorLocation(Ship()->Position(-515,Female?65:-65,89),false,nullptr,ETeleportType::TeleportPhysics);
    Controller->SetControlRotation(FRotator(0,Female?-23:-12,0));
    if(auto* PC=Cast<APlayerController>(Controller);PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,1.3f,FLinearColor::Black,false,false);
    Ship()->Message=Female?TEXT("样品柜翻倒了。先接通备用电，听听工程舱的动静。"):TEXT("检修机器人全掉线了。先给控制器送电。");
    Ship()->MessageUntil=GetWorld()->GetTimeSeconds()+7;
}



void APPPilot::Answer(){
    APPShip* S=Ship();
    if(!S || Wake==EWake::Waiting)return;
    if(S->Stage()==ERepairStage::Safe){
        if(Rover)return;
        if(!S->bOutside && S->RangeToDoor(GetActorLocation())<300)S->CycleAirlock();
        if(S->bOutside && !S->bSurveyed && FVector::Dist(GetActorLocation(),S->GetActorLocation()+S->Beacon())<350){
            S->bSurveyed=true;
            S->Message=Wake==EWake::Female?TEXT("壳体里夹着深层蓝冰，撞击掀开了下方的矿脉。"):TEXT("接上检修总线了。记录器里有一条未发出的语音。");
            S->MessageUntil=GetWorld()->GetTimeSeconds()+7;
        }
        return;
    }
    if(S->Stage()!=ERepairStage::Powered || S->bLinked)return;
    S->bLinked=true;
    S->Message=TEXT("双向通话已接通。对端正在旁路门锁。");
    S->MessageUntil=GetWorld()->GetTimeSeconds()+3;
}

void APPPilot::ToggleView(){
    if(Wake!=EWake::Waiting)bClearView=!bClearView;
}



void APPPilot::StopTool(){
    bScanning=false;
    if(!Rover)return;
    Camera->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Camera->SetRelativeLocation(FVector(0,0,BaseEyeHeight));
    Rover->Destroy();Rover=nullptr;
}
void APPPilot::Tool(){
    auto* S=Ship();
    if(!S || !S->bOutside || !Controller)return;
    if(Wake==EWake::Female){bScanning=!bScanning;return;}
    if(Rover){StopTool();return;}
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Rover=GetWorld()->SpawnActor<ACharacter>(ACharacter::StaticClass(),GetActorLocation()+FVector(0,0,22),FRotator::ZeroRotator,
        Params);
    if(!Rover)return;
    Rover->GetCapsuleComponent()->SetCapsuleSize(21,32);
    Rover->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    auto* Move=Rover->GetCharacterMovement();
    Move->bRunPhysicsWithNoController=true;
    Move->MaxWalkSpeed=650;Move->MaxStepHeight=23;Move->SetMovementMode(MOVE_Walking);
    GetCharacterMovement()->StopMovementImmediately();
    Camera->AttachToComponent(Rover->GetCapsuleComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Camera->SetRelativeLocation(FVector(0,0,14));
}

