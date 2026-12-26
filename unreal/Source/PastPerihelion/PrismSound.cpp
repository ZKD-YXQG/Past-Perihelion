// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PrismLexicon.h"
#include "PrismTransport.h"
#include "ColdCinema.h"
#include "MediaPlayer.h"
#include "FileMediaSource.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectGlobals.h"

namespace PrismAudio {
const TCHAR* ReelNames[]={TEXT("Yard"),TEXT("Berth"),TEXT("Approach"),TEXT("Front"),TEXT("Strike"),TEXT("Land")};
USoundBase* Lookup(APrismPawn* p,const TCHAR* name){
    if(auto* existing=p->Waves.Find(FName(name)))return existing->Get();
    auto load=[](const FString& base,const TCHAR* key)->USoundBase*{
        FString route=base+key;
        if(!FPackageName::DoesPackageExist(route))return nullptr;
        return LoadObject<USoundBase>(nullptr,*(route+TEXT(".")+key));
    };
    USoundBase* asset=load(TEXT("/Game/Acoustics/"),name);
    if(!asset){
        // A source-only build can still give feedback before the score is printed.
        FString key(name);
        asset=load(TEXT("/Game/Acoustics/"),key.StartsWith(TEXT("P7_Music"))?TEXT("BT_Hush"):
            key==TEXT("P7_Storm")?TEXT("Spindrift"):key==TEXT("P7_Deny")?TEXT("Jammed"):TEXT("Tap"));
    }
    p->Waves.Add(FName(name),asset);return asset;
}
}
void APrismPawn::Sound(const TCHAR* asset,float gain,float pitch){
    if(VolumeLevel<=0)return;
    if(auto* wave=PrismAudio::Lookup(this,asset))
        UGameplayStatics::PlaySound2D(this,wave,gain*.096f*VolumeLevel,pitch);
}
void APrismPawn::Theme(int32 state){
    if(ThemeId==state)return;
    ThemeId=state;TrackAge=0;
    if(state==3)FrontMix=J.S.Flow().Storm;
    for(UAudioComponent* audio:Music)if(IsValid(audio)&&audio->IsPlaying())audio->FadeOut(.89f,0.f);
    Music.Reset();
    if(state<0)return;
    const TCHAR* themes[]={TEXT("P7_MusicOrbit"),TEXT("P7_MusicNavigation"),TEXT("P7_MusicGlass"),TEXT("P7_MusicSnow"),TEXT("P7_MusicFail"),TEXT("P7_MusicHome")};
    auto place=[&](const TCHAR* name){
        auto* wave=PrismAudio::Lookup(this,name);
        auto* layer=wave?UGameplayStatics::SpawnSound2D(this,wave,.0001f,1.f,0.f,nullptr,false,true):nullptr;
        Music.Add(layer);
    };
    place(themes[state]);
    if(state==3){place(TEXT("P7_Outside"));place(TEXT("P7_MusicCold"));place(TEXT("P7_Load"));}
    else if(state==1||state==4)place(TEXT("P7_Drive"));
    else if(state==2)place(TEXT("P7_Mind"));
}
void APrismPawn::SetSound(){
    if(Score)Score->SetVolumeMultiplier(.113f*VolumeLevel);
}
void APrismPawn::Mix(float dt){
    SyncSpatial(dt);
    TrackAge+=dt;
    // These are independent performances. Dip into the wind before
    // changing orchestras and slew sudden weather changes on the real clock.
    FrontMix=FMath::FInterpTo(FrontMix,J.S.Flow().Storm,dt,.515f);
    const float tension=FrontMix;
    float fade=FMath::SmoothStep(0.f,1.46f,TrackAge)*(Page==PrismUI::Pause?.45f:1.f);
    float output=VolumeLevel*.1f*fade;
    const float music=MusicLevel*.1f*output;
    for(int32 i=0;i<Music.Num();++i){
        auto* layer=Music[i].Get();if(!IsValid(layer))continue;
        float level=music*(ThemeId==3?.56f:.74f);
        if(ThemeId==3){
            if(!i)level*=1.f-FMath::SmoothStep(.13f,.50f,tension);
            else if(i==1)level=output*(.201f+tension*.362f);
            else if(i==2)level=music*.729f*FMath::SmoothStep(.431f,.833f,tension);
            else level=output*(.053f+.073f*J.S.Threads());
        }else if(i==1){
            if(ThemeId==2)level=output*.229f;
            else{level=output*(.127f+.389f*J.Throttle);layer->SetPitchMultiplier(.891f+.241f*J.Throttle);}
        }
        layer->SetVolumeMultiplier(FMath::Max(.00002f,level));
    }
}
void APrismPawn::CinemaMode(bool on){
    if(auto* view=GetWorld()?GetWorld()->GetGameViewport():nullptr){
        if(on&&!view->bDisableWorldRendering){WorldOff=true;view->bDisableWorldRendering=true;}
        else if(!on&&WorldOff){view->bDisableWorldRendering=false;WorldOff=false;}
    }
}
void APrismPawn::BeginTranscript(){
    const int id=PP7::ReelOf(J.PhaseId);
    if(id<0)return;
    CloseReel();CinemaMode(true);
    LogStart=0;MediaTime=0;
    while(const auto* cue=EosText::LogCue(id,LogStart+3)){
        if(cue->A>ResumeAt+.001f)break;
        LogStart+=3;
    }
    if(const auto* cue=EosText::LogCue(id,LogStart))MediaTime=cue->A;
    Reading=true;FrameLive=true;
    UE_LOG(LogTemp,Display,TEXT("PRISM_READER reel=%d line=%d"),id,LogStart);
}
void APrismPawn::MarkReelEnd(){
    // Never tear down the player during its own event dispatch.
    ReelEndSignal=true;
}
void APrismPawn::BeginReel(bool compact){
    const int32 id=PP7::ReelOf(J.PhaseId);if(id<0)return;
    LowBitrate=compact;ReelEndSignal=false;FrameLive=false;MediaTime=0;Buffer=0;MediaBad=false;SeekDone=false;
    if(MoviePlan==2&&!compact){BeginTranscript();return;}
    CinemaMode(true);
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    NativeReel=PPFilm::Begin(id+1,ResumeAt);
    MediaBad=!NativeReel;return;
#else
    const FString name=PrismAudio::ReelNames[id];
    auto fileFor=[&](bool small){
        const FString asset=name+(small?TEXT("_HD.mp4"):TEXT("_4K.mp4"));
#if WITH_EDITOR
        FString preview=FPaths::ProjectSavedDir()/TEXT("PrismReels")/asset;
        if(IFileManager::Get().FileExists(*preview))return preview;
#endif
        return FPaths::ProjectContentDir()/TEXT("Movies")/asset;
    };
#if PLATFORM_WINDOWS
    LowBitrate=compact||MoviePlan==1||FParse::Param(FCommandLine::Get(),TEXT("PPCompact"))||!IFileManager::Get().FileExists(*fileFor(false));
#else
    LowBitrate=true;
#endif
    Film=NewObject<UMediaPlayer>(this);Film->PlayOnOpen=true;Film->SetLooping(false);
    Film->OnEndReached.AddUniqueDynamic(this,&APrismPawn::MarkReelEnd);
#if PLATFORM_WINDOWS
    // Preserve the system backend as the compatibility path. Seeking
    // through it after a cold 4K open can advance the clock while buffering.
    Film->SetDesiredPlayerName(!compact&&!FParse::Param(FCommandLine::Get(),TEXT("PPSystemVideo"))?
        FName(TEXT("ElectraPlayer")):FName(TEXT("WmfMedia")));
#endif
    Picture=NewObject<UMediaTexture>(this);Picture->AutoClear=true;Picture->NewStyleOutput=true;
    Picture->SRGB=true;Picture->SetMediaPlayer(Film);Picture->UpdateResource();
    Score=NewObject<UMediaSoundComponent>(this);AddInstanceComponent(Score);
    Score->bAllowSpatialization=false;Score->bAutoActivate=true;Score->SetMediaPlayer(Film);
    Score->RegisterComponent();Score->Start();SetSound();
    // Give the decoder the resume point before the first samples are
    // queued. A seek after the first 4K frame can flush the running reader.
    bool opened=false;
    if(ResumeAt>.5f){
        auto* source=NewObject<UFileMediaSource>(Film);
        source->SetFilePath(fileFor(LowBitrate));
        FMediaPlayerOptions options;
        options.SeekTime=FTimespan::FromSeconds(ResumeAt);
        options.SeekTimeType=EMediaPlayerOptionSeekTimeType::RelativeToStartTime;
        SeekDone=true;Score->SetVolumeMultiplier(.00001f);
        opened=Film->OpenSourceWithOptions(source,options);
    }else opened=Film->OpenFile(fileFor(LowBitrate));
    if(!opened){
        CloseReel();
        if(!LowBitrate){BeginReel(true);return;}
        CinemaMode(true);MediaBad=true;
    }
#endif
}
void APrismPawn::CloseReel(){
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    if(NativeReel){PPFilm::Close(NativeReel);NativeReel=0;}
#endif
    if(Score){Score->Stop();Score->SetMediaPlayer(nullptr);Score->DestroyComponent();Score=nullptr;}
    if(Picture){Picture->SetMediaPlayer(nullptr);Picture=nullptr;}
    if(Film){
        Film->OnEndReached.RemoveDynamic(this,&APrismPawn::MarkReelEnd);
        Film->Close();Film=nullptr;
    }
    ReelEndSignal=false;
    CinemaMode(false);FrameLive=false;MediaBad=false;Reading=false;
}
void APrismPawn::EndReel(){
    const int32 id=PP7::ReelOf(J.PhaseId);if(id<0)return;
    UE_LOG(LogTemp,Display,TEXT("PRISM_CUT %d t=%.2f"),id,MediaTime);
    CloseReel();Go(PP7::NextAfterReel[id]);
}
void APrismPawn::HoldReel(bool hold){
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    if(NativeReel)PPFilm::Hold(NativeReel,hold);
#endif
    if(!Film)return;
    Film->PlayOnOpen=!hold;
    if(hold)Film->Pause();else Film->Play();
    Buffer=0;
}
void APrismPawn::ReelTick(float dt){
    if(Reading||MediaBad)return;
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    if(NativeReel){
        const int32 status=PPFilm::Event(NativeReel);
        if(status==1){FrameLive=true;MediaTime=PPFilm::Time(NativeReel);Buffer=0;}
        else if(status==2){EndReel();return;}
        else if(status==3||(Buffer+=dt)>10){CloseReel();MediaBad=true;}
    }
#else
    if(!Film)return;
    const float t=float(Film->GetTime().GetTotalSeconds());
    const float duration=float(Film->GetDuration().GetTotalSeconds());
    if(PP7::CompletedFilm(FrameLive,ReelEndSignal,Film->HasError(),Film->IsPlaying(),duration,FMath::Max(MediaTime,t),Buffer)){
        UE_LOG(LogTemp,Display,TEXT("PRISM_EOS reel=%d event=%d duration=%.3f sample=%.3f prior=%.3f"),
            PP7::ReelOf(J.PhaseId),int32(ReelEndSignal),duration,t,MediaTime);
        if(duration>1.f)MediaTime=duration;
        EndReel();return;
    }
    const bool seeking=SeekDone&&!FrameLive&&t+.25f<ResumeAt&&Film->SupportsSeeking();
    if(!seeking&&!Film->HasError()&&Picture&&Picture->GetWidth()>180&&t>MediaTime+.0008f){
        if(!FrameLive){
            UE_LOG(LogTemp,Display,TEXT("PRISM_PLAY reel=%d size=%dx%d audio=%d duration=%.3f"),PP7::ReelOf(J.PhaseId),
                Picture->GetWidth(),Picture->GetHeight(),Film->GetNumTracks(EMediaPlayerTrack::Audio),duration);
            if(SeekDone){
                SetSound();
                UE_LOG(LogTemp,Display,TEXT("PRISM_RESUME engine=%s goal=%.3f actual=%.3f"),*Film->GetPlayerName().ToString(),ResumeAt,t);
            }
        }
        FrameLive=true;MediaTime=t;Buffer=0;
    }else Buffer+=dt;
    if(Film->HasError()||Buffer>(FrameLive?4.62f:9.f)){
        UE_LOG(LogTemp,Warning,TEXT("PRISM_PLAYER_STALL engine=%s t=%.2f previous=%.2f goal=%.2f audio=%d playing=%d"),
            *Film->GetPlayerName().ToString(),t,MediaTime,ResumeAt,Film->GetNumTracks(EMediaPlayerTrack::Audio),int32(Film->IsPlaying()));
        bool small=LowBitrate;ResumeAt=FMath::Max(ResumeAt,MediaTime);CloseReel();
        if(!small){BeginReel(true);return;}
        CinemaMode(true);MediaBad=true;
    }
#endif
}


