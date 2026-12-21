#include "PPShip.h"
#include "RiftMap.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"

namespace {
enum EBed { Cabin, Hush, Departure, Restoration, Ventilation, Spindrift, Drive, CountBeds };
const TCHAR* const Tracks[]={TEXT("BT_Cabin"),TEXT("BT_Hush"),TEXT("BT_EVA"),TEXT("BT_Power"),TEXT("Ventilation"),TEXT("Spindrift"),TEXT("Drive"),
    TEXT("Tap"),TEXT("Accept"),TEXT("Lock"),TEXT("Seal"),TEXT("Revive"),TEXT("Scan"),TEXT("Reactor"),
    TEXT("Carrier"),TEXT("Deploy"),TEXT("Bypass"), TEXT("Caution"), TEXT("Grate0"), TEXT("Grate1"), TEXT("Grate2"), TEXT("Grate3"), TEXT("Grate4"), TEXT("Grate5"), TEXT("Ground"), TEXT("Jammed"), TEXT("Plunge"), TEXT("Powder0"), TEXT("Powder1"), TEXT("Powder2"), TEXT("Powder3"), TEXT("Powder4"), TEXT("Powder5"), TEXT("Sole0"), TEXT("Sole1"), TEXT("Sole2"), TEXT("Sole3"), TEXT("Sole4"), TEXT("Sole5"), TEXT("Strike"),TEXT("BeaconPulse"),TEXT("IceStress"),
    TEXT("Descent"),TEXT("Fault"),TEXT("Breach"),TEXT("Skid"),TEXT("Leak"),TEXT("Induction"),
    TEXT("Fan"),TEXT("Aeolian"),TEXT("KeelResonance"),TEXT("VentBurst"),TEXT("Breath"),TEXT("Finder"),
    TEXT("Shatter0"),TEXT("Shatter1"),TEXT("Shatter2"),TEXT("BeamCreak")};
}
void APPPilot::BeginPlay(){
    Super::BeginPlay();
    if(GetNetMode()==NM_DedicatedServer)return;
    for(const TCHAR* Id:Tracks){
        const FString Path=FString::Printf(TEXT("/Game/Acoustics/%s.%s"),Id,Id);
        if(auto* Wave=LoadObject<USoundWave>(nullptr,*Path))Clips.Add(FName(Id),Wave);
        else UE_LOG(LogTemp,Warning,TEXT("Missing audio %s"),Id);
    }
    PrepareSpatial();
    // Only ambience starts here. The downbeat is a separate, primed, non-looping wave.
    for(int32 i=0;i<CountBeds;i++){
        auto* Track=NewObject<UAudioComponent>(this);
        AddInstanceComponent(Track);Track->bAutoActivate=false;Track->bAutoDestroy=false;
        Track->bAllowSpatialization=false;
        Track->SetSound(Clips.FindRef(FName(Tracks[i])).Get());
        Track->SetVolumeMultiplier(.001f);
        Track->RegisterComponent();Beds.Add(Track);
    }
    for(int32 i=0;i<CountBeds;++i)if(i!=Departure && i!=Restoration && i!=Cabin)Beds[i]->Play();
}
void APPPilot::EndPlay(const EEndPlayReason::Type Reason){
    CloseFilm();
    for(auto& Track:Beds)if(IsValid(Track))Track->Stop();
    for(auto& E:Emitters)if(IsValid(E))E->Stop();
    Super::EndPlay(Reason);
}
void APPPilot::Cue(FName Id,float Gain,float Pitch){
    if(auto* Clip=Clips.FindRef(Id).Get()){
        UGameplayStatics::PlaySound2D(this,Clip,Gain,Pitch);
        if(Id!=TEXT("Tap"))LastCueTime=GetWorld()->GetTimeSeconds();
    }
}
void APPPilot::MixScore(float Delta,const APPShip& Vessel,float Duck){
    const bool Out=Vessel.bOutside;
    const FVector Local=Vessel.ToDeck(GetActorLocation()-Vessel.GetActorLocation());
    const float Approach=Vessel.bAirlock && !Out && FMath::Abs(Local.X-1221.)<170. ?
        FMath::SmoothStep(266.f,566.f,float(-Local.Y)):0.f;
    auto Glide=[&](int32 Slot,float Target,float Seconds){
        auto* Stem=Beds[Slot].Get();
        const float Alpha=1.f-FMath::Exp(-Delta*3.f/Seconds);
        Stem->SetVolumeMultiplier(FMath::Lerp(Stem->VolumeMultiplier,FMath::Max(.001f,Target),Alpha));
    };
    auto Launch=[&](int32 Slot,float Gain){
        auto* Stem=Beds[Slot].Get();
        Stem->SetVolumeMultiplier(Gain);Stem->Play(0.f);
    };
    if(Wake!=EWake::Waiting && !Beds[Cabin]->IsPlaying())Launch(Cabin,.001f);
    // A brief trip back inside keeps the same musical phrase. Rearm only after a real stay.
    if(Out && !bLastOutside){
        if(CabinSeconds>=12.f)Launch(Departure,.81f);
        CabinSeconds=0.f;
    }
    if(!Out)CabinSeconds=FMath::Min(12.f,CabinSeconds+Delta);
    bLastOutside=Out;
    if(Vessel.bMainPower && !bPowerCue){
        bPowerCue=true;Launch(Restoration,.001f);
    }
    const bool Finale=!Out && Beds[Restoration]->IsPlaying();
    const bool InFlight=Out && Beds[Departure]->IsPlaying();
    const float Interior=Ready()?.79f:.34f;
    Glide(Cabin,Out || Finale ? 0.f : Interior*(1.f-.94f*Approach)*Duck,Out?.48f:1.8f);
    Glide(Hush,(InFlight || Finale)?.05f:Out?.84f:.21f+.67f*Approach,1.5f);
    Glide(Departure,Out?.84f*Duck:0.f,Out?.55f:2.5f);
    Glide(Restoration,Finale?.78f*Duck:0.f,Finale?1.9f:.8f);
    if(!Out && CabinSeconds>=12.f && Beds[Departure]->IsPlaying())Beds[Departure]->Stop();
}
void APPPilot::Mix(float Delta,const APPShip& Vessel){
    if(Beds.Num()!=CountBeds)return;
    const bool Out=Vessel.bOutside;
    const float Speed=Rover?Rover->GetVelocity().Size2D():GetVelocity().Size2D();
    const float Motion=Rover?FMath::Clamp(Speed/650.f,0.f,1.f):0.f;
    if(RadioDelay>=0 && (RadioDelay-=Delta)<0 && Vessel.Companion)Cue(TEXT("Carrier"));
    const float Since=GetWorld()->GetTimeSeconds()-LastCueTime;
    const float Duck=Since<1.4f?.58f:1.f;
    Spatial(Delta,Vessel);
    const float Open=ListenerOpen*(Warm()&&Out?.52f:1.f);
    MixScore(Delta,Vessel,Duck);
    const float Level[]={Out?.001f:.226f,Open*(.22f+.32f*Vessel.WindStrength()),Motion*.49f};
    for(int32 i=Ventilation;i<CountBeds;i++){
        auto* Track=Beds[i].Get();
        const float Rate=i==Drive?9.f:2.2f;
        const float Gain=FMath::FInterpTo(Track->VolumeMultiplier,FMath::Max(.001f,Level[i-Ventilation]),Delta,Rate);
        Track->SetVolumeMultiplier(Gain);
        if(i==Drive)Track->SetPitchMultiplier(.68f+.54f*Motion);
    }
    if(Out){
        const FVector Here=ViewPosition()-Vessel.GetActorLocation();
        const int32 Target=Vessel.Landmark();
        if(Target!=LastChime){BeaconWait=.4f;LastChime=Target;}
        if((BeaconWait-=Delta)<=0){
            const FVector From=Target==INDEX_NONE?Vessel.Deck({1178,-650,182}):
                Vessel.Station(Target)+FVector(0,-96,Target==PPField::Mast?301:192);
            const float Distance=FVector::Dist(Here,From);
            BeaconWait=FMath::Clamp(Distance/890.f,1.48f,5.6f);
            if(Distance<8250)Source(TEXT("Finder"),Vessel.GetActorLocation()+From,
                .40f+.19f*Vessel.WindStrength(),Target==PPField::Recorder?.84f:Target==INDEX_NONE?.71f:1.f,LongSound);
        }
        if((IceWait-=Delta)<=0){
            IceWait=FMath::FRandRange(16.f,32.f);
            // Choose a nearby point on an actual fissure instead of placing a crack at the listener.
            FVector Point=Here;double Best=4600.;
            for(int i=0;i<90;i++){
                const FVector P=Here+FVector(FMath::FRandRange(-3800.f,3800.f),FMath::FRandRange(-3800.f,3800.f),0);
                const double Dist=FVector::Dist2D(P,Here);
                if(Dist>480 && Dist<Best && Vessel.Rift(P.X,P.Y)<165){Point=P;Best=Dist;}
            }
            if(Best<4300)Source(TEXT("IceStress"),Vessel.Position(Point.X,Point.Y,Vessel.Height(Point.X,Point.Y)+17),.81f,FMath::FRandRange(.82f,1.14f));
        }
    }
    StepWait=FMath::Max(0.f,StepWait-Delta);
    if(!Ready()||Rover||Speed<36.f||!GetCharacterMovement()->IsMovingOnGround()){
        StepDistance=0;return;
    }
    const FVector Feet=GetActorLocation()-Vessel.GetActorLocation();
    const bool Ramp=FMath::Abs(Feet.X-1221)<160 && Feet.Y<-473 && Feet.Y>-1510;
    const float Pace=FMath::Clamp(Speed/(Out?480.f:315.f),0.f,1.f);
    const float Stride=FMath::Lerp(73.f,Out?188.f:150.f,Pace);
    StepDistance+=Speed*FMath::Min(Delta,.12f);
    if(StepDistance>=Stride && StepWait<=0){
        StepDistance=FMath::Fmod(StepDistance,Stride);StepWait=.254f;
        const int SampleIndex=(LastSole+FMath::RandRange(1,5))%6;
        LastSole=SampleIndex;
        const FName Sample(*FString::Printf(TEXT("%s%d"),Ramp?TEXT("Grate"):Out?TEXT("Powder"):TEXT("Sole"),SampleIndex));
        const float Volume=(Ramp?.44f:Out?.45f:.34f)*(.61f+.39f*Pace);
        const FVector Sole=GetActorLocation()+GetActorRightVector()*(Foot?21.:-21.)+GetActorForwardVector()*22.-FVector(0,0,68);
        Source(Sample,Sole,Volume,FMath::FRandRange(.965f,1.027f)+(Foot?.013f:-.013f),CloseSound);
        Foot=1-Foot;
    }
}

