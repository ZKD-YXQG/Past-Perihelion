#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class UProceduralMeshComponent;
class APPShip;

// Cells are convex prisms cut by closest-seed bisectors. They remain kinematic
// until the stress front severs their bonds. Chaos owns all free-flight motion.
struct FRiftBreak {
    struct FCell {
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        FVector Offset;
        FQuat RestRotation=FQuat::Identity;
        float Mass=0.f;
        float Yield=0.f;
        float Delay=-1.f;
        float Strength=0.f;
        FVector Launch=FVector::ZeroVector;
        bool Released=false;
    };
    TArray<FCell> Cells;
    FString Label;
    float Age=0;
    bool Fired=false;
    int32 Freed=0;
    int32 UnderPhysics=0;
    void Form(APPShip& Ship,const TCHAR* Id,const FTransform& Frame,FVector2D Half,
        double Depth,int32 Count,int32 Seed,bool Ice,bool Blocks=false);
    void Solar(APPShip& Ship,const FTransform& Frame);
    void Move(const FTransform& Frame);
    void Strike(FVector Contact,FVector Inherited,FVector Outgoing,double Radius,double Speed);
    void Advance(float Delta);
    void Show(bool Visible);
    void Clear();
};