// Field sound follows the physical camera. Only UI, music and the wind bed
// are listener-relative. Emitters use the project's recorded mono sources.
void APrismPawn::Spot(const TCHAR* key,FVector where,float gain,float pitch){
    if(!CloseField||VolumeLevel<1)return;
    if(auto* wave=PrismAudio::Lookup(this,key))
        UGameplayStatics::PlaySoundAtLocation(this,wave,where,gain*VolumeLevel*.1f,pitch,0.f,CloseField);
}
void APrismPawn::SyncSpatial(float dt){
    namespace P=PP7;
    const bool field=Scene==3&&Members.Num()==P::Units;
    const bool room=Scene==4;
    if((!field&&!room)||!VolumeLevel||!GetWorld()->AllowAudioPlayback()){
        for(auto& player:Ambience)if(IsValid(player)&&player->IsPlaying())player->Stop();
        for(auto& prev:PreviousBoot)prev=FVector::ZeroVector;
        return;
    }
    if(Ambience.IsEmpty()){
        auto make=[&](float range,float falloff){
            auto* profile=NewObject<USoundAttenuation>(this);
            auto& a=profile->Attenuation;
            a.bSpatialize=true;a.bAttenuate=true;
            a.AttenuationShapeExtents=FVector(range,0,0);
            a.FalloffDistance=falloff;
            a.bAttenuateWithLPF=true;a.bEnableLogFrequencyScaling=true;
            a.LPFRadiusMin=range;a.LPFRadiusMax=range+falloff;
            a.LPFFrequencyAtMin=18500;a.LPFFrequencyAtMax=1640;
            a.bEnableOcclusion=true;a.OcclusionTraceChannel=ECC_Visibility;
            a.bUseComplexCollisionForOcclusion=false;
            a.OcclusionLowPassFilterFrequency=1100;
            a.OcclusionVolumeAttenuation=.26f;
            a.OcclusionInterpolationTime=.196f;
            return profile;
        };
        CloseField=make(283.f,1421.f);FarField=make(473.f,3516.f);
        const TCHAR* paths[]={TEXT("Drive"),TEXT("Drive"),TEXT("Drive"),TEXT("Fan"),TEXT("Aeolian"),
            TEXT("Induction"),TEXT("Leak"),TEXT("KeelResonance"),TEXT("Induction")};
        for(int i=0;i<UE_ARRAY_COUNT(paths);++i){
            auto* speaker=NewObject<UAudioComponent>(this);
            speaker->bAutoActivate=false;speaker->bAutoDestroy=false;
            speaker->bAllowSpatialization=true;speaker->SetAbsolute(true,true,true);
            speaker->SetSound(PrismAudio::Lookup(this,paths[i]));
            speaker->SetAttenuationSettings(i<3||i==8?CloseField.Get():FarField.Get());
            speaker->SetVolumeMultiplier(.0001f);
            AddInstanceComponent(speaker);speaker->RegisterComponent();Ambience.Add(speaker);
        }
        UE_LOG(LogTemp,Display,TEXT("PRISM_SPATIAL sources=%d"),Ambience.Num());
    }
#if WITH_EDITOR
    if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("PrismStereo")))return;
