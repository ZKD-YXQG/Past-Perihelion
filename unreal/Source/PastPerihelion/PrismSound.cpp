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
    // A missing voice must remain silent. A button chime is not a line of dialogue.
    const bool bus=FCString::Strncmp(name,TEXT("P9_"),3)==0;
    const bool movement=FCString::Strncmp(name,TEXT("M11_"),4)==0;
    auto* asset=load(movement?TEXT("/Game/Prism/Meridian/"):bus?TEXT("/Game/Prism/Signals/"):TEXT("/Game/Acoustics/"),name);
    if(movement&&!asset)return nullptr;
    if(bus&&!asset)return nullptr;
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
    for(UAudioComponent* audio:Music)if(IsValid(audio)&&audio->IsPlaying())audio->FadeOut(1.42f,0.f);
    Music.Reset();
    if(state<0)return;
    const TCHAR* themes[]={TEXT("P7_MusicOrbit"),TEXT("M11_Watch"),TEXT("P7_MusicGlass"),
        TEXT("P7_MusicSnow"),TEXT("M11_Course"),TEXT("P7_MusicHome"),TEXT("M11_Dream"),
        TEXT("M11_Drift"),TEXT("M11_Table"),TEXT("M11_Flight"),TEXT("M11_Tideglass")};
    if(!ensure(state<UE_ARRAY_COUNT(themes)))return;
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
// Continuous microphone feeds. Keep one copy per sound and slew gains
// instead of restarting the song or the entire soundscape on a view change.
void APrismPawn::MeridianBroadcast(){
    if(!J.Planet.Answered()||VolumeLevel<=0)return;
    if(IsValid(Daybreak))Daybreak->FadeOut(.208f,0);
    const auto* label=J.Planet.Answer(M11::ReplyAtDawn)==1?TEXT("M11_Rain"):TEXT("M11_Marsh");
    if(auto* audio=PrismAudio::Lookup(this,label))
        Daybreak=UGameplayStatics::SpawnSound2D(this,audio,.102f*VolumeLevel,1.f,0.f,nullptr,false,true);
}
void APrismPawn::EndMeridianSounds(){
    if(IsValid(Daybreak))Daybreak->FadeOut(.577f,0);
    Daybreak=nullptr;ReplyDip=1.f;
    for(UAudioComponent* track:PortLoops)if(IsValid(track))track->FadeOut(.621f,0);
    PortLoops.Reset();
}
void APrismPawn::MeridianSounds(float dt){
    const auto& n=J.Planet;
    if(!GetWorld()->AllowAudioPlayback())return;
    const TCHAR* names[]={TEXT("M11_Surf"),TEXT("M11_Truck"),TEXT("M11_Fan"),TEXT("M11_Wake"),TEXT("P7_Drive")};
    if(PortLoops.IsEmpty())PortLoops.SetNum(UE_ARRAY_COUNT(names));
    const bool playing=IsValid(Daybreak)&&Daybreak->IsPlaying();
    if(playing)Daybreak->SetVolumeMultiplier(.102f*VolumeLevel*(Page?.37f:1.f));
    ReplyDip=FMath::FInterpTo(ReplyDip,playing?.276f:1.f,dt,playing?2.261f:.79f);
    const float amount=FMath::Abs(n.Car.Speed)/n.Car.Limit();
    const float coastal=FMath::Clamp(1.f-FMath::Abs(n.Car.Y)/760.f,.139f,1.f);
    const float gain=.1f*VolumeLevel*(Page?.26f:1.f);
    for(int i=0;i<PortLoops.Num();++i){
        auto& channel=PortLoops[i];
        float mix=0,ratio=1;
        if(!i){
            if(n.InPort())mix=.51f*coastal;
            if(n.Stage==M11::Transfer)mix=.43f*FMath::SmoothStep(48.f,53.f,n.Hop.Seconds);
        }else if(i==4&&(n.Stage==M11::Workshop||(n.Stage==M11::Hail&&n.Page==2))){
            mix=.175f;ratio=.721f;
        }else if(i==4&&n.Stage==M11::Transfer){
            mix=.06f+n.Hop.Engine*.47f;ratio=.8f+n.Hop.Engine*.174f;
        }else if(i==1+n.Car.Frame&&n.Driving()){
            ratio=.75f+.52f*amount+.117f*FMath::Abs(n.Car.LiftRate)/32.f;
            mix=.14f+amount*.43f;
        }
        if(!IsValid(channel)&&mix>0.f){
            auto* wave=PrismAudio::Lookup(this,names[i]);
            channel=wave?UGameplayStatics::SpawnSound2D(this,wave,.0001f,ratio,0,nullptr,false,true):nullptr;
        }
        if(!IsValid(channel))continue;
        channel->SetVolumeMultiplier(FMath::FInterpTo(channel->VolumeMultiplier,FMath::Max(.00001f,gain*mix),dt,i==0?1.26f:3.03f));
        channel->SetPitchMultiplier(FMath::FInterpTo(channel->PitchMultiplier,ratio,dt,4.68f));
        if(mix==0.f&&channel->VolumeMultiplier<.0003f){channel->Stop();channel=nullptr;}
    }
}
void APrismPawn::SetSound(){
    if(Score)Score->SetVolumeMultiplier(.108f*VolumeLevel);
    for(UAudioComponent* layer:{Orchestra.Get(),RingOut.Get()})
        if(IsValid(layer))layer->SetVolumeMultiplier(.0119f*MusicLevel*VolumeLevel);
}
// The MP4 contains the bridge, machinery and dialogue. Cue music at the
// first displayed frame (also on restore), never on an asynchronous OpenFile.
// Each movement has a real post-roll, so a player can stay on a task forever.
void APrismPawn::ReleaseMusic(float tail){
    PlayingMovement=-1;OffCue=0;ScorePause=-1.;
    if(!IsValid(Orchestra))return;
    if(IsValid(RingOut))RingOut->FadeOut(.108f,0.f);
    RingOut=Orchestra;Orchestra=nullptr;
    RingOut->SetPaused(false);
    RingOut->FadeOut(tail,0.f);
}
void APrismPawn::FollowPicture(float dt){
    const int id=PP7::ReelOf(J.PhaseId);
    if(id<0||!FrameLive||Page||Reading||MediaBad)return;
    if(!GetWorld()->AllowAudioPlayback()){if(ThemeId>=0)Theme(-1);return;}
    const double now=FPlatformTime::Seconds();
    if(PlayingMovement==id){
        const double drift=now-ScoreOrigin-MediaTime;
        OffCue=FMath::Abs(drift)>.28?OffCue+dt:0.f;
        if(Buffer>.035f||OffCue<.46f||MediaTime>PP7::ClipDuration[id]-.66f)return;
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_RESYNC movement=%d delta=%.3f"),id,drift);
        ReleaseMusic(.211f);
    }
    const TCHAR* pools[]={TEXT("M11_Yard"),TEXT("M11_Berth"),TEXT("M11_Approach"),
        TEXT("M11_Front"),TEXT("M11_Strike"),TEXT("M11_Land")};
    PlayingMovement=id;
    ScoreOrigin=now-MediaTime;
    if(auto* wave=PrismAudio::Lookup(this,pools[id])){
        Orchestra=UGameplayStatics::CreateSound2D(this,wave,.0119f*MusicLevel*VolumeLevel,1.f,0.f,nullptr,false,true);
        if(Orchestra){
            Orchestra->FadeIn(id==3||SeekDone?.179f:.973f,1.f,MediaTime);
            Theme(-1);
            UE_LOG(LogTemp,Display,TEXT("MERIDIAN_CUE movement=%d at=%.3f"),id,MediaTime);
            return;
        }
    }
    // Uncooked test projects retain a complete interactive music bed.
    UE_LOG(LogTemp,Warning,TEXT("MERIDIAN_MISSING_SCORE %d"),id);
    Theme(id<2?1:id<5?4:3);
}
void APrismPawn::Mix(float dt){
    FollowPicture(dt);
    if(J.Planet.Active())MeridianSounds(dt);
    ThrustSound(dt);
    SyncSpatial(dt);
    TrackAge+=dt;
    // These are independent performances. Dip into the wind before
    // changing orchestras and slew sudden weather changes on the real clock.
    FrontMix=FMath::FInterpTo(FrontMix,J.S.Flow().Storm,dt,.515f);
    const float tension=FrontMix;
    float fade=FMath::SmoothStep(0.f,1.46f,TrackAge)*(Page==PrismUI::Pause||Page==PrismUI::Works?.45f:1.f);
    float output=VolumeLevel*.1f*fade;
    float music=MusicLevel*.1f*output*ReplyDip;
    if(J.Testing()){
        const float test=J.Console.Time();
        music*=1.f-.43f*PP7::Commissioning::Envelope(test,.12f,
            float(PP7::Commissioning::Duration[J.Console.Running]),.71f,.87f);
    }
    if(J.PhaseId==PP7::Safing){
        const float left=J.Console.Remaining();
        music*=(.214f+.786f*FMath::SmoothStep(.11f,3.75f,left))*(.64f+.36f*FMath::SmoothStep(0.f,3.f,PhaseAge));
    }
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
            else{
                float drive=J.IsFlight()&&!J.Attempt?J.Throttle*J.AvailableThrust():0.f;
                if(J.Testing()&&J.Readout==1)for(int n=0;n<6;++n)drive+=J.Console.Main(n)*.29f;
                level=J.PhaseId==PP7::Safing?0.f:output*(.063f+.479f*drive);
                layer->SetPitchMultiplier(.831f+.291f*drive);
            }
        }
        layer->SetVolumeMultiplier(FMath::Max(.00002f,level));
    }
}
// The AI monitors structure-borne sound at each valve. Keep the stereo
// position on the ship as the camera rises, including the *opposite* pulse
// after release. No UI ticks or key-repeat events are used for this mix.
void APrismPawn::ThrustSound(float dt){
    const bool test=J.Testing()&&J.Readout==1;
    const bool flying=Scene==1&&Vessel&&(test||J.IsFlight())&&!J.Attempt;
    const bool audible=flying&&VolumeLevel>0&&!Page&&GetWorld()->AllowAudioPlayback();
    EngineCooldown=FMath::Max(0.f,EngineCooldown-dt);
    if(audible&&J.Throttle>=.129f&&MainLast<.129f&&EngineCooldown<=0){
        Sound(TEXT("P7_Thrust"),.207f,J.Emergency()?.82f:.912f);
        EngineCooldown=2.37f;
    }
    MainLast=flying?J.Throttle:0.f;
    if(!audible){
        for(auto& v:NozzlePickups)if(IsValid(v)&&v->IsPlaying()){v->Stop();v->SetVolumeMultiplier(.0001f);}
        return;
    }
    if(!FlightPickup){
        FlightPickup=NewObject<USoundAttenuation>(this);
        auto& a=FlightPickup->Attenuation;
        a.bSpatialize=true;a.bAttenuate=true;
        a.AttenuationShapeExtents=FVector(120000.f,0,0);
        a.FalloffDistance=118000.f;
        a.bAttenuateWithLPF=true;a.LPFRadiusMin=66000.f;a.LPFRadiusMax=160000.f;
        a.LPFFrequencyAtMin=4970.f;a.LPFFrequencyAtMax=1850.f;
        NozzlePickups.SetNum(PP7::Prop::Count);
    }
    for(int i=0;i<PP7::Prop::Count;++i){
        const auto& jet=PP7::Prop::Trim[i];
        const float duty=test?J.Console.Jet(i):J.Rigid.Valve[i];
        auto& voice=NozzlePickups[i];
        if(duty<=.01f&&(!voice||!voice->IsPlaying()))continue;
        if(!voice){
            voice=NewObject<UAudioComponent>(this);
            voice->bAutoActivate=false;voice->bAutoDestroy=false;
            voice->bAllowSpatialization=true;voice->SetAbsolute(true,true,true);
            const bool fore=jet.X>PP7::Prop::Cog;
            voice->SetSound(PrismAudio::Lookup(this,fore?TEXT("Leak"):TEXT("KeelResonance")));
            voice->SetAttenuationSettings(FlightPickup);
            voice->SetVolumeMultiplier(.0001f);
            AddInstanceComponent(voice);voice->RegisterComponent();
        }
        const auto pos=Vessel->GetActorTransform().TransformPosition(100.*FVector(jet.X,jet.Y,jet.Z));
        voice->SetWorldLocation(pos);
        const float level=duty>.01f?.1f*VolumeLevel*FMath::Sqrt(duty)*(jet.Ey?.416f:.285f):0.f;
        const float gain=FMath::FInterpTo(voice->VolumeMultiplier,level,dt,level>0?18.f:12.f);
        if(gain<.0003f&&!level){voice->Stop();voice->SetVolumeMultiplier(.0001f);continue;}
        voice->SetPitchMultiplier(.832f+.029f*float(i%5)+.167f*duty);
        voice->SetVolumeMultiplier(gain);
        if(level&&!voice->IsPlaying())voice->Play(FMath::Fmod(PhaseAge*.871f+.644f*i,6.1f));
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
void APrismPawn::BeginReel(bool compact,bool alternate){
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
        FString preview=FPaths::ProjectSavedDir()/TEXT("KeplerReels")/asset;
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
    // On the 60p HD print Media Foundation follows wall time even when
    // rendering below 30 Hz. Retain Electra for UHD seeking. Allow one
    // alternate decoder on HD open errors or an actual stall, never a loop.
    const bool system=FParse::Param(FCommandLine::Get(),TEXT("PPSystemVideo"));
    const bool electra=FParse::Param(FCommandLine::Get(),TEXT("PPElectra"));
    const bool preferSystem=system||(LowBitrate&&!electra);
    TryAlternate=LowBitrate&&!alternate&&!system&&!electra;
    Film->SetDesiredPlayerName(preferSystem!=alternate?FName(TEXT("WmfMedia")):FName(TEXT("ElectraPlayer")));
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
        if(TryAlternate){BeginReel(true,true);return;}
        CinemaMode(true);MediaBad=true;
    }
#endif
}
void APrismPawn::CloseReel(){
    if(!CarryMovement)ReleaseMusic(1.84f);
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
    // The two picture reels share a single musical take. Only a natural
    // transition can carry its play head; a skip or a save seek must re-cue.
    const bool bridge=id==2&&PlayingMovement==2&&IsValid(Orchestra)&&
        FrameLive&&!Reading&&MediaTime>=PP7::ClipDuration[2]-.17f;
    TGuardValue<bool> transition(CarryMovement,bridge);
    if(bridge){
        PlayingMovement=3;ScoreOrigin+=PP7::ClipDuration[2];OffCue=0;
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_LEGATO ring-to-front"));
    }
    Go(PP7::NextAfterReel[id]);
    if(bridge&&(Reading||MediaBad))ReleaseMusic(.68f);
}
void APrismPawn::HoldReel(bool hold){
    if(IsValid(Orchestra)){
        const double now=FPlatformTime::Seconds();
        if(hold&&ScorePause<0)ScorePause=now;
        if(!hold&&ScorePause>=0){ScoreOrigin+=now-ScorePause;ScorePause=-1.;}
        Orchestra->SetPaused(hold);
    }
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
        if(TryAlternate){BeginReel(true,true);return;}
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
    const bool medical=Scene==5&&Clinic;
    if((!field&&!room&&!medical)||!VolumeLevel||!GetWorld()->AllowAudioPlayback()){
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
        for(int i=0;i<8;++i){
            if(medical&&i==3)speaker(i,Clinic->GetActorLocation()+FVector(-95,127,216),.09f+.047f*Warmth,.638f+.251f*Warmth);
            else speaker(i,FVector::ZeroVector,0,1);
        }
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
    speaker(4,PanelPosition(P::Thermion)+FVector(0,-171,1163),s.On(P::Thermion)?.128f+.012f*air:0.f,.652f+.022f*air);
    speaker(5,PanelPosition(P::Switchyard)+FVector(0,0,217),s.On(P::Switchyard)?.153f:0.f,.87f+s.Threads()*.061f);
    speaker(6,PanelPosition(P::Geothermal)+FVector(-851,707,764),s.On(P::Geothermal)?.22f:0.f,.813f);
    speaker(7,PanelPosition(P::Berths)+FVector(-460,2262,390),.093f+air*.22f,.77f);
}
