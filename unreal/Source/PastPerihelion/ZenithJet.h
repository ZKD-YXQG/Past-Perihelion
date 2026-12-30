// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
class APrismPawn;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Geometry is owned by the vessel actor. Only these transforms and the
// parameters of the shared optical model change during flight.
namespace ZenithJet {
using Mesh=UProceduralMeshComponent;
using Ink=UMaterialInstanceDynamic;
Mesh* Jacket(APrismPawn& owner,AActor* root,Ink* optical,FVector nozzle,FVector axis,
             double radius,int first,int count);
void Power(Mesh* jacket,Ink* optical,FVector eyeCM,double radius,float power,
           double lengthRadii,float seconds,float phase=0.f);
struct Thruster {
    Mesh* Shell=nullptr;
    Ink* Light=nullptr;
    double Radius=0.;
    void Install(APrismPawn& owner,AActor* root,FVector nozzle,FVector axis,double aperture,int kind);
    void Fire(FVector eye,float power,double lengthRadii,float seconds,float phase);
    void SetCentre(FVector pos);
};
}
