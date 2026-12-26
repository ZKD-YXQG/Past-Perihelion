#include "PPShip.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "ProceduralMeshComponent.h"

// A differential drive has two independently reversible banks. Input in Y
// requests yaw, never a velocity along the wheel axles.
void APPPilot::SetupDrive(APPShip& S){
    DrivePower=DriveTurn=SpinRate=GimbalTime=GimbalYaw=0.f;
    GimbalPitch=-19.f;
    TripPoint=Rover->GetActorLocation();
    TrackRoll[0]=TrackRoll[1]=0.;
    Carriage=S.MountModel(Rover,TEXT("RollingTub"));
    Wheels.Reset();
    for(int i=0;i<6;i++){
        const int Side=(i<3?-1:1);
        auto* Hub=S.MountModel(Rover,Side<0?TEXT("WheelL"):TEXT("WheelR"));
        if(Hub)Hub->SetRelativeLocation({27.*(i%3-1),Side*29.,-23.5});
        Wheels.Add(Hub);
    }
    auto* M=Rover->GetCharacterMovement();
    M->MaxStepHeight=17.f;M->MaxAcceleration=640.f;
    M->BrakingDecelerationWalking=823.f;M->GroundFriction=4.f;
    M->bUseSeparateBrakingFriction=true;M->BrakingFriction=1.25f;
    M->bOrientRotationToMovement=false;M->bUseControllerDesiredRotation=false;
    Rover->GetCapsuleComponent()->IgnoreActorWhenMoving(this,true);
}

void APPPilot::DriveTick(float Dt, APPShip& S){
    if(!Rover||bDrone||Dt<=0.f)return;
    const float Throttle=FMath::Clamp(DrivePower,-1.f,1.f);
    const float Steer=FMath::Clamp(DriveTurn,-1.f,1.f);
    DrivePower=DriveTurn=0.f;
    auto* Move=Rover->GetCharacterMovement();
    const FVector Here=Rover->GetActorLocation();
    const FVector Ahead=Rover->GetActorForwardVector();
    double Distance=(Here-TripPoint)|Ahead;
    TripPoint=Here;
    if(FMath::Abs(Distance)>FMath::Max(95.,950.*Dt))Distance=0.;
    const float Speed=FVector::DotProduct(Move->Velocity,Ahead);
    const float Limit=FMath::Lerp(104.f,46.f,FMath::Min(FMath::Abs(Speed)/370.f,1.f));
    const bool Contact=Move->IsMovingOnGround();
    SpinRate=FMath::FInterpConstantTo(SpinRate,Contact?Steer*Limit:0.f,Dt,411.f);
    const float YawStep=Dt*SpinRate;
    Rover->SetActorRotation(FRotator(0,Rover->GetActorRotation().Yaw+YawStep,0));
    const FVector ForwardAxis=Rover->GetActorForwardVector();
    if(Contact){
        // Remove the component left by the previous heading or a glancing hit.
        // CharacterMovement still resolves steps, slopes, impacts and drops.
        Move->Velocity=FVector(ForwardAxis.X*Speed,ForwardAxis.Y*Speed,Move->Velocity.Z);
        const float Cruise=S.bOutside?(S.Trail.Shunt==2?536.f:423.f):227.f;
        Move->MaxWalkSpeed=Cruise*(Throttle<0?.57f:1.f)*(1.f-.34f*FMath::Abs(Steer))*FMath::Max(.1f,FMath::Abs(Throttle));
        if(FMath::Abs(Throttle)>.045f)Rover->AddMovementInput(ForwardAxis,Throttle,true);
    }
    // Travel measured after movement, so blocked wheels never spin up on an input alone.
    for(int j=0;j<2;j++){
        const double Travel=Distance-(j?29.:-29.)*FMath::DegreesToRadians(double(YawStep));
        TrackRoll[j]=FMath::UnwindDegrees(TrackRoll[j]-FMath::RadiansToDegrees(Travel/12.18));
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(TrackContact),false,Rover);
    Params.AddIgnoredActor(this);
    double Z[6]={};
    for(int i=0;i<6;i++){
        auto* Hub=Wheels.IsValidIndex(i)?Wheels[i].Get():nullptr;
        const FVector Local(27.*(i%3-1),i<3?-29.:29.,0.);
        const FVector Start=Rover->GetActorTransform().TransformPosition(Local);
        FHitResult Hit;
        const bool Floor=GetWorld()->LineTraceSingleByChannel(Hit,Start,Start-FVector(0,0,72),ECC_Visibility,Params);
        const double Goal=Floor?FMath::Clamp(12.18-Hit.Distance,-34.,-12.):-27.;
        Z[i]=Hub?FMath::FInterpTo(Hub->GetRelativeLocation().Z,Goal,Dt,19.):Goal;
        if(Hub)Hub->SetRelativeLocationAndRotation(Local+FVector(0,0,Z[i]),FRotator(TrackRoll[i/3],0,0));
    }
    if(Carriage){
        const double Pitch=FMath::RadiansToDegrees(FMath::Atan2((Z[2]+Z[5]-Z[0]-Z[3])*.5,54.));
        const double Bank=FMath::RadiansToDegrees(FMath::Atan2((Z[0]+Z[1]+Z[2]-Z[3]-Z[4]-Z[5])/3.,58.));
        double Lift=0.;
        for(double H:Z)Lift+=H/6.;
        Carriage->SetRelativeLocationAndRotation({0.,0.,Lift+20.}, FRotator(Pitch,0.,Bank));
    }
    if(RobotBoom){
        GimbalTime=FMath::Max(0.f,GimbalTime-Dt);
        if(GimbalTime<=0&&FMath::Abs(Throttle)>.16f)GimbalYaw=FMath::FInterpTo(GimbalYaw,0.f,Dt,3.f);
        RobotBoom->SetRelativeRotation(FRotator(GimbalPitch,GimbalYaw,0));
    }
}
