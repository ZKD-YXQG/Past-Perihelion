#include "VigilCrew.h"
#include "PPIndexedSurface.h"
#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/World.h"

AVigilCrew::AVigilCrew(){
    auto* Body=GetCapsuleComponent();
    Body->SetCapsuleSize(25.f,88.f);
    Body->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
    SetCanBeDamaged(false);
    auto* Motor=GetCharacterMovement();
    Motor->bRunPhysicsWithNoController=true;Motor->MaxStepHeight=36;
    Motor->MaxAcceleration=2510;Motor->MaxWalkSpeed=356;Motor->BrakingDecelerationWalking=3204;
    Motor->bOrientRotationToMovement=false;Motor->bUseControllerDesiredRotation=false;
    Motor->bAlwaysCheckFloor=true;
    Motor->SetWalkableFloorAngle(50.f);
    bUseControllerRotationYaw=false;
}
namespace {
struct FSuitBatch {
    TArray<FVector> P,N;
    TArray<int32> I;
    TArray<FVector2D> UV,Finish,TintRG,Trim;
};
FVector ReadJoint(const uint8* Data){
    float V[3];FMemory::Memcpy(V,Data,sizeof(V));
    return {V[0],V[1],V[2]};
}
}
void AVigilCrew::Fit(APPShip* Craft,int32 Profession,bool FieldRoot){
    FieldRole=FieldRoot?Profession:0;
    Vessel=Craft;
    TArray<uint8> Raw;
    constexpr int Start=4+15*12;
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Geometry/Watch.rig"))) ||
       Raw.Num()<Start+47 || (Raw.Num()-Start)%47 || FMemory::Memcmp(Raw.GetData(),"WTC4",4)){
        UE_LOG(LogTemp,Error,TEXT("WATCH invalid suit"));return;
    }
    // Each pressure garment uses the flight skeleton. A kit may append its
    // own triangles to those joints but cannot replace the garment or pose.
    if(FieldRoot&&Profession>=1&&Profession<=3){
        const auto path=FPaths::ProjectContentDir()/FString::Printf(TEXT("Geometry/Kit%d.rig"),Profession);
        TArray<uint8> addon;
        if(FFileHelper::LoadFileToArray(addon,*path)&&addon.Num()>Start&&(addon.Num()-Start)%47==0&&
            !FMemory::Memcmp(addon.GetData(),Raw.GetData(),Start)){
            Raw.Append(addon.GetData()+Start,addon.Num()-Start);
        }else UE_LOG(LogTemp,Error,TEXT("WATCH missing or mismatched expedition kit %d"),Profession);
    }
    const FLinearColor Paint[]={{.031f,.041f,.058f},{.547f,.56f,.543f},{.071f,.089f,.11f},
        (FieldRoot?Profession==3:Profession==1)?FLinearColor(.69f,.179f,.028f):Profession==2?FLinearColor(.041f,.382f,.269f):FLinearColor(.066f,.212f,.419f),
        {1,.12f,.016f},{.482f,.56f,.59f},{.017f,.031f,.043f},{.517f,.847f,1.f},{.306f,.321f,.331f},
        {.013f,.019f,.023f},{.75f,.79f,.78f},{.051f,.056f,.064f},{.724f,.408f,.044f}};
    // Expedition equipment shares one opaque shader. Each rigid joint can
    // submit its entire kit together. The helmet archive keeps its old MIDs.
    auto* suit=FieldRoot?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prism/M_Expedition.M_Expedition")):nullptr;
    if(FieldRoot&&!suit)UE_LOG(LogTemp,Warning,TEXT("KEPLER_SUIT fallback"));
    if(suit){
        auto* layer=UMaterialInstanceDynamic::Create(suit,this);
        // Tiled command terrain uses the mobile renderer with a single
        // directional key. Its unlit snow cannot return any bounce light.
        layer->SetScalarParameterValue(TEXT("SnowReturn"),Craft->SurveyTiles.Num()>1?1.f:.12f);
        suit=layer;
    }
    auto rough=[](int k){return k==6?.083f:k==5||k==11?.238f:k==8||k==9?.733f:.391f;};
    auto metal=[](int k){return k==6||k==5||k==11||k==12?.82f:k==8||k==9?.043f:.292f;};
    auto cloth=[](int k){return k==8||k==0||k==9;};
    auto lamp=[](int k){return k==4?1.88f:k==7?3.6f:0.f;};
    UMaterialInstanceDynamic* Materials[13]{};
    if(!suit)for(int k=0;k<13;++k){
        UMaterialInstanceDynamic* Mat=UMaterialInstanceDynamic::Create(Vessel->WatchLayer,this);
        Materials[k]=Mat;
        Mat->SetVectorParameterValue(TEXT("Pigment"),Paint[k]);
        Mat->SetScalarParameterValue(TEXT("Rough"),rough(k));
        Mat->SetScalarParameterValue(TEXT("Metal"),metal(k));
        Mat->SetScalarParameterValue(TEXT("Mirror"),k==6?1.f:0.f);
        Mat->SetScalarParameterValue(TEXT("Cloth"),cloth(k)?1.f:0.f);
        Mat->SetScalarParameterValue(TEXT("Lamp"),lamp(k));
    }
    TArray<FSuitBatch> Sections;Sections.SetNum(suit?15:15*13);
    int submitted=0,faces=0;
    for(int i=0;i<15;i++)Socket[i]=ReadJoint(Raw.GetData()+4+i*12);
    FPPIndexedSurface cache((Raw.Num()-Start)/47);
    for(int a=Start;a<Raw.Num();a+=47){
        const int j=Raw[a],m=Raw[a+1];if(j>=15 || m>=13)continue;
        auto& Part=Sections[suit?j:j*13+m];
        for(int k=0;k<3;k++){
            const auto* v=Raw.GetData()+a+2+15*k;
            auto P=ReadJoint(v);
            const auto* N=reinterpret_cast<const int8*>(v+12);
            const auto Normal=FVector(N[0],N[1],N[2]).GetSafeNormal();
            if(!cache.Emit(j*13+m,P,Normal,Part.P,Part.N,Part.I))continue;
            // Preserve the original material in the weld key. Never
            // interpolate a finish, visor or cloth code across a paint seam.
            if(suit){
                Part.Finish.Emplace(rough(m),metal(m));
                Part.TintRG.Emplace(Paint[m].R,Paint[m].G);
                Part.Trim.Emplace(Paint[m].B,m==6?-2.f:cloth(m)?-1.f:lamp(m));
            }
            const auto Axis=Normal.GetAbs();
            Part.UV.Add((Axis.Z>.72?FVector2D(P.X,P.Y):Axis.X>Axis.Y?FVector2D(P.Y,P.Z):FVector2D(P.X,P.Z))/33.);
        }
    }
    cache.Report(TEXT("Watch"));
    for(int i=0;i<15;++i){
        auto* Surface=NewObject<UProceduralMeshComponent>(this);
        Plates.Add(Surface);AddInstanceComponent(Surface);Surface->SetupAttachment(FieldRoot?GetRootComponent():Vessel->Guest.Get());
        Surface->SetRelativeLocation(Socket[i]-FVector(0,0,88));
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);Surface->SetLightingChannels(true,true,false);
        Surface->SetCanEverAffectNavigation(false);Surface->SetCastShadow(true);
        if(suit){
            const auto& part=Sections[i];
            check(part.P.Num()==part.Trim.Num()&&part.I.Num()%3==0);
            Surface->CreateMeshSection(0,part.P,part.I,part.N,part.UV,part.Finish,part.TintRG,part.Trim,{}, {},false);
            Surface->SetMaterial(0,suit);
            ++submitted;faces+=part.I.Num()/3;
        }
        int M=0;
        if(!suit)for(int j=0;j<13;j++){
            auto& Part=Sections[i*13+j];if(Part.P.IsEmpty())continue;
            Surface->CreateMeshSection(M,Part.P,Part.I,Part.N,Part.UV,TArray<FColor>(),{},false);
            Surface->SetMaterial(M++,Materials[j]);
        }
        Surface->RegisterComponent();
    }
    if(suit){
        if(faces!=(Raw.Num()-Start)/47||submitted!=15)UE_LOG(LogTemp,Error,TEXT("KEPLER_SUIT incomplete"));
        UE_LOG(LogTemp,Display,TEXT("KEPLER_SUIT role=%d joints=%d faces=%d"),Profession,submitted,faces);
    }
    Hood=NewObject<UPointLightComponent>(this);AddInstanceComponent(Hood);Hood->SetupAttachment(Plates[2]);
    Hood->SetRelativeLocation({23,4,19});Hood->SetAttenuationRadius(151);Hood->SetIntensity(124);
    Hood->SetLightColor(FLinearColor(.683f,.876f,1));Hood->SetCastShadows(false);Hood->RegisterComponent();
    LastPoint=GetActorLocation();
    Heading=GetActorRotation().Yaw;
    UE_LOG(LogTemp,Display,TEXT("WATCH fitted bones=%d faces=%d crew=%d"),Plates.Num(),(Raw.Num()-Start)/47,Profession);
}
FVector AVigilCrew::Anchor()const{return GetActorLocation()-Vessel->GetActorLocation();}
void AVigilCrew::StandBy(bool On){
    Stationed=On;Salute=1.83f;
    if(On)GetCharacterMovement()->StopMovementImmediately();
}
void AVigilCrew::Assign(bool On){
    if(Ordered==On)return;
    Ordered=On;Stationed=false;IsWorking=false;Stranded=0;
    if(On)PathTaken.Reset();
}
void AVigilCrew::Recover(FVector Where){
    SetActorLocation(Where,false,nullptr,ETeleportType::TeleportPhysics);
    GetCharacterMovement()->StopMovementImmediately();
    LastPoint=Where;PathTaken.Reset();Stationed=false;Stranded=0;
}
bool AVigilCrew::Clear(FVector From,FVector To)const{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WatchTrail),false,this);
    return !GetWorld()->SweepTestByChannel(From+FVector(0,0,3),To+FVector(0,0,3),FQuat::Identity,
           ECC_Visibility,FCollisionShape::MakeCapsule(23.f,62.f),Query);
}
void AVigilCrew::Steer(APPPilot& Player,float Delta){
    const auto Here=GetActorLocation();
    const auto Wearer=Player.GetActorLocation();
    const auto Step=Vessel->Mission;
    const auto Home=Vessel->GetActorLocation();
    const bool Outside=Vessel->bOutside;
    const bool Active=Step>=7;
    const auto Relative=Vessel->ToDeck(Here-Home);
    const bool Tight=Vessel->Inside(Here-Home) || (Relative.Y>-2100&&Relative.Y<0&&FMath::Abs(Relative.X-1220)<232);
    auto* Move=GetCharacterMovement();
    Assign(Vessel->LockedCrew());
    // The route records the actual suit, never the camera on a drone. Keep it
    // while the pilot asks us to hold a station so a return can retrace doors.
    if(Active && (PathTaken.IsEmpty() || FVector::Dist2D(Wearer-Home,PathTaken.Last())>43.)){
        PathTaken.Add(Wearer-Home);
        if(PathTaken.Num()>4096)PathTaken.RemoveAt(0,512,EAllowShrinking::No);
    }
    const auto Target=Ordered?Vessel->OperateAt()+Home:Wearer;
    const double Range=FVector::Dist2D(Here,Target);
    const double Stop=Ordered?17.:Tight?143.:192.;
    IsWorking=Ordered&&Range<54.;
    FVector Aim=Target;
    if(!Ordered && Active){
        const bool Direct=Range<558 && FMath::Abs(Target.Z-Here.Z)<179 && Clear(Here,Target);
        if(Direct){
            if(PathTaken.Num()>1)PathTaken.RemoveAt(0,PathTaken.Num()-1,EAllowShrinking::No);
        }else{
            while(PathTaken.Num()>1 && FVector::Dist2D(PathTaken[0]+Home,Here)<46.)
                PathTaken.RemoveAt(0,1,EAllowShrinking::No);
            int32 Best=0;
            for(int i=FMath::Min(11,PathTaken.Num()-1);i>0;--i){
                auto P=PathTaken[i]+Home;
                if(FVector::Dist2D(P,Here)<238&&FMath::Abs(P.Z-Here.Z)<82 && Clear(Here,P)){Best=i;break;}
            }
            if(Best>0)PathTaken.RemoveAt(0,Best,EAllowShrinking::No);
            if(!PathTaken.IsEmpty())Aim=Home+PathTaken[0];
        }
    }
    auto D=Aim-Here;
    bool Wants=Active && !Stationed && Range>Stop && (Salute<1.3f || Range>476.);
    if(Wants){
        const double Pace=Ordered?245.:Range>893.?792.:Tight?431.:674.;
        Move->MaxWalkSpeed=FMath::Clamp((Range-Stop)*2.92,Ordered?54.:77.,Pace);
        if(GetVelocity().Size2D()<16.)Stranded+=Delta;else Stranded=0;
        FVector Dir=D.GetSafeNormal2D();
        if(Stranded>.39){
            // Back off a jamb and try a free shoulder before returning to the track.
            const float Side=FMath::Fmod(Stranded,2.23f)>1.115f?1.f:-1.f;
            for(float Offset:{43.f,-43.f,78.f,-78.f,124.f,-124.f}){
                const auto SideStep=Dir.RotateAngleAxis(Offset*Side,FVector::UpVector);
                if(Clear(Here,Here+SideStep*83.)){Dir=SideStep;break;}
            }
        }
        if(Stranded>3.2f && PathTaken.Num()>1 && !Ordered){
            PathTaken.RemoveAt(0,1,EAllowShrinking::No);Stranded=.34f;
        }
        AddMovementInput(Dir,1,true);
    }else{
        Stranded=0;
        if(IsWorking)D=Home+Vessel->Rendezvous()-Here;
        else if(Active && Range<86. && !Stationed && !Ordered && !Tight){
            FVector Aside=FVector::CrossProduct(FVector::UpVector,D.GetSafeNormal2D());
            if(Clear(Here,Here+Aside*98.)){Move->MaxWalkSpeed=105;AddMovementInput(Aside,1,true);}
        }
    }
    if(D.Size2D()>7. && (!Stationed||Range<438.)){
        Heading=FMath::FixedTurn(Heading,float(D.Rotation().Yaw),Delta*(Wants?327.f:151.f));
        SetActorRotation(FRotator(0,Heading,0));
    }
    if(Hood)Hood->SetIntensity((Outside&&!Tight)?32.f:151.f);
}
void AVigilCrew::Escort(APPPilot* Player,float Delta){
    if(!Player||!IsValid(Vessel)||Plates.Num()!=15||Delta<=0)return;
    const auto P=GetActorLocation();
    float Run=float(FVector::Dist2D(LastPoint,P));
    if(Run>120)Run=0;
    LastPoint=P;Travelled+=Run;Travel+=Run;
    Salute=FMath::Max(0.f,Salute-Delta);
    Steer(*Player,Delta);
    float Speed=float(GetVelocity().Size2D());
    float Cycle=FMath::Lerp(111.f,175.f,FMath::Clamp((Speed-175.f)/489.f,0.f,1.f));
    Stride=FMath::Frac(Stride+Run/Cycle);
    if(Travel-LastHeel>Cycle*.5f&&Speed>27&&GetCharacterMovement()->IsMovingOnGround()){
        Treads++;LastHeel=Travel;
        Player->PartnerStep(P-FVector(0,0,66),!(Vessel->Inside(Anchor())),Speed);
    }
    Pose(*Player,Delta,Speed);
}
void AVigilCrew::Expedition(AActor& Eye,float Dt,float Advance,bool Work){
    if(Plates.Num()!=15||Dt<=0)return;
    IsWorking=Work;Stride=FMath::Frac(Stride+Advance/115.f);
    Pose(Eye,Dt,FMath::Clamp(Advance/Dt,0.f,530.f));
}
void AVigilCrew::Pose(AActor& Player,float Delta,float Speed){
    const double Now=GetWorld()->GetTimeSeconds();
    const auto At=GetActorTransform();
    auto Put=[&](int J,FVector Location,const FQuat& Turn){
        Plates[J]->SetRelativeLocationAndRotation(Location-FVector(0,0,88),Turn);
    };
    const double Gait=2.*UE_DOUBLE_PI*Stride;
    Lean=FMath::FInterpTo(Lean,FMath::Clamp(Speed/156.f,0.f,1.f),Delta,8.2f);
    Knelt=FMath::FInterpTo(Knelt,IsWorking?1.f:0.f,Delta,4.2f);
    const bool Pilot=(FieldRole?FieldRole:Vessel->Companion)==3;
    const bool FieldTask=IsWorking&&(FieldRole||Vessel->Mission==14);
    const float Crouch=Knelt*(FieldTask&&!Pilot?1.f:Vessel->Mission==12?.51f:.126f);
    const double Wave=FMath::Sin(FMath::Clamp(Salute/1.83f,0.f,1.f)*UE_DOUBLE_PI);
    const double Pulse=FMath::Sin(3.14*Now);
    const FVector To=At.InverseTransformPosition(Player.GetActorLocation()+FVector(0,0,58))-FVector(0,0,70);
    const double HeadYaw=To.Size2D()<446?FMath::Clamp(To.Rotation().Yaw,-52.,52.)*(1.-Knelt):0.;
    Look=FMath::FInterpTo(Look,float(HeadYaw*(1.-Lean*.91)),Delta,4.f);
    Nod=FMath::FInterpTo(Nod,float(Knelt*(FieldTask&&Pilot?21.:-17.)+2.14*Pulse),Delta,5.f);
    const auto CycleBlend=FMath::Clamp(double(Speed)/621.,0.,1.);
    const double Bob=1.87*FMath::Cos(2.*Gait)*Lean;
    const double Tilt=FMath::Sin(Gait+.81)*Lean;
    // The two leg links total 80 cm. In a resting expedition pose lift the
    // pelvis onto the lower supporting boot. Keep a soft knee on uneven ice.
    const double idle=FieldRole?(1.-Lean)*(1.-Knelt):0.;
    const double support=FMath::Clamp(double(FMath::Min(LegBase[0],LegBase[1])),-8.,10.);
    const double sway=idle*FMath::Sin(.986*Now+FieldRole*2.15);
    const FVector Hip(-Crouch*8.+idle*Wave*.92,2.81*Tilt+1.36*sway,
        87.1-Bob-3.82*Lean-28.*Crouch+.384*Pulse+idle*(2.03+support-.166*Pulse));
    FQuat Belt=FRotator(0,4.3*Lean*FMath::Cos(Gait),Tilt*1.61).Quaternion();
    const auto Chest=Hip+Belt.RotateVector(Socket[1]-Socket[0]);
    const double Turn=5.31*Lean*FMath::Cos(Gait);
    const FQuat Back=FRotator(-3.86*Lean-14.33*Crouch-.83*Pulse,-Turn+Look*.145,1.47*Tilt).Quaternion();
    Put(0,Hip,Belt);Put(1,Chest,Back);
    Put(2,Chest+Back.RotateVector(Socket[2]-Socket[1]),FRotator(Nod-8.84*Crouch,Look+1.58*FMath::Sin(Now*1.36),.82*Pulse).Quaternion());
    for(int S=0;S<2;S++){
        const int K=3+S*3;
        const double Sign=S?1.:-1.;
        const double F=FMath::Frac(double(Stride)+.5*S);
        // Stance is linear in travelled distance. The return stroke has
        // zero vertical velocity at contact. Probe under each boot separately.
        const double Swing=FMath::SmoothStep(.5,1.,F);
        const double Ext=F<.5?1.-4.*F:2.*Swing-1.;
        const double Lift=F>.5?FMath::Square(FMath::Sin((F-.5)*UE_DOUBLE_PI)):0.;
        const double FootX=Ext*Lean*(22.+8.*CycleBlend)+Sign*(2.3+17.*Crouch);
        FVector Goal(FootX,Sign*(12.3+2.7*Crouch),10.);
        const auto Sole=At.TransformPosition(Goal-FVector(0,0,88));
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(WatchBoot),false,this);
        Query.AddIgnoredActor(&Player);
        const bool Ground=GetWorld()->LineTraceSingleByChannel(Hit,Sole+FVector(0,0,32),Sole-FVector(0,0,63),ECC_Visibility,Query);
        FRotator GroundAngle=FRotator::ZeroRotator;float Z=0;
        if(Ground&&Hit.ImpactNormal.Z>.51){
            Z=float(FMath::Clamp(Hit.ImpactPoint.Z-Sole.Z+10.,-16.,19.));
            auto LocalUp=At.InverseTransformVectorNoScale(Hit.ImpactNormal);
            GroundAngle=FRotationMatrix::MakeFromZX(LocalUp,FVector::ForwardVector).Rotator();
        }
        LegBase[S]=FMath::FInterpTo(LegBase[S],Z,Delta,19.f);
        FootPitch[S]=FMath::FInterpTo(FootPitch[S],float(GroundAngle.Pitch),Delta,16.f);
        FootRoll[S]=FMath::FInterpTo(FootRoll[S],float(GroundAngle.Roll),Delta,16.f);
        Goal.Z+=LegBase[S]+Lift*Lean*(10.62+9.16*CycleBlend);
        const auto A=Hip+Belt.RotateVector(Socket[K]-Socket[0]);
        FVector D=Goal-A;
        const double Span=FMath::Clamp(D.Size(),9.,80.);
        const double Along=(Span*Span+41.*41.-39.*39.)/(2.*Span);
        D.Normalize();
        auto Axis=FVector::VectorPlaneProject(FVector(1,Sign*.112,0),D).GetSafeNormal();
        auto Joint=A+Along*D+FMath::Sqrt(FMath::Max(0.,1681.-Along*Along))*Axis;
        Put(K,A,FQuat::FindBetweenNormals((Socket[K+1]-Socket[K]).GetSafeNormal(),(Joint-A).GetSafeNormal()));
        Put(K+1,Joint,FQuat::FindBetweenNormals((Socket[K+2]-Socket[K+1]).GetSafeNormal(),(Goal-Joint).GetSafeNormal()));
        Put(K+2,Goal,FRotator(FootPitch[S]-Lift*14.*Lean,Sign*5.,FootRoll[S]).Quaternion());
        const int Arm=9+3*S;
        const bool Right=S==1;
        const double Up=Right?Wave:0.;
        const double Pump=FMath::Sin(Now*3.74+S*2.6)*Knelt;
        const double Counter=Sign*Lean*19.51*FMath::Cos(Gait);
        const double Work=Knelt*(FieldTask&&Pilot?(Right?74.:39.):Right?61.:43.);
        auto Shoulder=Chest+Back.RotateVector(Socket[Arm]-Socket[1]);
        auto Upper=FRotator(Counter+Work+Up*81.+Pump*5.,-Sign*Knelt*7.,Sign*(-2.-Up*15.)).Quaternion();
        auto Elbow=Shoulder+Upper.RotateVector(Socket[Arm+1]-Socket[Arm]);
        auto Lower=FRotator(Counter*.71+9.91*Lean+Work+Pump*13.+Up*(118.+sin(Now*9.)*11.),-Sign*Knelt*24.,Sign*(-3.+Up*18.)).Quaternion();
        auto Palm=Elbow+Lower.RotateVector(Socket[Arm+2]-Socket[Arm+1]);
        Put(Arm,Shoulder,Upper);Put(Arm+1,Elbow,Lower);
        Put(Arm+2,Palm,Lower*FRotator(5.*Knelt,Knelt*23.*Sign,Up*23.).Quaternion());
    }
}
