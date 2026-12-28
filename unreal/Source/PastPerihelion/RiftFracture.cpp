#include "RiftFracture.h"
#include "KeplerWing.h"
#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void APPShip::ShardHit(UPrimitiveComponent* HitPart,AActor* Other,UPrimitiveComponent* OtherPart,FVector Impulse,const FHitResult& Contact){
    const float Time=GetWorld()->GetTimeSeconds();
    if((!Seal.Fired&&!ValveIce.Fired&&!FrostLock.Fired) || Time<NextShard || !HitPart || !OtherPart || OtherPart->IsSimulatingPhysics())return;
    const float Speed=Impulse.Size()/FMath::Max(1.f,HitPart->GetMass());
    if(Speed<127.f)return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(auto* Pilot=PC?Cast<APPPilot>(PC->GetPawn()):nullptr){
        Pilot->IceContact(Contact.ImpactPoint,Speed);
        NextShard=Time+(Speed<389.f?.225f:.117f);
        ++ShardSounds;
    }
}

namespace {
using Poly=TArray<FVector2D>;
// Clip P by dot(x-mid,axis) <= 0. Duplicate, coincident vertices are discarded.
Poly CutCell(const Poly& P,const FVector2D& Mid,const FVector2D& Axis){
    Poly Q;
    for(int32 j=0;j<P.Num();++j){
        const FVector2D A=P[j],B=P[(j+1)%P.Num()];
        const double da=(A-Mid)|Axis, db=(B-Mid)|Axis;
        if(da<=0.)Q.Add(A);
        if((da<0.&&db>0.)||(da>0.&&db<0.))Q.Add(A+(B-A)*(da/(da-db)));
    }
    return Q;
}
}
void FRiftBreak::Form(APPShip& Ship,const TCHAR* Id,const FTransform& Frame,FVector2D Half,
    double Depth,int32 Count,int32 Seed,bool Ice,bool Blocks){
    Clear();Label=Id;
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    Count=FMath::Max(10,Count*2/3);
#endif
    FRandomStream Random(Seed);
    Poly Sites;
    for(int i=0;i<Count;++i){
        double Best=-1;
        FVector2D Pick(0,0);
        for(int k=0;k<5;++k){
            FVector2D Sample(Half.X*Random.FRandRange(-.98f,.98f),Half.Y*Random.FRandRange(-.98f,.98f));
            double D=MAX_dbl;
            for(auto& S:Sites)D=FMath::Min(D,(Sample-S).SizeSquared());
            if(D>Best){Best=D;Pick=Sample;}
        }
        Sites.Add(Pick);
    }
    for(int i=0;i<Count;++i){
        Poly P={{-Half.X,-Half.Y},{Half.X,-Half.Y},{Half.X,Half.Y},{-Half.X,Half.Y}};
        for(int k=0;k<Count && P.Num()>=3;++k)
            if(i!=k)P=CutCell(P,.5*(Sites[i]+Sites[k]),Sites[k]-Sites[i]);
        const int N=P.Num();if(N<3)continue;
        double Area=0;FVector2D Center(0,0);
        for(int j=0;j<N;++j){
            const FVector2D A=P[j],B=P[(j+1)%N];
            const double Cross=A.X*B.Y-A.Y*B.X;Area+=Cross;Center+=Cross*(A+B);
        }
        if(Area<4.)continue;
        Center/=3.*Area;Area*=.5;
        const FVector Offset(Center.X,Center.Y,0.);
        const double Gauge=Depth*Random.FRandRange(.76f,1.22f);
        auto* M=NewObject<UProceduralMeshComponent>(&Ship);
        Ship.AddInstanceComponent(M);M->SetMobility(EComponentMobility::Movable);
        M->SetWorldLocationAndRotation(Frame.TransformPosition(Offset),Frame.GetRotation());
        M->SetCastShadow(true);M->SetLightingChannels(true,true,false);
        M->SetGenerateOverlapEvents(false);
        M->bUseComplexAsSimpleCollision=false;
        M->SetCollisionObjectType(ECC_PhysicsBody);
        M->SetCollisionResponseToAllChannels(ECR_Block);
        M->SetCollisionResponseToChannel(ECC_Pawn,Blocks?ECR_Block:ECR_Ignore);
        M->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
        M->SetCollisionEnabled(Blocks?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        TArray<FVector> ShardPoints,Pos,Normal;
        TArray<int32> Tris;
        TArray<FVector2D> UV;
        for(double Sign:{-.5,.5})for(const auto& V:P)
            ShardPoints.Add(FVector(V.X-Center.X,V.Y-Center.Y,Gauge*Sign)*.986);
        auto Tri=[&](int a,int b,int c){
            FVector Norm=((ShardPoints[b]-ShardPoints[a])^(ShardPoints[c]-ShardPoints[a])).GetSafeNormal();
            for(auto index:{c,b,a}){
                FVector V=ShardPoints[index];
                Tris.Add(Pos.Add(V));Normal.Add(Norm);
                UV.Add(FVector2D(V.X+Offset.X,V.Y+Offset.Y+V.Z*.57)/291.);
            }
        };
        for(int j=1;j<N-1;++j){Tri(0,j+1,j);Tri(N,N+j,N+j+1);}
        for(int j=0;j<N;++j){const int k=(j+1)%N;Tri(j,k,k+N);Tri(j,k+N,j+N);}
        M->CreateMeshSection(0,Pos,Tris,Normal,UV,TArray<FColor>(),{},false);
        M->AddCollisionConvexMesh(ShardPoints);
        if(Ice)M->SetMaterial(0,i%5==1?Ship.Snowfield.Get():Ship.Ice.Get());
        else {
            auto* Material=UMaterialInstanceDynamic::Create(Ship.HullSkin,&Ship);
            Material->SetVectorParameterValue(TEXT("Color"),i%7==1?FLinearColor(.78f,.154f,.023f):FLinearColor(.26f,.33f,.39f));
            M->SetMaterial(0,Material);
        }
        if(Blocks){
            M->SetNotifyRigidBodyCollision(true);
            M->OnComponentHit.AddDynamic(&Ship,&APPShip::ShardHit);
        }
        M->RegisterComponent();
        const float Kg=FMath::Clamp(float(Area*Gauge*(Ice?.00072:.00023)),1.2f,18500.f);
        M->SetMassOverrideInKg(NAME_None,Kg,true);
        FCell& Cell=Cells.AddDefaulted_GetRef();
        Cell.Mesh=M;Cell.Offset=Offset;Cell.Mass=Kg;
        Cell.Yield=Random.FRandRange(.54f,1.08f)*(Ice?1.f:1.13f);
    }
}
void FRiftBreak::Solar(APPShip& Ship,const FTransform& Frame){
    Clear();Label=TEXT("Solar");
    // Hinge positions match the three collector banks in Asteria.
    // The six inboard panels and root members stay on the primary structure.
    for(int lane=0;lane<3;lane++)for(int j=lane+1;j<8;j++){
        auto* M=Ship.MountModel(&Ship,TEXT("SiteSail"));
        if(!M)continue;
        M->bUseComplexAsSimpleCollision=false;
        M->SetCollisionObjectType(ECC_PhysicsBody);
        M->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
        M->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
        M->SetGenerateOverlapEvents(false);
        TArray<FVector> Prism;
        for(double X:{-817.,817.})for(double Y:{-654.,654.})for(double Z:{-76.,128.})Prism.Add(FVector(X+.4978*Y,Y,Z));
        M->AddCollisionConvexMesh(Prism);
        FCell& C=Cells.AddDefaulted_GetRef();
        C.Mesh=M;C.Offset=KeplerWing::FromRoot(lane,j);
        C.RestRotation=KeplerWing::Roll(lane);
        C.Mass=1858.f+lane*107.f;C.Yield=.68f+j*.038f;
    }
    Move(Frame);
}
void FRiftBreak::Move(const FTransform& Frame){
    for(auto& C:Cells)if(!C.Released && C.Mesh.IsValid())
        C.Mesh->SetWorldLocationAndRotation(Frame.TransformPosition(C.Offset),Frame.GetRotation()*C.RestRotation,false,nullptr,ETeleportType::TeleportPhysics);
}
void FRiftBreak::Strike(FVector Contact,FVector Inherited,FVector Outgoing,double Radius,double Speed){
    if(Fired)return;
    Age=0;Fired=true;
    // Impact is evaluated in the actual pose, not by shard index. Pressure and
    // crack propagation diminish with distance. Outer cells can stay attached.
    for(auto& C:Cells){
        if(!C.Mesh.IsValid())continue;
        const FVector Delta=C.Mesh->GetComponentLocation()-Contact;
        const double D=Delta.Size();
        const double Energy=FMath::Square(Speed/620.)/(1.+5.*FMath::Square(D/Radius));
        if(Energy<C.Yield)continue;
        C.Delay=float(D/(Speed*3.35));
        C.Strength=float(Speed*FMath::Clamp(1.-.59*D/Radius,.22,1.)/FMath::Sqrt(C.Yield));
        const FVector Direction=(Outgoing.GetSafeNormal()+Delta.GetSafeNormal()*.81).GetSafeNormal();
        C.Launch=Inherited+Direction*C.Strength;
    }
    UE_LOG(LogTemp,Display,TEXT("RIFT_IMPACT %s cells=%d speed=%.0f"),*Label,Cells.Num(),Speed);
}
void FRiftBreak::Advance(float Delta){
    if(!Fired)return;
    Age+=Delta;
    for(auto& C:Cells){
        if(C.Released||C.Delay<0||C.Delay>Age||!C.Mesh.IsValid())continue;
        auto* M=C.Mesh.Get();C.Released=true;++Freed;
        M->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
        M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        M->SetMassOverrideInKg(NAME_None,C.Mass,true);
        M->SetLinearDamping(Label==TEXT("Solar")?.052f:.24f);M->SetAngularDamping(.52f);
        M->SetUseCCD(true);M->SetSimulatePhysics(true);
        if(M->IsSimulatingPhysics())++UnderPhysics;
        const FVector Lever=M->GetComponentQuat().RotateVector(FVector(.16,-.1,.061)*M->Bounds.SphereRadius);
        // The offset from the centre of mass supplies torque, including for a grazing strike.
        M->SetPhysicsLinearVelocity(C.Launch*.86);
        M->AddImpulseAtLocation(C.Mass*C.Launch*.14,M->GetCenterOfMass()+Lever);
    }
    if(Age>=.85f && Age-Delta<.85f)
        UE_LOG(LogTemp,Display,TEXT("RIFT_CHAOS %s released=%d simulating=%d total=%d"),*Label,Freed,UnderPhysics,Cells.Num());
}
void FRiftBreak::Show(bool Visible){
    for(auto& C:Cells)if(C.Mesh.IsValid())C.Mesh->SetVisibility(Visible);
}
void FRiftBreak::Clear(){
    for(auto& C:Cells)if(C.Mesh.IsValid())C.Mesh->DestroyComponent();
    Cells.Reset();Freed=0;UnderPhysics=0;Age=0;Fired=false;
}
