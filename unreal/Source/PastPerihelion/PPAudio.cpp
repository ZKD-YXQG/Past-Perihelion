#include "PPShip.h"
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
    TEXT("Carrier"),TEXT("Deploy"),TEXT("Deck0"),TEXT("Deck1"),TEXT("Deck2"),TEXT("Crust0"),TEXT("Crust1"),TEXT("Crust2"),TEXT("BeaconPulse"),TEXT("IceStress")};
}
void APPPilot::BeginPlay(){
    Super::BeginPlay();
    if(GetNetMode()==NM_DedicatedServer)return;
    WorldSound=NewObject<USoundAttenuation>(this);
    WorldSound->Attenuation.bSpatialize=true;
    WorldSound->Attenuation.AttenuationShapeExtents=FVector(330,0,0);
    WorldSound->Attenuation.FalloffDistance=4200;
    for(const TCHAR* Id:Tracks){
        const FString Path=FString::Printf(TEXT("/Game/Acoustics/%s.%s"),Id,Id);
        if(auto* Wave=LoadObject<USoundWave>(nullptr,*Path))Clips.Add(FName(Id),Wave);
        else UE_LOG(LogTemp,Warning,TEXT("Missing audio %s"),Id);
    }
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
    for(auto& Track:Beds)if(IsValid(Track))Track->Stop();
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
    const FVector Local=GetActorLocation()-Vessel.GetActorLocation();
    const float Approach=Vessel.bAirlock && !Out && FMath::Abs(Local.X-1221.)<170. ?
        FMath::SmoothStep(325.f,788.f,float(-Local.Y)):0.f;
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
    const float Open=Out?1.f:Vessel.bAirlock?.22f:0.f;
    MixScore(Delta,Vessel,Duck);
    const float Level[]={Out?.001f:.33f,Open*(.29f+.48f*Vessel.WindStrength()),Motion*.71f};
    for(int32 i=Ventilation;i<CountBeds;i++){
        auto* Track=Beds[i].Get();
        const float Rate=i==Drive?9.f:2.2f;
        const float Gain=FMath::FInterpTo(Track->VolumeMultiplier,FMath::Max(.001f,Level[i-Ventilation]),Delta,Rate);
        Track->SetVolumeMultiplier(Gain);
        if(i==Drive)Track->SetPitchMultiplier(.68f+.54f*Motion);
    }
    if(Out){
        const FVector Here=ViewPosition()-Vessel.GetActorLocation();
        const FVector BeaconPos=Vessel.Beacon()+FVector(0,0,170);
        if(!Vessel.bSurveyed && (BeaconWait-=Delta)<=0){
            const float Distance=FVector::Dist(Here,BeaconPos);
            BeaconWait=FMath::Clamp(Distance/730.f,1.65f,5.2f);
            if(auto* Signal=Clips.FindRef(TEXT("BeaconPulse")).Get())
                UGameplayStatics::PlaySoundAtLocation(this,Signal,Vessel.GetActorLocation()+BeaconPos,.62f,1.f,0.f,WorldSound);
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
            if(Best<4300)if(auto* Crack=Clips.FindRef(TEXT("IceStress")).Get())
                UGameplayStatics::PlaySoundAtLocation(this,Crack,Vessel.Position(Point.X,Point.Y,Vessel.Height(Point.X,Point.Y)),.89f,FMath::FRandRange(.81f,1.12f),0.f,WorldSound);
        }
    }
    if(!Ready()||Rover||Speed<20.f||!GetCharacterMovement()->IsMovingOnGround()){
        StepDistance=0;return;
    }
    StepDistance+=Speed*Delta;
    const float Stride=Out?162.f:139.f;
    if(StepDistance>=Stride){
        StepDistance=FMath::Fmod(StepDistance,Stride);
        static const FName Steps[]={TEXT("Deck0"),TEXT("Deck1"),TEXT("Deck2"),TEXT("Crust0"),TEXT("Crust1"),TEXT("Crust2")};
        if(auto* Clip=Clips.FindRef(Steps[(Out?3:0)+Foot%3]).Get())
            UGameplayStatics::PlaySound2D(this,Clip,Foot%2?.48f:.57f,FMath::FRandRange(.93f,1.06f));
        Foot=(Foot+1)%6;
    }
}
