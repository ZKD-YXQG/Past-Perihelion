// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "PrismJourney.h"
#include "PPText.h"
#include "PrismPawn.generated.h"

class APPShip;
class UCameraComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class USoundBase;
class USoundAttenuation;
class UAudioComponent;
class UMediaPlayer;
class UMediaTexture;
class UMediaSoundComponent;
class UTexture2D;

namespace PrismUI {
enum Page : int32 {Closed, Pause, Settings, Save, Load, Overwrite, Fresh, Retire,
    Help, Crew, Bill, Machine, ChooseLina, Talk, Entries, Ending, EndConfirm,
    Router, Editorial, Inventory, Crisis, Options, StartOver, Exit, SwitchRoom, ForecastPanel, Credits, DeckRegister, Works, Directory};
enum Action : int32 {
    Nothing, NewStory, Landing, ContinueSlot, Archive, Quit, ToggleLocale, PickPage, Close, PickSave,
    PickLoad, ConfirmSave, AcceptFresh, Home, Resume, AcceptRetire, ConfirmExit, SetPreset, SetFrames, Volume,
    SkipClip, RetryClip, ResumeClip, OpenChecklist, Inspect, Depart, Chart, Standby, Engage,
    Align, RetryBurn, SetLatch, Shutdown, Boot, FastForward,
    Speed, SelectSite, DismissSite, PickUnit, FocusAgent, Work, Recall, Repeat, ToggleStation, Heat,
    Wake, Drone, EnterCore, GoPortal, InspectGate, TapNode, Rebuild, LeaveCore, TipNode, ResetNode,
    PickVote, ConfirmVote, Override, AcceptOrder, Offer, AssignLina, LinaOff, AutoPolicy, Chat, Decide,
    Destination, CommitEnding, OpenEnding, FocusHome, Zoom, Visibility, View, PageLog, Fold, NavPad, Zero,
    SetAudio, SetQuality, ToggleAuto, IntroNext, Rewind, InspectWork, RestartChapter, SwitchAgent, Hint, ReadCover, TimeAdjust, SetAutoLina, SectorPage, ResetMap, FlightAid, Briefing, ToggleFeed, ViewCrew, SoundCheck, LoadAuto, Triage, Project, GoLina, JackIn, JackOut, ConnectTool, FlightCam,
    PickCell, RouteCell, FlipContact, CloseBus, TrialHeat, AdoptHeat, ManualBurn, EndShot, ReplayShot, VideoMode, ReadLog, LogAdvance, TextPreset, ToggleCaptions, PickDeck, PilotCamera, WorksLayer, WorksMark, WorksAdjust, ScanSector, SkipEcho, SettingsTab,
    QuickMeridian, NextMeridian, MeridianAct, MeridianControl, MeridianTouch
};
struct Button {
    FBox2D Rect;
    int32 Op=0,Arg=0,Aux=0;
    float Hold=0;
    bool operator==(const Button& Other)const{return Op==Other.Op&&Arg==Other.Arg&&Aux==Other.Aux;}
    bool Hit(FVector2D p)const{return Rect.IsInsideOrOn(p);}
};
}

UCLASS()
class UPrismRecord : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY() int32 Schema=701;
    UPROPERTY() int32 Phase=0;
    UPROPERTY() int32 Clock=0;
    UPROPERTY() int32 Count=0;
    UPROPERTY() int32 Checksum=0;
    UPROPERTY() FString Stamp;
    UPROPERTY() TArray<uint8> Bytes;
};

