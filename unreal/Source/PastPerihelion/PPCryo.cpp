#include "PPShip.h"
#include "PPIndexedSurface.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void APPShip::BuildPods(){
    const FLinearColor Colors[]={{.27f,.38f,.46f},{3.4f,4.3f,4.9f},{.028f,.23f,.34f},{5.f,1.35f,.22f},{.17f,3.7f,4.1f}};
    struct FPanel { TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> I; };
    for(bool Terminal:{false}){
        TArray<uint8> Bytes;
        const FString Name=Terminal?TEXT("Terminal"):TEXT("Pod");
        const FString File=FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"));
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||!Bytes.Num()||Bytes.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Missing geometry %s"),*File);continue;
        }
        FPanel Panels[5];FPPIndexedSurface cache(Bytes.Num()/40);
        for(int32 Offset=0;Offset<Bytes.Num();Offset+=40){
            uint32 Slot;float Coords[9];
            FMemory::Memcpy(&Slot,Bytes.GetData()+Offset,4);
            FMemory::Memcpy(Coords,Bytes.GetData()+Offset+4,36);
            if(Slot>=5)continue;
            auto& P=Panels[Slot];
            FVector Points[3];
            for(int i=0;i<3;i++)Points[i]=FVector(Coords[3*i],Coords[3*i+1],Coords[3*i+2]);
            // The pole of each old berth cap has coincident export vertices.
            // Drop the zero-area face before reusing vertices across triangles.
            if(Points[0]==Points[1]||Points[1]==Points[2]||Points[0]==Points[2])continue;
            const FVector Normal=FVector::CrossProduct(Points[2]-Points[0],Points[1]-Points[0]).GetSafeNormal();
            for(const FVector& Point:Points){
                if(!cache.Emit(int32(Slot),Point,Normal,P.V,P.N,P.I))continue;
                const FVector Axis=Normal.GetAbs();
                P.UV.Add((Axis.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(Axis.X>Axis.Y?Point.Y:Point.X,-Point.Z))/195.);
            }
        }
        cache.Report(TEXT("Cryo"));
        for(int Index=0;Index<(Terminal?2:3);++Index){
            auto* Part=NewObject<UProceduralMeshComponent>(this);
            AddInstanceComponent(Part);Part->SetupAttachment(DeckRoot);
            Part->SetRelativeLocation(Terminal?(Index?FVector(366,193,128):FVector(-40,-262,125)):FVector(-340+Index*183,292,0));
            if(Terminal)Part->SetRelativeRotation(FRotator(0,Index?-90:180,0));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(true);
            for(int Slot=0;Slot<5;++Slot){
                auto& P=Panels[Slot];
                Part->CreateMeshSection(Slot,P.V,P.I,P.N,P.UV,TArray<FColor>(),{},false);
                auto* Mat=UMaterialInstanceDynamic::Create(Slot==4?Glow.Get():Alloy.Get(),this);
                Mat->SetVectorParameterValue(TEXT("Color"),Slot==4&&!Terminal&&Index!=1?FLinearColor(.75f,.14f,.02f):Colors[Slot]);
                Mat->SetScalarParameterValue(TEXT("Rough"),Slot==2?.18f:.78f);
                Mat->SetScalarParameterValue(TEXT("Metal"),Slot==2?.4f:.67f);
                Part->SetMaterial(Slot,Mat);
            }
            Part->RegisterComponent();
        }
        UE_LOG(LogTemp,Display,TEXT("FROST_MESH %s %d"),*Name,Bytes.Num()/40);
    }
}
// Analytically shaded sphere on the sky tangent plane. No mesh seam at the limb.
void APPShip::BuildGiant(){
    if(!Jovian)return;
    auto* Planet=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Planet);
    Giant=Planet;Planet->SetupAttachment(Firmament);
    Planet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Planet->SetCastShadow(false);
    Planet->SetTranslucentSortPriority(-50);
    const FVector Center(61500,-150000,71800);
    const FVector Forward=Center.GetSafeNormal();
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward).GetSafeNormal()*37210.;
    const FVector Up=FVector::CrossProduct(Forward,Right);
    Planet->SetRelativeLocation(Center);
    const TArray<FVector> V={-Right+Up,Right+Up,-Right-Up,Right-Up};
    const TArray<int32> Id={0,1,2,2,1,3};
    const TArray<FVector2D> UV={{0,0},{1,0},{0,1},{1,1}};
    Planet->CreateMeshSection(0,V,Id,{-Forward,-Forward,-Forward,-Forward},UV,{}, {},false);
    Planet->SetMaterial(0,Jovian);
    Planet->RegisterComponent();
}
