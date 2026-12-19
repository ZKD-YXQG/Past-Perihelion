#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RepairLoop.h"
#include "PPShip.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;
class UPointLightComponent;
class UCameraComponent;
class USceneComponent;

UCLASS()
class PASTPERIHELION_API APPShip : public AActor {
    GENERATED_BODY()
public:
    APPShip();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    int32 Target(const FVector& Eye,const FVector& Aim) const;
    const TCHAR* Objective() const;
    const TCHAR* Hint(int32 Id) const;
    void StopUse();
    void BeginUse(int32 Id);
    void UpdateUse(int32 Id,float Delta);
    void CheckCrossing(const FVector& Position);
    ERepairStage Stage() const {return Loop.Stage;}
    float Progress() const {return Work;}
    bool bMainPower=false;
    int32 Companion=0;
    void MountRover(ACharacter* Vehicle);
    void RestoreMain();
    float WindStrength() const {return .55f+.29f*FMath::Sin(StormClock*.47f)+.14f*FMath::Sin(StormClock*.97f);}
    void Weather(FVector Center,float Delta);
    static double Rift(double X,double Y);
    void CycleAirlock();
    bool bAirlock=false;
    bool bOutside=false;
    bool bSurveyed=false;
    static double Height(double X,double Y);
    static FVector Beacon(){return FVector(-1320,-2310,Height(-1320,-2310)+62);}
    float RangeToDoor(FVector P) const {return FVector::Dist2D(P,Position(1225,-370,0));}
    FString Message;
    float MessageUntil = 0;
    FVector Position(double X,double Y,double Z) const {return GetActorLocation()+FVector(X,Y,Z);}
private:
    FRepairLoop Loop;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TObjectPtr<UMaterialInterface> WallMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> FloorMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> RockMaterial;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hatch;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> GeneratorTarget;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HatchTarget;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> BusLamps;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Strips;
    UStaticMeshComponent* Shape(UStaticMesh* Mesh,FVector P,FVector Dimensions,FLinearColor Color,bool Solid=false);
    UPointLightComponent* Lamp(FVector P,FLinearColor Color,float Power,float Reach);
    void Tint(UStaticMeshComponent* Part,FLinearColor Color);
    void Effects();
    void BuildPods();
    void BuildSurface();
    void Scatter();
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Flurries;
    TArray<FVector> Flakes;
    float StormClock=0;
    float Gust=0;
    void BuildWreck();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> OuterDoor;
    UPROPERTY() TObjectPtr<USceneComponent> Firmament;
    float OuterLift=0;
    UPROPERTY() TObjectPtr<UMaterialInterface> Alloy;
    UPROPERTY() TObjectPtr<UMaterialInterface> Snow;
    UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
    UPROPERTY() TObjectPtr<UMaterialInterface> Sky;
    UPROPERTY() TObjectPtr<UMaterialInterface> Jovian;
    void BuildGiant();
    void Announce(const TCHAR* Text);
    int32 Working = 0;
    float Work = 0;
    float DoorLift = 0;
};

UCLASS()
class PASTPERIHELION_API APPPilot : public ACharacter {
    GENERATED_BODY()
public:
    APPPilot();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float Delta) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    int32 AimTarget() const;
    APPShip* Ship() const;
    enum class EWake : uint8 { Waiting, Male, Female };
    EWake Wake=EWake::Waiting;
    bool bClearView=false;
    bool bScanning=false;
    UPROPERTY() TObjectPtr<ACharacter> Rover;
    FVector ViewPosition() const {return Rover?Rover->GetActorLocation():GetActorLocation();}
    void Tool();
    void StopTool();
    void ToggleView();
    float Intro=0,Hold=0;
    int32 HeldAction=0,Pick=0;
    bool Ready()const{return Wake!=EWake::Waiting && Intro>=6.f;}
    bool Selecting()const;
    int32 Action()const;
    int32 Candidate(int32 Choice)const;
    void Touch();
    void Number(int32 Choice);
    void Answer();
    FVector2D TouchPos[10]{};
    FVector2D TouchStart[10]{};
    int32 Fingers[10]{};
    void WakeMale(); void WakeFemale();
    void Choose(EWake Who);
private:
    void Forward(float V); void Strafe(float V); void Turn(float V); void Look(float V);
    void PressUse(); void ReleaseUse(); void Replay();
    bool bHeld=false;
    UPROPERTY() TMap<FName,TObjectPtr<class USoundWave>> Clips;
    UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Beds;
    void Cue(FName Id,float Gain=1.f,float Pitch=1.f);
    void Mix(float Delta,const APPShip& Vessel);
    float StepDistance=0,LastCueTime=-10,RadioDelay=-1;
    int32 Foot=0;
    bool bLastOutside=false,bPowerCue=false;
    float CabinSeconds=12.f;
    void MixScore(float Delta,const APPShip& Vessel,float Duck);
    UPROPERTY() TObjectPtr<class USoundAttenuation> WorldSound;
    float BeaconWait=.8f,IceWait=9.f;

};

UCLASS()
class PASTPERIHELION_API APPHud : public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class PASTPERIHELION_API APPGameMode : public AGameModeBase {
    GENERATED_BODY()
public:
    APPGameMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    UPROPERTY() TObjectPtr<APPShip> Ship;
    UPROPERTY() TObjectPtr<AActor> Dock;
};