UCLASS()
class PASTPERIHELION_API APrismPawn : public APawn {
    GENERATED_BODY()
public:
    APrismPawn();
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void Tick(float DeltaSeconds) override;
    void SetupPlayerInputComponent(UInputComponent* Input) override;
    void Go(int32 Phase,bool fromSave=false);
    void Open(int32 Page);
    void Back();
    void Act(int32 Op,int32 Arg=0,int32 Aux=0);
    void Handle(float Dt);
    void SetPilotLook(bool captureLook);
    void Gimbal(float dt,bool drag,FVector2D delta,bool inspection);
    bool PilotCaptured=false,FreshLook=false,ManualView=false;
    float Dolly=1.f,DollyGoal=1.f;
    bool LocalChart=false,MarkerSet=false;
    M11::Point MarkHere;
    FVector2D ChartFocus=FVector2D::ZeroVector;
    FBox2D ChartBounds=FBox2D(ForceInit);
    float ChartGain=1.f;
    void ShowLocalChart(bool value);
    void LoadLocalChart();
    M11::Point ChartHit()const;
    void DropMarker();
    UPROPERTY() TObjectPtr<UTexture2D> ChartSheet;
    int32 SheetPort=-1;
    void Activity(float Dt);
    void Advance(float Dt);
    void Hold(int32 Op,int32 Arg,int32 Aux,float Required,float Dt);
    void MoveTo(int32 Site,bool snap=false);
    void News(int32 Last);
    void Tell(FString Value,bool Error=false,float Time=3.24f);
    bool Feedback(PP7::Result Value);
    void StartRun(bool Direct);
    void BeginMeridian(bool quick);
    void MeridianCommand(int32 op,int32 arg=0);
    void MeridianInput(float dt,int32 digit,bool active,bool drag,FVector2D delta);
    void MeridianStep(float dt);
    void MeridianChanged(int32 before,bool save);
    int32 FitSequence=-1;
    float FittingProgress()const;
    bool Fitting()const{return FitSequence>=0&&FittingProgress()<1.f;}
    void MeridianScene(float dt);
    void ClearMeridian();
    void MeridianSounds(float dt);
    void EndMeridianSounds();
    void MeridianBroadcast();
    UPROPERTY() TObjectPtr<UAudioComponent> Daybreak;
    float ReplyDip=1.f;
    int32 MeridianTheme()const;
    TSharedPtr<struct FMeridianStage> MeridianArt;
    TSharedPtr<struct FZenithDrive> OrbitalDrive;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MeridianPaint;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> PortLoops;
    bool NextSignal=false,MeridianSeat=false,MeridianHold=false;
    float PlanetAge=0,SwitchAge=0,MapYaw=0,MapTilt=0,MapRange=1,MapPan=0;
    float EyeOffset=0,EyeTilt=0,MapScale=1,DailyAge=0,DriveLatch=0,MeridianCue=0;
    int32 FocusTab=0,ChartEntry=-1,ActiveTech=0,AimDistrict=-1,ScanKey=0,FeedbackCode=0;
    M11::Control DriveKeys;
    FVector2D ScreenPins[M11::Sites]={};
    float PinDepth[M11::Sites]={};
    void RefreshFiles();
    bool StoreSlot(int32 slot,bool quiet=false);
    bool ReadSlot(int32 slot);
    void ReadSettings();
    void ApplyTabletScale();
    bool Handheld=false;
    bool Pinching=false,DrainTouches=false;
    FVector2D PinchVector=FVector2D::ZeroVector;
    void MapGesture(const FVector2D& Span);
    void AdjustSurvey(float Zoom,float Rotation);
    FVector2D FrameSite(float Zoom,float Rotation)const;
    bool LockToSite=false;
    void SetSound();
    void SaveSettings(bool saveEngine=false);
    void Stamp();
    void Sound(const TCHAR* Asset,float Gain=1.f,float Pitch=1.f);
    void Theme(int32 state);
    void Mix(float Delta);
    void ThrustSound(float Delta);
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> NozzlePickups;
    UPROPERTY() TObjectPtr<USoundAttenuation> FlightPickup;
    float MainLast=0,EngineCooldown=0;
    void SyncSpatial(float dt);
    void Spot(const TCHAR* Key,FVector Where,float Gain,float Pitch=1.f);
    UPROPERTY() TObjectPtr<USoundAttenuation> CloseField;
    UPROPERTY() TObjectPtr<USoundAttenuation> FarField;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Ambience;
    FVector PreviousBoot[3]={};
    float ToHeel[3]={},FootTime[3]={};
    int32 Heel[3]={};
    UFUNCTION()
    void MarkReelEnd();
    bool ReelEndSignal=false;
    bool TryAlternate=false;
    void BeginReel(bool compact=false,bool alternate=false);
    void ReelTick(float dt);
    void CloseReel();
    void HoldReel(bool hold);
    void EndReel();
    void CinemaMode(bool on);
    void PrepareScene(int32 id);
    void SceneTick(float dt);
    // Interactive engineering plates. Local to this view, never serialized.
    void BuildWorks();
    void RetireWorks();
    void ShowWorks(int32 layer,int32 focus,bool snap=false);
    void AdjustWorks(int32 control);
    void WorksTick(float dt);
    int32 PreviousScene=0,WorkMode=0,WorkPoint=-1,WorkTrace=0,WorkAnchor=0;
    bool CinemaBehind=false,WorkDirty=true,WorkMissing=false;
    float WorkAzimuth=0,WorkElevation=0,WorkRange=0;
    float WorkYaw=0,WorkTilt=0,WorkRadius=0,WorkSpan=0,WorkAge=0;
    FVector WorkPivot=FVector::ZeroVector,WorkTarget=FVector::ZeroVector;
    TArray<uint8> WorkLibrary;
    UPROPERTY() TObjectPtr<AActor> WorkRoom;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> WorkParts;
    void BuildFlight();
    void BuildInspection();
    void InspectionTick();
    void SequenceAudio(int32 row);
    void TickReserve(float dt);
    int32 LastReserveCue=-1;
    bool ReliefBuilt=false,GlassActive=false;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> InspectionParts;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> InspectionInks;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> FlightFinishes;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> FlightLayers;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> InspectionLights;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> InspectionGlass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> InspectionRim;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> ShieldGlass;
    void FlightTick(float dt);
    void ResetEcho(bool resume);
    void ClearEcho(bool finishReport=false);
    void UpdateEcho(float dt);
    void ViewFromSensors(float dt,const FVector& centre,const FQuat& pose);
    void SetUpImpacts();
    void TrackImpacts(const FVector& centre,const FQuat& pose);
    void ReadCameras(bool upload);
    void EchoAudio(float dt);
    FVector DronePosition(float fraction)const;
    void PlaySignal(const TCHAR* name,float gain,bool line=false);
    bool Detecting()const{return J.PhaseId==PP7::Checklist&&PhaseAge<8.78f&&J.Marks==0&&!J.Testing();}
    bool Live(int32 site)const{return PP7::ValidSite(site)&&(LiveSites&(1<<site));}
    bool Located(int32 id)const{return J.Located(id);}
    bool RelayPending()const{return J.S.On(PP7::Switchyard)&&!J.Optics.ClosedBy;}
    float SensorLoss=0,SensorFlash=0,PlaneAge=0,ScanInterval=0,ImpactAge=100,FeedbackStatic=0;
    int32 LiveSites=0,Feeds=0,VoiceCues=0,LastCollision=-1;
    bool EchoReady=false,DirectSource=false;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Optical;
    UPROPERTY() TObjectPtr<UTexture2D> SightMap;
    UPROPERTY() TObjectPtr<UAudioComponent> CarrierNoise;
    UPROPERTY() TObjectPtr<UAudioComponent> EchoVoice;
    UPROPERTY() TObjectPtr<UAudioComponent> EchoPing;
    UPROPERTY() TObjectPtr<UAudioComponent> CheckSound;
    int32 SoundRow=-1;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Spall;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> StrikeLamps;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> EngineJets;
    TArray<FColor> SurveyBase;
    TArray<FVector> ImpactPoints;
    FVector Dorsal=FVector::ZeroVector;
    PP7::OpticalSource FeedsNow[PP7::Units+2]{};
    void BuildCore();
    void CoreTick(float dt);
    void BuildTown();
    void TownTick(float dt);
    void Drift(float gust,float sunlight);
    bool Coda()const{return J.S.Finish==PP7::Shelter||J.S.Finish==PP7::PassageSouth;}
    void EndScene(FVector& eye,float dt);
    void CastOff();
    float CodaAge=0;
    FVector Trailhead=FVector::ZeroVector;
    UPROPERTY() TObjectPtr<AActor> FinaleRoot;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Crossing;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Tow;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Shine;
    UPROPERTY() TObjectPtr<UPointLightComponent> PulseLight;
    void SyncCrewCamera();
    void BuildTriage();
    void TriageTick(float dt);
    UPROPERTY() TObjectPtr<AActor> Clinic;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Bed;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> ReturnPad;
    UPROPERTY() TObjectPtr<UMaterialInterface> PrivacyFilm;
    UPROPERTY() TObjectPtr<UMaterialInterface> ClearFilm;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Cleaner;
    UPROPERTY() TObjectPtr<UPointLightComponent> BedLight;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BeatMarker;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> BedTags;
    int32 PreviousBed=-1;
    float Warmth=0;
    void PrepareReserve();
    void ReserveTick(float dt);
    void SetCell(int32 bank);
    UPROPERTY() TObjectPtr<AActor> ReserveRoom;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Poles;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Needles;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CutOut;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> PilotLamps;
    UPROPERTY() TObjectPtr<UPointLightComponent> ReserveGlow;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> ReserveFX;
    int32 Bank=0,BusRoute=1,Contacts=0,TestHeat=1;
    float Latch[4]={},PowerFlash=0;
    void Look(FVector Eye,FVector Target,float Fov,float Bank=0);
    AActor* Group(FVector Where=FVector::ZeroVector,AActor* Parent=nullptr);
    UMaterialInstanceDynamic* Mat7(const TCHAR* Key,FLinearColor Color=FLinearColor::White);
    UStaticMeshComponent* Solid(AActor* Parent,FVector Position,FVector Size,UMaterialInterface* Mat,
        bool Sphere=false,FRotator Rotation=FRotator::ZeroRotator);
    UProceduralMeshComponent* Triangles(AActor* Parent,UMaterialInterface* Mat=nullptr);
    UPointLightComponent* Lamp7(AActor* Parent,FVector v,FLinearColor c,float brightness,float range);
    UProceduralMeshComponent* Piece(AActor* Parent,const FString& Name,FVector Offset=FVector::ZeroVector,float Angle=0);
    void Filament(UProceduralMeshComponent* mesh,const TArray<FVector>& points,FVector across,float radius,bool recalc);
    FVector PanelPosition(int32 Site)const;
    FVector AgentPosition(int32 Agent)const;
    FVector PortalPosition(int32 Gate)const;
    bool AtGate()const;
    void TaskHint();
    bool CanDock(FVector base,FVector station,FVector& dock)const;
    void DriveRig(int32 id);
    void DriveStep(float dt);
    void LeaveRig(bool success);
    float RigGap()const;
    float RigOffset()const;
    int32 Remote=-1,BeforeRemote=0;
    bool FlightCamera=false;
    FVector RigAnchor=FVector::ZeroVector,RigPoint=FVector::ZeroVector,Pad=FVector::ZeroVector;
    float RigYaw=0,RigSpeed=0,TurnSpeed=0,RigAnim=0;
    UPROPERTY() TObjectPtr<AActor> Connector;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CouplingArm;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CouplingLock;
    float Coupling=0;
    FVector DockJoint=FVector::ZeroVector;
    void ShowCoupling(float dt);
    void SortCrew(int32 Target);
    void BindGate(int32 Gate,bool enter);
    int32 Preferred(int32 Target)const;
    bool CurrentPointer(FVector2D& Where)const;
    bool InControl()const{return Page==PrismUI::Closed&&Scene!=0&&PP7::ReelOf(J.PhaseId)<0;}
    bool Campaign()const{return J.PhaseId!=PP7::Atrium;}
    bool Surface()const{return J.PhaseId==PP7::Field;}
    bool InPrism()const{return J.PhaseId==PP7::Lattice;}
    bool InFilm()const{return PP7::ReelOf(J.PhaseId)>=0;}
    bool Tutorial=false;
    bool QuietHUD=false;
    bool DirectStart=false;
    bool Ribbon=true;
    int32 SettingsGroup=0;
    int32 Page=0,Previous=0,Quality=2,FrameLimit=60,VolumeLevel=8,MusicLevel=7;
    int32 DeckIndex=72; // Local UI only. D07, frame 07, port.
    int32 Slot=0,Choice=0,Selected=-1,Unit=0,Follow=-1,Tactical=0,Sheet=0,Proposal=0;
    int32 Gate=0,Slide=0,PendingEnding=PP7::Shelter,StageHint=0,Challenge=0;
    bool RunningLoop=false,MoveToGate=false,ReachGate=false,TransitReady=false;
    bool WasDown=false,WasHeld=false,Pressed=false,ShowFailure=false,WasTouch=false;
    bool bPauseOnNotice=true,TapAssist=false,StationFold=false,HelpOnStart=true,AutoHint=false;
    float Uptime=0,PhaseAge=0,PageAge=0,HoverAge=0.0f,Ripple=3.f,HoldTime=0,ToastTime=0,Inhibit=0,ActiveAge=0;
    float CaptionToolsUntil=0;
    float FeedbackTime=0,InputPulse=0,SyncRate=0,SimRemainder=0,Blink=0,LastSaveTime=-10,CloseDelay=0;
    float MapZoom=1,MapAngle=0,FollowPull=0,ViewYaw=0,CamZoom=1,CamAngle=0,PathPhase=0,AvatarYaw=0,StepClock=0;
    int32 Pace=0,LastPace=1,Highlight=-1,Task=0,DayReport=-1,CurrentCue=0;
    PP7::Journey J;
    PP7::Router Grid;
    FString Message,Files[5];
    bool Occupied[5]={};
    TArray<int32> PageStack;
    TArray<PrismUI::Button> Buttons;
    PrismUI::Button Hover,Down,KeyButton;
    FVector2D Pointer=FVector2D::ZeroVector,PressAt=FVector2D::ZeroVector,LastPointer=FVector2D::ZeroVector,
        CursorStart=FVector2D::ZeroVector,Screen=FVector2D::ZeroVector,Stick=FVector2D::ZeroVector,ControlAxis=FVector2D::ZeroVector;
    FVector2D Center=FVector2D::ZeroVector,CameraCenter=FVector2D::ZeroVector,Body=FVector2D::ZeroVector;
    UPROPERTY() TObjectPtr<APPShip> Ship;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UMediaPlayer> Film;
    UPROPERTY() TObjectPtr<UMediaTexture> Picture;
    UPROPERTY() TObjectPtr<UMediaSoundComponent> Score;
    UPROPERTY() TObjectPtr<UAudioComponent> Orchestra;
    UPROPERTY() TObjectPtr<UAudioComponent> RingOut;
    double ScoreOrigin=0.,ScorePause=-1.;
    float OffCue=0.f;
    int32 PlayingMovement=-1;
    bool CarryMovement=false;
    void FollowPicture(float Dt);
    void ReleaseMusic(float Tail);
    UPROPERTY() TMap<FName,TObjectPtr<USoundBase>> Waves;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Music;
    UPROPERTY() TMap<FName,TObjectPtr<UTexture2D>> Art;
    int32 MoviePlan=0,LogStart=0,InkSize=0;
    bool Reading=false;
    void BeginTranscript();
    float MediaTime=0,Buffer=0,ResumeAt=0,TrackAge=0,FrontMix=0;
    int32 NativeReel=0,ThemeId=-2;
    bool WorldOff=false,FrameLive=false,LowBitrate=false,MediaBad=false,SeekDone=false;
    UPROPERTY() TObjectPtr<AActor> OrbitArt;
    UPROPERTY() TObjectPtr<AActor> CoreArt;
    UPROPERTY() TObjectPtr<AActor> SiteArt;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CampAir;
    void BuildSurveyLOD();
    void SurveyView(FVector Eye,FVector Base,float Light,float Gust);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SurveyGrid;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SurveyIce;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SurveyFar;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Impellers;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> DistantCrew;
    UPROPERTY() TArray<TObjectPtr<AActor>> StageObjects;
    UPROPERTY() TMap<FName,TObjectPtr<UMaterialInterface>> Materials;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Globe;
    UPROPERTY() TObjectPtr<AActor> Vessel;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PumpCover;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> PumpRupture;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> VesselSkin;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> VesselDetail;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> CoolingLeaves;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> TrimPods;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> TrimJets;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> TrimFlame;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> TrimLamps;
    bool PilotPlan=false;
    float PilotElevation=0;
    int32 DriveCondition=-1;
    UPROPERTY() TObjectPtr<AActor> Satellite;
    UPROPERTY() TObjectPtr<AActor> GasGiant;
    UPROPERTY() TArray<TObjectPtr<AActor>> Stones;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Jets;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> JetMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Disc;
    UPROPERTY() TObjectPtr<UPointLightComponent> Backlight;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SpaceMat;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyGlass;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Facets;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Bridges;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Doors;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Hearts;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> GuideLights;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Crystals;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Crown;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Avatar;
    UPROPERTY() TObjectPtr<AActor> CompanionLight;
    UPROPERTY() TObjectPtr<AActor> Sparks;
    UPROPERTY() TArray<TObjectPtr<AActor>> Buildings;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Beacons;
    UPROPERTY() TArray<TObjectPtr<AActor>> Members;
    UPROPERTY() TArray<TObjectPtr<AActor>> Paths;
    UPROPERTY() TArray<TObjectPtr<AActor>> AgentRims;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Cables;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Pipes;
    UPROPERTY() TObjectPtr<AActor> Surveyor;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> IceBlue;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Metal;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Pore;
    int32 Scene=-1;
    float CaptureFrame=0;
    FVector LastEye=FVector::ZeroVector;
    FVector SavedSunDirection=FVector::ZeroVector;
    float BaseKey=0,BaseRim=0;
    TArray<FVector> Routes[PP7::Sites];
    TArray<float> WalkLength[PP7::Sites];
    void Routes7();
    float Roll7[3]={};
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Rolling;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Tools7;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Park;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Extensions;
    UPROPERTY() TArray<TObjectPtr<AActor>> WorkLights;
    int32 LastClock=-1;
    int32 LastAlert=0;
    bool LoadedProfile=false;
#if WITH_EDITOR
    void Test(float dt);
    bool QA=false,FastQA=false,Capture=false;
    bool TouchTest=false,Finger=false,SecondFinger=false;
    int32 BenchCamera=0;
    FVector2D SecondPoint=FVector2D::ZeroVector;
    FVector2D FingerPoint=FVector2D::ZeroVector;
    float TouchTimer=0,FingerLength=0;
    int32 TickCount=0,Check=0,LastCheck=-1,Passes=0;
    float StepTime=0;
#endif
};

UCLASS()
class PASTPERIHELION_API APrismHUD : public AHUD {
    GENERATED_BODY()
public:
    void DrawHUD() override;
};
