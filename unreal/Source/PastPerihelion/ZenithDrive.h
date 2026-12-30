// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
class APrismPawn;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
namespace M11Art {struct Rig;}

// One mechanism for orbital checkout and the repaired liner. Actors own the
// components, and the components retain their material instances.
struct FZenithDrive {
    using Panel=UProceduralMeshComponent;
    using Alloy=UMaterialInstanceDynamic;
    struct Bank {
        Panel *Vanes[16]={},*Rotor=nullptr;
        Alloy* Finish=nullptr;
        float Stroke=0.f,Temperature=0.f;
    } Motor[6];
    Panel *Dorsal=nullptr,*Doors[17]={},*Mounts[6]={};
    Alloy* Deck=nullptr;
    bool Installed=false,Hidden=false;
    float Heat=0.f,Clock=0.f;
    void Build(APrismPawn& owner,AActor* parent,const M11Art::Rig* available=nullptr);
    void Advance(float dt,const float (&input)[6],bool glass=false,float atmosphere=0.f,
                 FVector sunlight=FVector(-.095,-.936,.429));
    void ClearTransient();
};
