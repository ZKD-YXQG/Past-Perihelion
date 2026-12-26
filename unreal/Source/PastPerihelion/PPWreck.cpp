#include "PPShip.h"
#include "PPIndexedSurface.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace {
UMaterialInstanceDynamic* Plating(APPShip* Ship,UMaterialInterface* Base,UMaterialInterface* Glow,UMaterialInterface* Snow,int i){
    static const FLinearColor Pigment[]={
        {.083f,.119f,.138f},{.76f,.79f,.76f},{.095f,.204f,.243f},{.969f,.261f,.042f},
        {9,.48f,.018f},{.94f,1.,1.},{.024f,.033f,.039f},{.36f,3.8f,5.6f},
        {.313f,.379f,.413f},{.56f,.092f,.028f},{5.8f,3.38f,1.31f},{.044f,.112f,.158f}};
    auto* Mat=UMaterialInstanceDynamic::Create(i==4||i==7||i==10?Glow:i==5?Snow:Base,Ship);
    Mat->SetVectorParameterValue(TEXT("Color"),Pigment[i]);
    Mat->SetScalarParameterValue(TEXT("Metal"),i==0||i==6?.73f:i==11?.54f:.29f);
    Mat->SetScalarParameterValue(TEXT("Rough"),i==11?.21f:i==1?.59f:.83f);
    return Mat;
}
}
void APPShip::BuildWreck(){
    struct FBatch {TArray<FColor> Climate;TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Id;};
    FBatch Parts[12];
    FRandomStream Random(4473);
    for(int Kind=0;Kind<4;Kind++){
        const FString Name=Kind==0?TEXT("ArkGround"):Kind==1?TEXT("Panel"):Kind==2?TEXT("Coupling"):TEXT("SiteSail");
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"))))||!Data.Num()||Data.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Exterior mesh missing %s"),*Name);continue;
        }
        const int Count=Kind==0?1:Kind==1?43:Kind==2?11:8;
        for(int Instance=0;Instance<Count;Instance++){
            FTransform Pose=FTransform::Identity;
            if(Kind){
                double X=Random.FRandRange(-17600,8130);
                double Y=Random.FRandRange(-9580,-1290);
                if(Instance%3==1)Y=Random.FRandRange(8240,10750);
                if(Instance%3==2){X=Random.FRandRange(-28100,-12800);Y=Random.FRandRange(-6400,8200);}
                if(!(Kind==2&&Instance==0) && (NearSurvey(X,Y) || FMath::Abs(X-1225)<938 || FVector::Dist2D(FVector(X,Y,0),Beacon())<470))continue;
                const double Size=Random.FRandRange(.37,1.57);
                Pose=FTransform(FRotator(Random.FRandRange(-21,21),Random.FRandRange(0,359),Random.FRandRange(-29,29)),FVector(X,Y,Height(X,Y)+(Kind==2?32:-9)*Size),FVector(Size));
            }
            if(Kind==3){
                double X=-22813-2408*(Instance%4)+Random.FRandRange(-490,390);
                double Y=-6169-(Instance/4)*4402+Random.FRandRange(-1470,2010);
                Pose=FTransform(FRotator(Random.FRandRange(-23,13),-20+Instance*27,17-Instance*4),FVector(X,Y,Height(X,Y)-47));
            }
            if(Kind==2 && Instance==0)Pose=FTransform(FRotator(8,28,13),Beacon());
            FPPIndexedSurface cache(Data.Num()/40);
            for(int Offset=0;Offset<Data.Num();Offset+=40){
                uint32 Slot;float Coord[9];
                FMemory::Memcpy(&Slot,Data.GetData()+Offset,4);
                FMemory::Memcpy(Coord,Data.GetData()+Offset+4,36);
                if(Slot>=12)continue;
                auto& Section=Parts[Slot];
                FVector P[3];
                for(int i=0;i<3;i++)P[i]=Pose.TransformPosition(FVector(Coord[3*i],Coord[3*i+1],Coord[3*i+2]));
                const FVector Normal=FVector::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                if(Normal.IsNearlyZero())continue;
                for(const FVector& Point:P){
                    if(!cache.Emit(int32(Slot),Point,Normal,Section.V,Section.N,Section.Id))continue;
                    // Vertex channels carry abrasion, deposited snow and heat damage.
                    // Screen-space or moving textures would crawl during the descent.
                    const FVector HullPoint=ToDeck(Point)+FVector(0,-4540,190);
                    const double FireRadius=FVector::Dist(HullPoint,{-11100,-3940,380});
                    const double Scorch=1.-FMath::SmoothStep(1440.,4140.,FireRadius);
                    const double Frost=FMath::SmoothStep(.36,.978,Normal.Z)*FMath::SmoothStep(0.,206.,Point.Z+97.);
                    const double Impact=1.-FMath::SmoothStep(-282.,1039.,Point.Z);
                    const double Tear=1.-FMath::SmoothStep(211.,942.,FVector::Dist(Point,{1221,-620,337}));
                    Section.Climate.Add(FColor(uint8(242*FMath::Max(Impact,Tear)),uint8(Frost*245),uint8(Scorch*255),255));
                    const FVector A=Normal.GetAbs();
                    Section.UV.Add((A.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(A.X>A.Y?Point.Y:Point.X,-Point.Z))/387.);
                }
            }
            cache.Report(*Name);
        }
        UE_LOG(LogTemp,Display,TEXT("EXTERIOR %s faces=%d"),*Name,Data.Num()/40);
    }
    auto* Model=NewObject<UProceduralMeshComponent>(this);
    WreckSkin=Model;AddInstanceComponent(Model);Model->SetupAttachment(RootComponent);
    Model->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Model->SetCollisionResponseToAllChannels(ECR_Block);
    Model->SetLightingChannels(true,true,false);
    Model->bUseComplexAsSimpleCollision=true;
    Model->SetCastShadow(true);
    for(int i=0;i<12;i++){
        auto& Part=Parts[i];
        if(!Part.V.Num())continue;
        auto* Mat=Plating(this,HullSkin,Glow,Snow,i);
        if(i!=4&&i!=7&&i!=10&&i!=5)Mat->SetScalarParameterValue(TEXT("Exposure"),1.f);
        Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,Part.Climate,{},i!=4 && i!=7);
        Model->SetMaterial(i,Mat);
    }
    Model->RegisterComponent();
    // The battered outer service layer uses its own centimetre basis. Decorative
    // hardware must not create snagging collision on the torn airlock.
