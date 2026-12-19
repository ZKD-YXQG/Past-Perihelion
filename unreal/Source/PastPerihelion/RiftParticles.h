#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// One translucent draw per layer. UV1 carries the atlas style and stable phase.
struct FPPBillboards {
    TArray<FVector> P;
    TArray<int32> I;
    TArray<FVector2D> UV,Aux;
    TArray<FColor> C;
    void Quad(FVector Center,FVector U,FVector V,FColor Color,int Style=0,double Seed=0){
        const int K=P.Num();
        P.Append({Center-U-V,Center+U-V,Center+U+V,Center-U+V});
        I.Append({K,K+1,K+2,K,K+2,K+3});
        UV.Append({{0,0},{1,0},{1,1},{0,1}});
        for(int j=0;j<4;j++){C.Add(Color);Aux.Add(FVector2D(Style,Seed));}
    }
    void Flush(UProceduralMeshComponent* Mesh){
        if(!Mesh)return;
        if(P.IsEmpty()){Mesh->ClearAllMeshSections();return;}
        const auto* Section=Mesh->GetProcMeshSection(0);
        if(!Section||Section->ProcVertexBuffer.Num()!=P.Num())Mesh->CreateMeshSection(0,P,I,{},UV,Aux,{}, {},C,{},false);
        else Mesh->UpdateMeshSection(0,P,{},UV,Aux,{}, {},C,{});
    }
};
