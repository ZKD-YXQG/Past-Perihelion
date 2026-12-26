#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "VigilCrew.generated.h"

class APPShip;
class APPPilot;
class UProceduralMeshComponent;

UCLASS()
class PASTPERIHELION_API AVigilCrew final : public ACharacter {
    GENERATED_BODY()
public:
    AVigilCrew();
    void Fit(APPShip* Craft,int32 Profession,bool FieldRoot=false);
    void Expedition(AActor& Eye,float Dt,float Advance,bool Work);
    int32 FieldRole=0;
    void Escort(APPPilot* Player,float Delta);
    void StandBy(bool On);
    void Assign(bool On);
    void Recover(FVector Where);
    bool Stationed=false;
    bool Ordered=false;
    bool IsWorking=false;
    float Travelled=0,Stranded=0,Salute=0,Knelt=0;
    int32 Treads=0;
    TArray<FVector> PathTaken;
    FVector Anchor()const;
private:
    UPROPERTY() TObjectPtr<APPShip> Vessel;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Plates;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Hood;
    FVector Socket[15]{};
    FVector LastPoint=FVector::ZeroVector;
    float Twist=0,Lean=0,Look=0,Nod=0,Stride=0,Travel=0,Reach=0;
    float LastHeel=0,Heading=0;
    float LegBase[2]{};
    float FootPitch[2]{},FootRoll[2]{};
    int32 Sector=0;
    void Pose(AActor& Player,float Delta,float Speed);
    bool Clear(FVector From,FVector To)const;
    void Steer(APPPilot& Player,float Delta);
};