// Single-channel sources are positioned in centimetres. The score and the
// pressure layer of the suit stay head-relative. The listener follows the
// actual possessed camera, including the spring arms of both robots.
void APPPilot::PrepareSpatial(){
    auto Settings=[this](float Core,float Fade,float High){
        auto* Profile=NewObject<USoundAttenuation>(this);
        auto& A=Profile->Attenuation;
        A.bSpatialize=true;A.bAttenuate=true;
        A.AttenuationShapeExtents=FVector(Core,0,0);
        A.FalloffDistance=Fade;
        A.bAttenuateWithLPF=true;A.bEnableLogFrequencyScaling=true;
        A.LPFRadiusMin=Core;A.LPFRadiusMax=Core+Fade;
        A.LPFFrequencyAtMin=19300.f;A.LPFFrequencyAtMax=High;
        A.bEnableOcclusion=true;
        A.OcclusionTraceChannel=ECC_Visibility;
        A.bUseComplexCollisionForOcclusion=false;
        A.OcclusionLowPassFilterFrequency=960.f;
        A.OcclusionVolumeAttenuation=.31f;
        A.OcclusionInterpolationTime=.22f;
        return Profile;
    };
    CloseSound=Settings(185.f,1250.f,3520.f);
    WorldSound=Settings(361.f,4360.f,1850.f);
    LongSound=Settings(580.f,8070.f,1204.f);
    const FName Loops[]={TEXT("Leak"),TEXT("KeelResonance"),TEXT("Induction"),TEXT("Fan"),TEXT("Induction"),
        TEXT("Aeolian"),TEXT("Aeolian"),TEXT("Fan"),TEXT("Aeolian"),TEXT("Induction"),TEXT("KeelResonance")};
    for(int i=0;i<UE_ARRAY_COUNT(Loops);++i){
        auto* Audio=NewObject<UAudioComponent>(this);
        Audio->bAutoActivate=false;Audio->bAutoDestroy=false;
        Audio->bAllowSpatialization=true;Audio->SetAbsolute(true,true,true);
        Audio->SetSound(Clips.FindRef(Loops[i]));
        Audio->SetAttenuationSettings((i==5||i==6||i==4)?LongSound.Get():i==2||i==7?CloseSound.Get():WorldSound.Get());
        Audio->SetVolumeMultiplier(.001f);
        AddInstanceComponent(Audio);Audio->RegisterComponent();
        Emitters.Add(Audio);
    }
    UE_LOG(LogTemp,Display,TEXT("RIFT_AUDIO loops=%d loaded=%d sources=%d"),Emitters.Num(),Clips.Num(),int(UE_ARRAY_COUNT(Tracks)));
}
void APPPilot::Source(FName Id,FVector Where,float Level,float Pitch,USoundAttenuation* Profile){
    if(auto* Clip=Clips.FindRef(Id).Get())
        UGameplayStatics::PlaySoundAtLocation(this,Clip,Where,Level,Pitch,0.f,Profile?Profile:WorldSound.Get());
}
void APPPilot::IceContact(FVector Where,float Speed){
    const auto Name=FName(*FString::Printf(TEXT("Shatter%d"),FMath::RandRange(0,2)));
    const float Level=FMath::Clamp((Speed-38.f)/948.f,.075f,.71f);
    Source(Name,Where,Level,FMath::FRandRange(.81f,1.21f),CloseSound);
}
void APPPilot::Spatial(float Delta,const APPShip& S){
    if(Emitters.Num()!=11)return;
    const FVector Origin=S.GetActorLocation();
    const FVector Here=ViewPosition()-Origin;
    const float Time=GetWorld()->GetTimeSeconds();
    const float Wind=S.WindStrength();
    const float Near=1.f-FMath::SmoothStep(180.f,1250.f,float(FVector::Dist(Here,S.Deck({1221,-388,110}))));
    const float Open=S.bOutside?1.f:S.bAirlock?.12f+.65f*Near:.012f+.063f*Near;
    ListenerOpen=FMath::FInterpTo(ListenerOpen,Open,Delta,3.47f);
    Beds[Spindrift]->SetLowPassFilterEnabled(true);
    Beds[Spindrift]->SetLowPassFilterFrequency(630.f+15110.f*ListenerOpen*ListenerOpen*(Warm()&&S.bOutside?.373f:1.f));
    LiveEmitters=0;
    const auto Loop=[&](int i,FVector Offset,float Gain,float Pitch,float Range){
        auto* E=Emitters[i].Get();
        const bool InRange=FVector::DistSquared(Here,Offset)<FMath::Square(Range) && Gain>.002f;
        if(!InRange){if(E->IsPlaying())E->Stop();return;}
        E->SetWorldLocation(Origin+Offset);
        E->SetVolumeMultiplier(FMath::FInterpTo(E->VolumeMultiplier,Gain,Delta,4.5f));
        E->SetPitchMultiplier(Pitch);
        if(!E->IsPlaying())E->Play(FMath::Fmod(Time+.66f*i,4.85f));
        LiveEmitters+=E->IsPlaying()?1:0;
    };
    const bool On=S.Stage()!=ERepairStage::Dark;
    Loop(0,S.Deck({1020,-615,148}),S.bAirlock?.54f:.26f,.986f+.024f*FMath::Sin(Time),4475.f);
    Loop(1,S.Deck({-320,-162,203}),S.bMainPower?.45f:On?.32f:.19f,.883f,4660.f);
    Loop(2,S.Deck({-47,-192,137}),On?.32f:.08f,On?1.f:.78f,1350.f);
    Loop(3,S.Station(PPField::Refuge)+FVector(-226,-54,144),.68f,1.07f,4220.f);
    Loop(4,S.Station(PPField::Transformer)+FVector(0,-148,113),S.Trail.Cell?.24f:.44f,S.Trail.Cell?.76f:1.f,8050.f);
    Loop(5,S.Station(PPField::Mast)+FVector(112,-44,890),.24f+.63f*Wind,1.211f+.23f*Wind,8260.f);
    Loop(6,S.Station(PPField::Uplink)+FVector(-106,-92,349),.18f+.38f*Wind,.77f+.25f*Wind,7750.f);
    Loop(7,S.Deck({519,180,245}),On?.41f:.068f,.92f,1370.f);
    // Each gust sweeps past the microphone once and fades at the wrap.
    const double Phase=FMath::Frac(Time*.103f);
    const FVector Drift=Here+FVector(-2190+4380*Phase,808-1420*Phase,362+336*FMath::Sin(Phase*UE_DOUBLE_PI));
    Loop(8,Drift,S.bOutside&&!Warm()?float(FMath::Sin(Phase*UE_DOUBLE_PI))*.48f*Wind:0.f,.93f+.25f*Wind,4100.f);
    // The pump spools up when coolant starts flowing. The low flywheel note
    // follows the mesh speed even during the run-up from the stalled state.
    const float Spin=FMath::Clamp(S.RotorSpeed/363.f,0.f,1.f);
    Loop(9,S.Deck({739,2110,161}),S.Trail.Drive>=2?.35f:S.Trail.Drive==1?.17f:0.f,
        S.Trail.Drive>=2?.92f+.026f*FMath::Sin(Time*3.2f):.66f,2470.f);
    Loop(10,S.Deck({-1490,2265,205}),S.Trail.Drive>=2?.13f+.47f*Spin:0.f,.57f+.56f*Spin,3530.f);
    if((BeamWait-=Delta)<=0){
        BeamWait=FMath::FRandRange(12.f,23.f);
        const FVector Side=S.bOutside?FVector(-1909,-571,316):FVector(765,301,234);
        Source(TEXT("BeamCreak"),Origin+S.Deck(Side),.46f,FMath::FRandRange(.73f,1.06f));
    }
    if(S.bOutside&&!Rover && (BreathWait-=Delta)<=0){
        const float Strain=FMath::Max(1.f-S.Trail.Heat*.01f,bSprint?.89f:.09f);
        BreathWait=FMath::Lerp(8.34f,3.85f,Strain)+FMath::FRandRange(.02f,.59f);
        if(auto* Breath=Clips.FindRef(TEXT("Breath")).Get())
            UGameplayStatics::PlaySound2D(this,Breath,.27f+.34f*Strain,.93f+.16f*Strain);
    }
}
