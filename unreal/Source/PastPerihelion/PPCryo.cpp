#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void APPShip::BuildPods(){
    const FLinearColor Colors[]={{.27f,.38f,.46f},{3.4f,4.3f,4.9f},{.028f,.23f,.34f},{5.f,1.35f,.22f},{.17f,3.7f,4.1f}};
    struct FPanel { TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> I; };
    for(bool Terminal:{false,true}){
        TArray<uint8> Bytes;
        const FString Name=Terminal?TEXT("Terminal"):TEXT("Pod");
        const FString File=FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"));
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||!Bytes.Num()||Bytes.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Missing geometry %s"),*File);continue;
        }
        FPanel Panels[5];
        for(int32 Offset=0;Offset<Bytes.Num();Offset+=40){
            uint32 Slot;float Coords[9];
            FMemory::Memcpy(&Slot,Bytes.GetData()+Offset,4);
            FMemory::Memcpy(Coords,Bytes.GetData()+Offset+4,36);
            if(Slot>=5)continue;
            auto& P=Panels[Slot];
            FVector Points[3];
            for(int i=0;i<3;i++)Points[i]=FVector(Coords[3*i],Coords[3*i+1],Coords[3*i+2]);
            const FVector Normal=FVector::CrossProduct(Points[2]-Points[0],Points[1]-Points[0]).GetSafeNormal();
            for(const FVector& Point:Points){
                P.I.Add(P.V.Add(Point));P.N.Add(Normal);
                const FVector Axis=Normal.GetAbs();
                P.UV.Add((Axis.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(Axis.X>Axis.Y?Point.Y:Point.X,-Point.Z))/195.);
            }
        }
        for(int Index=0;Index<(Terminal?2:3);++Index){
            auto* Part=NewObject<UProceduralMeshComponent>(this);
            AddInstanceComponent(Part);Part->SetupAttachment(RootComponent);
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
// Shared latitude boundaries keep the cloud bands on a single spherical surface.
void APPShip::BuildGiant(){
    auto* Planet=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Planet);
    Planet->SetupAttachment(Firmament);
    Planet->SetRelativeLocation(FVector(69500,-150000,16400));
    Planet->SetRelativeRotation(FRotator(-13,0,9));
    Planet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Planet->SetCastShadow(false);
    const FLinearColor Palette[]={{.06f,.17f,.36f},{.115f,.33f,.60f},{.21f,.46f,.64f},{.43f,.63f,.74f}};
    constexpr int Rows=100,Columns=128;
    for(int Slot=0;Slot<4;Slot++){
        TArray<FVector> V,N;
        TArray<int32> I;
        TArray<FColor> Clouds;
        for(int Row=0;Row<Rows;Row++){
            const double Swirl=FMath::Sin(Row*.37)+.39*FMath::Cos(Row*1.73)+.16*FMath::Sin(Row*2.56);
            const int Shade=Swirl<-.84?0:Swirl<.22?1:Swirl<.96?2:3;
            if(Shade!=Slot)continue;
            const int Start=V.Num();
            for(int Col=0;Col<=Columns;Col++){
                const double L=2.*UE_DOUBLE_PI*Col/Columns;
                for(int J=0;J<2;J++){
                    const double A=UE_DOUBLE_PI*((Row+J)/double(Rows)-.5);
                    const double B=A+.013*FMath::Cos(A)*FMath::Sin(7*L+5*A+.65*FMath::Sin(4*L+13*A));
                    const FVector Normal(FMath::Cos(B)*FMath::Cos(L),FMath::Cos(B)*FMath::Sin(L),FMath::Sin(B));
                    const float Light=FMath::Clamp(.21f+float(FVector::DotProduct(Normal,FVector(-.68,.49,.53))),.10f,1.05f);
                    Clouds.Add((Palette[Slot]*Light+FLinearColor(.012f,.038f,.065f)).ToFColor(false));
                    N.Add(Normal);V.Add(Normal*18550.);
                }
                if(Col){
                    const int K=Start+2*(Col-1);
                    I.Append({K,K+1,K+2,K+2,K+1,K+3});
                }
            }
        }
        Planet->CreateMeshSection(Slot,V,I,N,{},Clouds,{},false);


        Planet->SetMaterial(Slot,Sky);
    }
    Planet->RegisterComponent();
}



