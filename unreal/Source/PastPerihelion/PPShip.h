#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RepairLoop.h"
#include "ColdCircuit.h"
#include "GameFramework/SaveGame.h"
#include "RiftFracture.h"
#include "PPText.h"
#include "PPShip.generated.h"

USTRUCT()
struct FTraverse {
    GENERATED_BODY()
    // 0 tripped, 1 isolated, 2 jumper kit in hand, 3 reserve latched.
    UPROPERTY() int32 Aux=0;
    UPROPERTY() int32 Links=0;
    UPROPERTY() int32 Pressure=86;
    UPROPERTY() int32 History=0;
    // 0 untouched, 1/2 surveyed fracture faces, 3 lifted, 4 carrier recovered.
    UPROPERTY() int32 Carrier=0;
    UPROPERTY() bool Suit=false;
    UPROPERTY() bool Uplink=false;
    UPROPERTY() bool Cell=false;
    UPROPERTY() bool Mast=false;
    UPROPERTY() bool Cache=false;
    UPROPERTY() int32 Shunt=0;
    UPROPERTY() int32 Records=0;
    UPROPERTY() int32 Grid=6;
    UPROPERTY() int32 Drive=0;
    UPROPERTY() int32 Pipes=0;
    int Fitting(int i)const{
        static const int Shape[]={3,3,3,6,5,3,6,5,9,5,3,10};
        const int Turns=(Pipes>>(i*2))&3;
        return ((Shape[i]<<Turns)|(Shape[i]>>(4-Turns)))&15;
    }
    void Twist(int i){
        int n=2*i;
        Pipes=(Pipes&~(3<<n))|((((Pipes>>n)+1)&3)<<n);
    }
    int Flow()const{
        if(!(Fitting(4)&8))return 0;
        int Seen=1<<4;
        for(int j=0;j<12;j++){
            int Last=Seen;
            for(int i=0;i<12;i++)if(Seen&(1<<i)){
                int Mask=Fitting(i);
                if(i>=4 && (Mask&1) && (Fitting(i-4)&4))Seen|=1<<(i-4);
                if(i%4<3 && (Mask&2) && (Fitting(i+1)&8))Seen|=1<<(i+1);
                if(i<8 && (Mask&4) && (Fitting(i+4)&1))Seen|=1<<(i+4);
                if(i%4>0 && (Mask&8) && (Fitting(i-1)&2))Seen|=1<<(i-1);
            }
            if(Last==Seen)break;
        }
        return Seen;
    }
    bool Cooled()const{return (Flow()&(1<<7))&&(Fitting(7)&2);}
    UPROPERTY() FIntVector Phase=FIntVector(3,0,1);
    UPROPERTY() float Heat=100;
    int32 Count()const{return (Records&1)+((Records>>1)&1)+((Records>>2)&1)+((Records>>3)&1);}
    static FIntVector Goal(){return {1,3,0};}
    void Tune(int i){
        Phase[i]=(Phase[i]+1)%4;
        if(i<2)Phase[i+1]=(Phase[i+1]+1)%4;
    }
    static FIntPoint Load(int i){
        static const FIntPoint Pair[]={{2,1},{3,0},{1,3},{0,2},{3,2}};
        return Pair[i];
    }
    FIntPoint Total()const{
        FIntPoint Sum(0,0);
        for(int i=0;i<5;++i)if(Grid&(1<<i))Sum+=Load(i);
        return Sum;
    }
    bool Validate()const{
        return Carrier>=0 && Carrier<=4 && PPCold::Valid(Aux,Links,Pressure,History) && Drive>=0 && Drive<=5 && Pipes>=0 && Pipes<0x1000000 && Shunt>=0 && Shunt<=2 && Records>=0 && Records<16 && Grid>=0 && Grid<32 &&
            Phase.GetMin()>=0 && Phase.GetMax()<4 && FMath::IsFinite(Heat) && Heat>=0 && Heat<=100;
    }
};

