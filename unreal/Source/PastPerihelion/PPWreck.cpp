#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

void APPShip::BuildWreck(){
    const FLinearColor Paint[]={{.43f,.52f,.61f},{4.7f,5.2f,5.5f},{.55f,1.58f,2.15f},{7.f,1.48f,.13f},
        {4.f,.38f,.025f},{.78f,.91f,1.f},{.09f,.1f,.12f},{.22f,3.8f,5.f}};
    struct FBatch {TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Id;};
    FBatch Parts[8];
    FRandomStream Random(4473);
    for(int Kind=0;Kind<3;Kind++){
        const FString Name=Kind==0?TEXT("Wreck"):Kind==1?TEXT("Panel"):TEXT("Coupling");
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"))))||!Data.Num()||Data.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Exterior mesh missing %s"),*Name);continue;
        }
        const int Count=Kind==0?1:Kind==1?43:11;
        for(int Instance=0;Instance<Count;Instance++){
            FTransform Pose=FTransform::Identity;
            if(Kind){
                double X=Random.FRandRange(-6960,1960);
                double Y=Random.FRandRange(-3190,-1040);
                if(Instance%3==1)Y=Random.FRandRange(2530,4180);
                if(Instance%3==2){X=Random.FRandRange(-7100,-4740);Y=Random.FRandRange(-800,2920);}
                if(!(Kind==2&&Instance==0) && (FMath::Abs(X-1225)<420 || FVector::Dist2D(FVector(X,Y,0),Beacon())<470))continue;
                const double Size=Random.FRandRange(.37,1.57);
                Pose=FTransform(FRotator(Random.FRandRange(-21,21),Random.FRandRange(0,359),Random.FRandRange(-29,29)),FVector(X,Y,Height(X,Y)+(Kind==2?32:-9)*Size),FVector(Size));
            }
            if(Kind==2 && Instance==0)Pose=FTransform(FRotator(8,28,13),Beacon());
            for(int Offset=0;Offset<Data.Num();Offset+=40){
                uint32 Slot;float Coord[9];
                FMemory::Memcpy(&Slot,Data.GetData()+Offset,4);
                FMemory::Memcpy(Coord,Data.GetData()+Offset+4,36);
                if(Slot>=8)continue;
                auto& Section=Parts[Slot];
                FVector P[3];
                for(int i=0;i<3;i++)P[i]=Pose.TransformPosition(FVector(Coord[3*i],Coord[3*i+1],Coord[3*i+2]));
                const FVector Normal=FVector::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                if(Normal.IsNearlyZero())continue;
                for(const FVector& Point:P){
                    Section.Id.Add(Section.V.Add(Point));Section.N.Add(Normal);
                    const FVector A=Normal.GetAbs();
                    Section.UV.Add((A.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(A.X>A.Y?Point.Y:Point.X,-Point.Z))/387.);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("EXTERIOR %s faces=%d"),*Name,Data.Num()/40);
    }
    auto* Model=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Model);Model->SetupAttachment(RootComponent);
    Model->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Model->SetCollisionResponseToAllChannels(ECR_Block);
    Model->SetLightingChannels(true,true,false);
    Model->bUseComplexAsSimpleCollision=true;
    Model->SetCastShadow(true);
    for(int i=0;i<8;i++){
        auto& Part=Parts[i];
        auto* Mat=UMaterialInstanceDynamic::Create((i==4||i==7)?Glow.Get():i==5?Snow.Get():Alloy.Get(),this);
        Mat->SetVectorParameterValue(TEXT("Color"),Paint[i]);
        Mat->SetScalarParameterValue(TEXT("Rough"),.88f);
        Mat->SetScalarParameterValue(TEXT("Metal"),.51f);
        Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,TArray<FColor>(),{},i!=4 && i!=7);
        Model->SetMaterial(i,Mat);
    }
    Model->RegisterComponent();
    Shape(Cube,Beacon()+FVector(0,0,104),FVector(9,9,149),FLinearColor(.07f,.08f,.09f));
    auto* Signal=Shape(Cube,Beacon()+FVector(0,0,180),FVector(25,25,48),FLinearColor::White);
    auto* Light=UMaterialInstanceDynamic::Create(Glow,this);
    Light->SetVectorParameterValue(TEXT("Color"),FLinearColor(9,.64f,.04f));
    Signal->SetMaterial(0,Light);
    Lamp(Beacon()+FVector(0,0,165),FLinearColor(1,.26f,.045f),4400,430);
}

void APPShip::MountRover(ACharacter* Vehicle){
    const FLinearColor Paint[]={{.43f,.52f,.61f},{4.7f,5.2f,5.5f},{.55f,1.58f,2.15f},{7.f,1.48f,.13f},
        {4.f,.38f,.025f},{.78f,.91f,1.f},{.09f,.1f,.12f},{.22f,3.8f,5.f}};
    struct FBatch {TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Id;};
    FBatch Parts[8];

    {
        const FString Name=TEXT("Rover");
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"))))||!Data.Num()||Data.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Exterior mesh missing %s"),*Name);return;
        }
        {
            FTransform Pose=FTransform::Identity;
            for(int Offset=0;Offset<Data.Num();Offset+=40){
                uint32 Slot;float Coord[9];
                FMemory::Memcpy(&Slot,Data.GetData()+Offset,4);
                FMemory::Memcpy(Coord,Data.GetData()+Offset+4,36);
                if(Slot>=8)continue;
                auto& Section=Parts[Slot];
                FVector P[3];
                for(int i=0;i<3;i++)P[i]=Pose.TransformPosition(FVector(Coord[3*i],Coord[3*i+1],Coord[3*i+2]));
                const FVector Normal=FVector::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                if(Normal.IsNearlyZero())continue;
                for(const FVector& Point:P){
                    Section.Id.Add(Section.V.Add(Point));Section.N.Add(Normal);
                    const FVector A=Normal.GetAbs();
                    Section.UV.Add((A.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(A.X>A.Y?Point.Y:Point.X,-Point.Z))/92.);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("EXTERIOR %s faces=%d"),*Name,Data.Num()/40);
    }
    auto* Model=NewObject<UProceduralMeshComponent>(Vehicle);
    Vehicle->AddInstanceComponent(Model);Model->SetupAttachment(Vehicle->GetRootComponent());
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetCollisionResponseToAllChannels(ECR_Block);
    Model->SetLightingChannels(true,true,false);
    Model->bUseComplexAsSimpleCollision=true;
    Model->SetCastShadow(true);
    for(int i=0;i<8;i++){
        auto& Part=Parts[i];
        auto* Mat=UMaterialInstanceDynamic::Create((i==4||i==7)?Glow.Get():i==5?Snow.Get():Alloy.Get(),this);
        Mat->SetVectorParameterValue(TEXT("Color"),Paint[i]);
        Mat->SetScalarParameterValue(TEXT("Rough"),.88f);
        Mat->SetScalarParameterValue(TEXT("Metal"),.51f);
        Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,TArray<FColor>(),{},false);
        Model->SetMaterial(i,Mat);
    }
    Model->RegisterComponent();
}