#endif
    const float master=VolumeLevel*.1f*(Page==PrismUI::Pause?.16f:1.f);
    auto speaker=[&](int i,FVector p,float gain,float rate){
        auto* v=Ambience[i].Get();
        if(!IsValid(v))return;
        if(FVector::DistSquared(LastEye,p)>FMath::Square(i<3||i==8?1704.:3989.))gain=0;
        if(gain<=0.f&&!v->IsPlaying())return;
        auto amount=FMath::FInterpTo(v->VolumeMultiplier,master*gain,dt,10.6f);
        if(amount<.00028f&&gain<=0.f){v->Stop();return;}
        if(gain>0.f)v->SetWorldLocation(p);
        v->SetPitchMultiplier(rate);v->SetVolumeMultiplier(amount);
        if(gain>0.f&&!v->IsPlaying())v->Play();
    };
    const auto& s=J.S;
    const float air=s.Flow().Storm;
    speaker(8,room?ReserveRoom->GetActorLocation()+FVector(-88,0,179):FVector::ZeroVector,room?.133f:0.f,
        .77f+.05f*P::Bits(Contacts)+FMath::Min(PowerFlash,.72f)*.19f);
    if(!field){
        for(int i=0;i<8;++i)speaker(i,FVector::ZeroVector,0,1);
        for(auto& prev:PreviousBoot)prev=FVector::ZeroVector;
        return;
    }
    for(int i=0;i<3;++i){
        const int rig=i+P::Rook;
        const auto& agent=s.A[rig];
        auto* obj=Members[rig].Get();
        const bool moving=Coda()?s.Finish==P::PassageSouth&&CodaAge<14.f:
            Pace&&(agent.Out||agent.Duty==P::Return)&&!Page;
        const float drive=Remote==rig?FMath::Clamp(FMath::Abs(RigSpeed)/139.f+FMath::Abs(TurnSpeed)/194.f,.0f,1.f):moving?.72f:.0f;
        float level=drive*.249f+(Remote==rig?.046f:agent.Duty&&Pace?.063f:0.f);
        speaker(i,obj->GetActorLocation(),obj->IsHidden()?0.f:level,.73f+drive*.409f-i*.043f);
        const auto* person=Members[i].Get();
        const FVector current=person->GetActorLocation();
        const double distance=FVector::Dist2D(current,PreviousBoot[i]);
        FootTime[i]+=dt;PreviousBoot[i]=current;
        if(person->IsHidden()||distance>74.||FVector::DistSquared(current,LastEye)>1530.*1530.){ToHeel[i]=0;continue;}
        ToHeel[i]+=float(distance);
        if(ToHeel[i]<57.5f||FootTime[i]<.247f)continue;
        ToHeel[i]=FMath::Fmod(ToHeel[i],57.5f);FootTime[i]=0.f;
        const int step=Heel[i]++%6;
        const FVector foot=current+person->GetActorRightVector()*(step%2?12.:-12.)-FVector(0,0,78);
        Spot(*FString::Printf(TEXT("Powder%d"),(step*5+i*3)%6),foot,.229f+.029f*air,.872f+.023f*step);
    }
    speaker(3,Surveyor->GetActorLocation(),Surveyor->IsHidden()?0.f:.244f,1.32f);
    speaker(4,PanelPosition(P::Wind)+FVector(0,-171,1163),s.On(P::Wind)?.227f+.108f*air:0.f,.811f+.43f*air);
    speaker(5,PanelPosition(P::Switchyard)+FVector(0,0,217),s.On(P::Switchyard)?.153f:0.f,.87f+s.Threads()*.061f);
    speaker(6,PanelPosition(P::Geothermal)+FVector(-851,707,764),s.On(P::Geothermal)?.22f:0.f,.813f);
    speaker(7,PanelPosition(P::Berths)+FVector(-460,2262,390),.093f+air*.22f,.77f);
}