UCLASS()
class UPPLogbook : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY() int32 Schema=6;
    UPROPERTY() int32 Allocation=0;
    UPROPERTY() int32 MedicalPins=0;
    UPROPERTY() bool WaitHere=false;
    UPROPERTY() bool HasPartner=false;
    UPROPERTY() FVector PartnerLocal=FVector::ZeroVector;
    UPROPERTY() TArray<FVector> ReturnPath;
    UPROPERTY() float FieldJob=0;
    UPROPERTY() FTraverse Trail;
    UPROPERTY() int32 Hero=0;
    UPROPERTY() int32 Stage=0;
    UPROPERTY() int32 Crew=0;
    UPROPERTY() int32 Progress=0;
    UPROPERTY() int32 Flags=0;
    UPROPERTY() FVector Position=FVector::ZeroVector;
    UPROPERTY() FRotator Aim=FRotator::ZeroRotator;
    UPROPERTY() FString Date;
};

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;
class UPointLightComponent;
class UCameraComponent;
class USpringArmComponent;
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
    UPROPERTY() FTraverse Trail;
    bool bMainPower=false;
    int32 Companion=0;
    class UProceduralMeshComponent* MountModel(AActor* Vehicle,FString Name,int32 Suit=0,TArray<uint8> Data={});
    // Model units are cm. Art/Ark.py uses the same datum at the torn sill.
    static FTransform DeckFrame(){
        const FQuat Q=FRotator(-7.5,0,-10.5).Quaternion();
        return FTransform(Q,FVector(1221,-500,320)-Q.RotateVector(FVector(1221,-370,0)));
    }
    static FVector Deck(FVector P){return DeckFrame().TransformPosition(P);}
    static FVector ToDeck(FVector P){return DeckFrame().InverseTransformPosition(P);}
    FVector Aboard(double X,double Y,double Z)const{return GetActorLocation()+Deck(FVector(X,Y,Z));}
    UPROPERTY() TObjectPtr<USceneComponent> DeckRoot;
    bool Fitting=false;
    static constexpr double Tether=36500.;
    UPROPERTY() TObjectPtr<UMaterialInterface> HullSkin;
    UPROPERTY() TObjectPtr<UMaterialInterface> Ice;
    UPROPERTY() TObjectPtr<UMaterialInterface> Snowfield;
    UPROPERTY() TObjectPtr<UMaterialInterface> Puff;
    UPROPERTY() TObjectPtr<UMaterialInterface> Atmosphere;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Dome;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> KeyLight;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> RimLight;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Haze;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Dust;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Plume;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Giant;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> GroundCover;
    // Near surface in row-major order. One mesh for desktop and helmet mode.
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SurveyTiles;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> DriftRocks;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SurveyBlocks;
    void SetAir(float Altitude,float Wind);
    void BuildMarkers();
    void UpdateMarkers(float Delta);
    float StormLevel=.21f;
    float Tempest=0;
    static bool InWard(FVector P){
        return P.Z>-63&&P.Z<527&&((P.X>1981&&P.X<2305&&P.Y>96&&P.Y<1020)||
            (P.X>1390&&P.X<4350&&P.Y>940&&P.Y<2970));
    }
    bool Inside(FVector L)const;
    int32 Mission=0; // 1–3 field survey, 4–6 passage, 7–19 the watch
    int32 Allocation=0,MedicalPins=0;
    float FieldJob=0;
    UPROPERTY() TObjectPtr<class AVigilCrew> Partner;
    UPROPERTY() TObjectPtr<UMaterialInterface> WatchLayer;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> WardDoor;
    UPROPERTY() TObjectPtr<USceneComponent> WardTrim;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> BedLight;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sprouts;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SurveyDevice;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SurveyWheels;
    UPROPERTY() TObjectPtr<UPointLightComponent> RelayLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> WardLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> TaskLamp;
    UPROPERTY() TObjectPtr<UPointLightComponent> Heart;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ThermalNodes;
    void BuildWard();
    void BuildRescue();
    static FTransform TubeFrame();
    static FVector AtTube(FVector Offset){return TubeFrame().TransformPosition(Offset);}
    static FVector InTube(FVector Point){return TubeFrame().InverseTransformPosition(Point);}
    void BuildSalvage();
    void SetLift(float Value);
    void RestoreSalvage();
    void TickSalvage(float Dt);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SalvageLift;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CarrierCase;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LiftBlock;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> TubeMarker;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SurveyPins;
    UPROPERTY() TObjectPtr<UPointLightComponent> TubePower;
    FRiftBreak FrostLock;
    float LiftTravel=0;
    float PickupTime=0;
    void WatchTick(float Delta);
    float WardLift=0;
    FVector Rendezvous()const;
    FVector OperateAt()const;
    bool PairReady(double Range=495.)const;
    bool LockedCrew()const{return Mission==9||Mission==12||Mission==14;}
    bool CanWork()const;
    int FieldSite()const;
    bool bDecoded=false;
    FVector Site(int32 Index)const;
    static bool NearSurvey(double X,double Y);
    void SetMission(int32 Value);
    void Restore(const UPPLogbook* Record);
    void BuildPassage();
    void PassageDrive();
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> EastPort;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> EastStarboard;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Hoist;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Fold;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> BreakerGlove;
    void WorkHand(float Amount,float Handle);
    void WheelHand(float Amount,float Reading);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Gate;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bulkhead;
    UPROPERTY() TObjectPtr<USceneComponent> Guest;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Beacons;
    UPROPERTY() TObjectPtr<UPointLightComponent> HeatLamp;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pack;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PackLight;
    int32 Landmark()const;
    float GateLift=0,BraceLift=0;
    void Report(const FString& Line,float Seconds=7.f);

    void RestoreMain();
    float WindStrength() const {return StormLevel;}
    void Weather(FVector Center,float Delta,bool mapView=false);
    static double Rift(double X,double Y);
    void CycleAirlock();
    int32 Jam=0;
    FRiftBreak Seal,Armor,ShelfIce,ValveIce,ShearedWing;
    void BuildGallery();
    void BuildColdStore();
    void RestoreColdStore();
    void DrawTray(float Fraction);
    void MoveCell(float Fraction);
    void PoseBreaker(float Fraction);
    void Dial(float Reading);
    void Wire(int32 Index,float Travel,float Grip=0.f);
    void DressBus();
    void DoorTrack(float Amount);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Breaker;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Glove;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Tray;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Loom;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Needle;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Wheel;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Primary;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LeftLeaf;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RightLeaf;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Jacks;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Leads;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TestLights;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SpareLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> BenchLamp;
    UPROPERTY() TObjectPtr<UPointLightComponent> VentLamp;
    float ValveTurn=0,TrayOpen=0;
    void ValvePose(float T);
    void UpdateColdStore(float Dt);
    void GalleryTick(float Delta);
    static bool InGallery(FVector P){
        return P.Z>-80&&P.Z<535&&((P.X>655&&P.X<941&&P.Y>315&&P.Y<1450)||
            (P.X>-2920&&P.X<1344&&P.Y>1197&&P.Y<2594));
    }
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PortDoor;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rail;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rotor;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RailPlate;
    float RotorSpeed=0,RotorPhase=0;
    UPROPERTY() TObjectPtr<UPointLightComponent> Alarm;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> GalleryLights;
    float Inlet=0,Outlet=0;
    void RestoreDrive();
    float NextShard=-1.f;
    int32 ShardSounds=0;
    UFUNCTION()
    void ShardHit(UPrimitiveComponent* HitPart,AActor* Other,UPrimitiveComponent* OtherPart,FVector Impulse,const FHitResult& Contact);
    float Shock=-1;
    float FilmTime=0;
    void StartFlight();
    void EndFlight();
    void RevealSite();
    UPROPERTY() TObjectPtr<AActor> Bolide;
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> SiteParts;
    void Shot(float T,UCameraComponent* Lens);
    UPROPERTY() TObjectPtr<AActor> Flight;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> WreckSkin;
    UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bleed;
    UPROPERTY() TObjectPtr<UPointLightComponent> FaultLight;
    bool bAirlock=false;
    bool bOutside=false;
    bool bSurveyOnly=false;
    bool bSurveyed=false;
    static double Height(double X,double Y);
    static FVector Station(int32 Index);
    static FVector Beacon();
    float RangeToDoor(FVector P) const {return FVector::Dist2D(P,Aboard(1221,-370,113));}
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
    UPROPERTY() TObjectPtr<UMaterialInterface> CabinSkin;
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
    bool bDrone=false;
    UPROPERTY() TObjectPtr<USpringArmComponent> RobotBoom;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Carriage;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    FVector TripPoint=FVector::ZeroVector;
    float DrivePower=0.f,DriveTurn=0.f,SpinRate=0.f,GimbalTime=0.f,GimbalYaw=0.f,GimbalPitch=-16.f;
    double TrackRoll[2]={0.,0.};
    void SetupDrive(APPShip& S);
    void DriveTick(float Dt,APPShip& S);
    float FlightHeight=850.f;
    void DeployDrone();
    void Deploy(bool Air);
    void Ascend();
    void Descend();
    void Guide(FString& Task,FVector& Goal,FString& Detail)const;
    void Resolve(int32 Id);
    void WalkIce(float Delta);
    void IceContact(FVector Where,float Speed);
    float Reach()const;
    bool Warm()const;
    void Chart();
    void Language();
    bool CanService()const;
    void LeftKey();void RightKey();
    void ExpeditionButton(int32 Id);
    void ThirdKey(){Number(3);}
    void FourthKey(){Number(4);}
    void FifthKey(){Number(5);}
    int32 RecordNear()const;
    int32 SalvageAction()const;
    void SalvageUse(int32 Id);
    void SalvageGuide(FString& Task,FVector& Goal,FString& Detail)const;
    int32 SelectedLog=-1;
    bool bSprint=false;
    void Run(){if(!HasMenu())bSprint=true;}
    void Walk(){bSprint=false;}

    float SurveyLock=0;
    bool Stable()const;
    const TCHAR* RecordLine(int32 Index)const;
    void FlightTick(float Delta);
    bool bStarted=false;
    bool bCut=false;
    UPROPERTY() TObjectPtr<class UMediaPlayer> Projection;
    UPROPERTY() TObjectPtr<class UMediaTexture> Picture;
    UPROPERTY() TObjectPtr<class UMediaSoundComponent> Soundtrack;
    int NativeReel=0;
    bool StartFilm(bool Compact=false);
    bool bNative4K=false;
    void CloseFilm();
    void PauseFilm(bool HoldFrame);
    void StartSimulation();
    float BufferSeconds=0;
    bool bHadFrame=false;
    TWeakObjectPtr<class UGameViewportClient> CinemaViewport;
    float Elapsed=0;
    void Cut(float Delta);
    void FinishCut();
    UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> CutAudio;
    bool OnRadio()const{return RadioDelay<=0;}
    enum class EPanel : uint8 { None,Title,Pause,Graphics,Write,Read,Confirm,Tuner,Grid,Shelter,Chart,Coolant,Pulse,Switchboard,Service };
    EPanel Panel=EPanel::Title,Previous=EPanel::Title;
    int32 Focus=0,Pending=0;
    FString Feedback;
    FString Slots[4];
    struct FButton {FBox2D Rect;int32 Id;};
    TArray<FButton> Buttons;
    TArray<FButton> Hardware;
    void Menu(EPanel Next);
    void Back();
    void Up();
    void Down();
    void Enter();
    void Click();
    void Tap(ETouchIndex::Type Finger,FVector Point);
    void PickButton(FVector2D At);
    void Activate(int32 Id);
    void BeginSession();
    void RefreshSlots();
    bool SaveSlot(int32 Slot);
    void AutoSave();
    bool HasMenu()const{return Panel!=EPanel::None;}
    void Cursor(bool Show);
    void Notify(const FString& Text);
    float SaveFlash=0;

    void StopTool();
    void ToggleView();
    float Intro=0,Hold=0;
    int32 HeldAction=0,Pick=0;
    bool Ready()const{return Wake!=EWake::Waiting && Intro>=6.f;}
    bool Selecting()const;
    int32 Action()const;
    int32 Candidate(int32 Choice)const;
    void Touch();
    void PartnerOrder();
    void PartnerStep(FVector Where,bool Outside,float Speed);
    // Service is a live close-up. Avoid game pause so the hardware can move.
    int32 Workstation=0,ToolKey=0;
    bool LeavingBench=false;
    float Lean=0,ToolTime=0,ToolDuration=0,OldFov=86;
    FTransform ReturnView;
    void Inspect(int32 Which);
    void BenchStep(float Delta);
    void BenchKey(int32 Key);
    void FinishWork();
    bool CanAdjust()const{return Panel==EPanel::Service && Lean>=1.f && !ToolKey && !LeavingBench;}
    void WatchAction(int32 Id);
    int32 WatchPrompt() const;
    void WatchObjective(FString& Task,FVector& Goal,FString& Detail)const;
    void WardButton(int32 Id);
    float Beat()const;
    double TapEpoch=0.;
    int32 Missed=0;
    bool TouchConsumed=false;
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
    int32 Foot=0,LastSole=-1;
    float StepWait=0;
    bool bLastOutside=false,bPowerCue=false;
    float CabinSeconds=12.f;
    void MixScore(float Delta,const APPShip& Vessel,float Duck);
    UPROPERTY() TObjectPtr<class USoundAttenuation> WorldSound;
    UPROPERTY() TObjectPtr<class USoundAttenuation> CloseSound;
    UPROPERTY() TObjectPtr<class USoundAttenuation> LongSound;
    UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Emitters;
    void Spatial(float Delta,const APPShip& Vessel);
    void PrepareSpatial();
    void Source(FName Id,FVector Position,float Volume,float Pitch=1.f,USoundAttenuation* Settings=nullptr);
    float IceWait=9.f,BeamWait=3.f,BreathWait=5.f;

    int32 AcquiredSource=INDEX_NONE;
    float ListenerOpen=0.f;
    int32 LiveEmitters=0;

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