#if !PLATFORM_ANDROID && !(defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    MountModel(this,TEXT("SiteScars"));
#endif
    Shape(Cube,Beacon()+FVector(0,0,104),FVector(9,9,149),FLinearColor(.07f,.08f,.09f));
    auto* Signal=Shape(Cube,Beacon()+FVector(0,0,180),FVector(25,25,48),FLinearColor::White);
    auto* Light=UMaterialInstanceDynamic::Create(Glow,this);
    Light->SetVectorParameterValue(TEXT("Color"),FLinearColor(9,.64f,.04f));
    Signal->SetMaterial(0,Light);
    Lamp(Beacon()+FVector(0,0,165),FLinearColor(1,.26f,.045f),4400,430);
}

UProceduralMeshComponent* APPShip::MountModel(AActor* Vehicle,FString Name,int32 Suit){
    const FLinearColor Paint[]={{.43f,.52f,.61f},{4.7f,5.2f,5.5f},{.55f,1.58f,2.15f},{7.f,1.48f,.13f},
        {4.f,.38f,.025f},{.78f,.91f,1.f},{.09f,.1f,.12f},{.22f,3.8f,5.f}};
    struct FBatch {TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Id;};
    FBatch Parts[12];
    const bool IsArk=Name==TEXT("ArkFlight")||Name.StartsWith(TEXT("Site"));
    {

        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"))))||!Data.Num()||Data.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Exterior mesh missing %s"),*Name);return nullptr;
        }
        {
            FTransform Pose=FTransform::Identity;
            FPPIndexedSurface cache(Data.Num()/40);
            for(int Offset=0;Offset<Data.Num();Offset+=40){
                uint32 Slot;float Coord[9];
                FMemory::Memcpy(&Slot,Data.GetData()+Offset,4);
                FMemory::Memcpy(Coord,Data.GetData()+Offset+4,36);
                if(Slot>=12)continue;
                auto& Section=Parts[Slot];
                FVector P[3];
                for(int i=0;i<3;i++)P[i]=Pose.TransformPosition(FVector(Coord[3*i],Coord[3*i+1],Coord[3*i+2]));
                const FVector Normal=FVector::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                if(Normal.IsNearlyZero())continue;
                for(const FVector& Point:P){
                    if(!cache.Emit(int32(Slot),Point,Normal,Section.V,Section.N,Section.Id))continue;
                    const FVector A=Normal.GetAbs();
                    Section.UV.Add((A.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(A.X>A.Y?Point.Y:Point.X,-Point.Z))/(IsArk?387.:92.));
                }
            }
            cache.Report(*Name);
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
    for(int i=0;i<12;i++){
        auto& Part=Parts[i];
        if(!Part.V.Num())continue;
        if(IsArk){
            auto* Mat=Plating(this,HullSkin,Glow,Snow,i);
            Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,TArray<FColor>(),{},false);
            Model->SetMaterial(i,Mat);continue;
        }
        if(i>=8)continue;
        auto* Mat=UMaterialInstanceDynamic::Create((i==4||i==7)?Glow.Get():i==5?Snow.Get():Alloy.Get(),this);
        Mat->SetVectorParameterValue(TEXT("Color"),Paint[i]);
        Mat->SetScalarParameterValue(TEXT("Rough"),.88f);
        Mat->SetScalarParameterValue(TEXT("Metal"),.51f);
        if(Suit && i==3)Mat->SetVectorParameterValue(TEXT("Color"),Suit==1?FLinearColor(6,1.35f,.19f):Suit==2?FLinearColor(.15f,3.8f,2.2f):FLinearColor(.24f,1.7f,5));
        if(Suit && i==6)Mat->SetScalarParameterValue(TEXT("Rough"),.16f);
        Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,TArray<FColor>(),{},false);
        Model->SetMaterial(i,Mat);
    }
    Model->RegisterComponent();return Model;
}
