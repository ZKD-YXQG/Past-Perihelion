#include "PPShip.h"
#include "ColdCinema.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Misc/Paths.h"
#include "RiftParticles.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"

namespace {
constexpr double StrikeAt=10.4, TouchAt=24.6, SlideSeconds=3.85;
const FVector Tile(-11100,-3940,380);
FTransform HullPose(double T){
    const FVector End=APPShip::Deck({0,4540,-190});
    const double dt=T-TouchAt,hit=T-StrikeAt;
    const double Slide=FMath::Clamp(dt/SlideSeconds,0.,1.);
    const double S=FMath::Square(1.-Slide);
    const double X=End.X+(dt<0?-14200+dt*7376:-14200*S);
    const double Z=End.Z+(dt<0?6169-3205*dt-29*dt*dt:6169*S);
    const double F=FMath::SmoothStep(0.,1.,FMath::Clamp(hit/(TouchAt-StrikeAt),0.,1.));
    const double Spin=hit>0?FMath::Sin(3.3*hit)*FMath::Exp(-.64*hit):0.;
    const double Lurch=dt>0?FMath::Sin(7.*dt)*FMath::Exp(-1.5*dt):0.;
    const FRotator R(-1.-9.4*F+2.9*Slide+4.2*Spin+2.7*Lurch,
        2.9*FMath::Sin(5.5*F)*(1.-Slide),-1.8-8.7*F+Spin*18+20*FMath::Sin(F*UE_DOUBLE_PI*2.)-3.7*Lurch);
    return FTransform(R,FVector(X,End.Y+FMath::Sin(F*UE_DOUBLE_PI)*2250,Z));
}
FTransform PanelFrame(FTransform Pose,FVector Base){
    return FTransform(Pose.GetRotation()*FRotator(0,0,13.22).Quaternion(),Base+Pose.TransformPosition({-14920,-4260,2270}));
}
FTransform StrikeFrame(FTransform Pose,FVector Base){
    return FTransform(Pose.GetRotation()*FRotator(0,0,-90).Quaternion(),Base+Pose.TransformPosition(Tile));
}
}
void APPShip::StartFlight(){
    TInlineComponentArray<UPrimitiveComponent*> Parts;
    GetComponents(Parts);
    for(auto* Item:Parts){
        if(Item->IsVisible() && (Item==WreckSkin || Item->Bounds.SphereRadius<5900) && !Item->IsAttachedTo(Firmament)){
            SiteParts.Add(Item);Item->SetVisibility(false);
        }
    }
    WreckSkin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GroundCover->SetVisibility(false);DriftRocks->SetVisibility(false);
    Dome->SetScalarParameterValue(TEXT("OrbitDeck"),1.f);
    auto Spawn=[&](const TCHAR* Model){
        auto* Vehicle=GetWorld()->SpawnActor<AActor>();
        auto* Base=NewObject<USceneComponent>(Vehicle);
        Vehicle->SetRootComponent(Base);Base->RegisterComponent();
        MountModel(Vehicle,Model);return Vehicle;
    };
    Bolide=Spawn(TEXT("Bolide"));Flight=Spawn(TEXT("ArkFlight"));
    Flash=Lamp(FVector::ZeroVector,FLinearColor(1,.22f,.046f),0,8620);
    Plume=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Plume);Plume->SetupAttachment(RootComponent);
    Plume->SetCollisionEnabled(ECollisionEnabled::NoCollision);Plume->SetCastShadow(false);
    Plume->SetMaterial(0,Puff);Plume->RegisterComponent();
    ShearedWing.Solar(*this,PanelFrame(HullPose(0),GetActorLocation()));
    Armor.Form(*this,TEXT("Port"),StrikeFrame(HullPose(0),GetActorLocation()),FVector2D(1745,1085),95,56,2003,false);
    // A second, independently fractured sheet is at the first contact with the pressure ridge.
    const FVector Foot=HullPose(TouchAt).TransformPosition(FVector(23600,-1420,-1580));
    const double H=Height(Foot.X,Foot.Y);
    ShelfIce.Form(*this,TEXT("Ridge"),FTransform(FRotator(-3,0,-4),Position(Foot.X,Foot.Y,H+78)),FVector2D(2640,3000),221,65,54,true);
    FilmTime=0;
}
void APPShip::RevealSite(){
    for(auto& Part:SiteParts)if(Part)Part->SetVisibility(true);
    SiteParts.Reset();
    WreckSkin->SetVisibility(true);WreckSkin->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}
void APPShip::EndFlight(){
    GroundCover->SetVisibility(true);DriftRocks->SetVisibility(true);
    Dome->SetScalarParameterValue(TEXT("OrbitDeck"),0.f);
    RevealSite();SetAir(0,.23f);
    if(Bolide)Bolide->Destroy();
    if(Flight)Flight->Destroy();
    if(Plume)Plume->DestroyComponent();
    if(Flash)Flash->DestroyComponent();
    Armor.Clear();ShearedWing.Clear();ShelfIce.Clear();Bolide=nullptr;Flight=nullptr;Plume=nullptr;Flash=nullptr;
}
void APPShip::Shot(float T,UCameraComponent* Lens){
    const float Delta=FMath::Max(.0001f,T-FilmTime);
    const double Hit=T-StrikeAt,Ground=T-TouchAt;
    const FTransform Pose=HullPose(T);
    const FVector ShipAt=Pose.GetLocation();
    const FVector Base=GetActorLocation();
    const FVector Target=Pose.TransformPosition(Tile);
    const auto At=[&](FVector P){return Pose.TransformPosition(P);};
    const FVector Velocity=(ShipAt-HullPose(T-.01).GetLocation())*100.;
    const FVector Approach=FVector(-.34,-.86,.58).GetSafeNormal();
    const FVector Meteor=Target+Approach*(525.-Hit*5620.);
    Flight->SetActorLocationAndRotation(Base+ShipAt,Pose.GetRotation());
    const bool Rest=Ground>=SlideSeconds;
    Flight->SetActorHiddenInGame(Rest);
    if(Rest&&!SiteParts.IsEmpty()){RevealSite();Armor.Clear();ShearedWing.Clear();}
    Bolide->SetActorLocationAndRotation(Base+Meteor,FRotator(T*41,T*27,T*23));
    Bolide->SetActorHiddenInGame(Hit>.04 || T<4.15f);
    Armor.Move(StrikeFrame(Pose,Base));
    ShearedWing.Move(PanelFrame(Pose,Base));
    if(!Rest && Armor.Fired && !ShearedWing.Fired && Hit>.17){
        ShearedWing.Strike(Base+At({-12600,-4520,2170}),Velocity,FVector(-.32,-1,.54),13550,1590);
    }
    // Check signed approach against the plate at the current frame (swept distance).
    if(!Rest && !Armor.Fired && ((Meteor-Target)|Approach)<=525.){
        Armor.Strike(Base+Target,Velocity,FVector(-.35,-1,.31),1780.,2380.);
    }
    if(!ShelfIce.Fired && Ground>=0){
        const FVector Tip=At(FVector(23600,-1420,-1580));
        const double Impact=FMath::Clamp(FMath::Abs(Velocity.Z),2400.,3900.);
        ShelfIce.Strike(Position(Tip.X,Tip.Y,Height(Tip.X,Tip.Y)+78),FVector(1660,-217,0),FVector(.38,-.48,.93),3990.,Impact);
    }
    if(T>=17.8f && FilmTime<17.8f){
        GroundCover->SetVisibility(true);DriftRocks->SetVisibility(true);
        Dome->SetScalarParameterValue(TEXT("OrbitDeck"),0.f);
    }
    Armor.Advance(Delta);ShearedWing.Advance(Delta);ShelfIce.Advance(Delta);
    SetAir(1.f-FMath::SmoothStep(7.5f,22.f,T),FMath::SmoothStep(14.f,25.f,T)*.28f);
    // Pan past the planet, cross-cut to the drive pack, follow the collision,
    // then drop to a fixed camera on the moon for the final impact.
    FVector Eye,Focus;
    double Roll=0;
    float Fov=58;
    if(T<5.2f){
        Eye=ShipAt+FVector(-31100+1450*T,36500-920*T,-8760+530*T);
        Focus=ShipAt+FVector(-3220+620*T,0,780);
        Fov=64.f-.87f*T;Roll=2.5-T*.59;
    }else if(T<8.f){
        const double A=T-5.2;
        Eye=At({-31200+860*A,-11900-1420*A,3630+510*A});
        Focus=At({-17300+1780*A,-1390,1070});
        Roll=6.-A*3;Fov=69;
    }else if(T<13.4){
        Eye=At({-5670+(T-8)*950,-16100-(T-8)*480,4630-(T-8)*615});
        Focus=Target+FVector(-110,-210,800-FMath::SmoothStep(8.f,10.5f,T)*680);
        Fov=52+FMath::SmoothStep(10.35f,11.65f,T)*14;
    }else if(T<17.8){
        const double A=T-13.4;
        Eye=ShipAt+FVector(-8910+3550*A,-27960,5720-1160*A);
        Focus=ShipAt+FVector(-7640+1740*A,0,0);
        Roll=-6+2*A;Fov=65;
    }else if(T<21.8){
        const double A=T-17.8;
        Eye=ShipAt+FVector(-32300,-9300-2100*A,6800-344*A);
        Focus=ShipAt+FVector(-3960,0,-4250+670*A);Fov=76;
    }else if(T<25.56){
        Eye=FVector(21380,-10360,2280);
        Focus=At(FVector(20210,-1460,-1360));Fov=75.f;
    }else if(T<29.68){
        Eye=FVector(-3020,-33840,1540+120*(T-25.56));
        Focus=FVector(ShipAt.X*.47,3370,2300);Fov=75;
    }else{
        const double A=T-29.68;
        Eye=FVector(2800-A*305,-7820+A*960,222+A*14);
        Focus=FVector(1110,-351,1430-A*229);
        Fov=67.f;Roll=-1.6;
    }
    const double J=(Hit>0?1.26*FMath::Exp(-Hit*1.87):0)+(Ground>0?1.68*FMath::Exp(-Ground*1.18):0);
    const FRotator Aim=(Focus-Eye).Rotation()+FRotator(J*FMath::Sin(58*T),J*.72*FMath::Cos(T*37),Roll+J*1.82*FMath::Sin(24*T));
    Lens->SetWorldLocationAndRotation(Base+Eye,Aim);
    Lens->SetFieldOfView(Fov);Firmament->SetRelativeLocation(Eye);
    Flash->SetRelativeLocation(Target+FVector(0,-1175,410));
    Flash->SetIntensity(Hit<0?0.f:float(1.35e8*FMath::Exp(-Hit*3.)+5.2e6*FMath::Exp(-Hit*.21)));
    FPPBillboards Batch;
    const FVector Right=FRotationMatrix(Aim).GetUnitAxis(EAxis::Y),Up=FRotationMatrix(Aim).GetUnitAxis(EAxis::Z);
    auto Cloud=[&](FVector P,double Width,double HeightPx,FColor Color,int Style,double Seed){
        Batch.Quad(P,Right*Width,Up*HeightPx,Color,Style,Seed);
    };
    FRandomStream R(3329);
    auto U=[&](){return double(R.FRand());};
    // Expanding exhaust lobes are oriented along the common engine axis.
    for(int k=0;k<6;k++){
        static const FVector Jets[]={{-25000,0,1360},{-24650,0,-1810},{-24100,-3930,970},{-24100,3930,970},{-23330,-2860,-1910},{-23330,2860,-1910}};
        const double Strength=FMath::Clamp(1.-(Hit-.13*k)*(k==2?4.:.44),0.,1.);
        if(Strength<=0)continue;
        for(int j=0;j<12;j++){
            const double Age=FMath::Frac(T*1.75+j/12.);
            const double W=(k<2?1810:k<4?1400:920)*(1.-Age*.4)*Strength;
            Cloud(At(Jets[k]+FVector(-123-Age*6200,0,0)),W,W,FColor(41,155,255,uint8(192*(1.-Age)*Strength)),1,j);
        }
    }
    if(Hit<0 && T>4.15f)for(int i=0;i<47;i++){
        const double A=(i+1)/47.;
        const FVector V=Meteor+Approach*(318+6350*A)+R.VRand()*(72+380*A);
        const double W=429*(1.-A*.74);
        Cloud(V,W,W,FColor(255,144,44,uint8((1.-A)*220)),2,i);
    }
    if(Hit>=0&&!Rest){
        // Long-lived curls trail the breach; short-lived incandescent fragments
        // are separate from the colliding Voronoi plates.
        for(int i=0;i<112;i++){
            const double A=FMath::Frac(i*.6724+Hit*.327);
            const double Life=FMath::Min(Hit*2.,1.)*(1.-.55*FMath::SmoothStep(4.,13.,Hit));
            const auto ScatterVec=R.VRand();
            if(A*3>Hit)continue;
            const FVector P=Target+FVector(-14900*A,-500-1560*A,3070*A)+ScatterVec*(339+1790*A);
            const double W=(744+2810*A)*Life;
            Cloud(P,W,W*.85,FColor(19,21,25,uint8(145*(1.-A))),0,i*.73);
        }
        for(int i=0;i<74;i++){
            const double A=FMath::Frac(i*.574+T*.86);
            const double Life=1.-.76*FMath::SmoothStep(1.,7.,Hit);
            const double W=(290+1140*FMath::Exp(-Hit*1.44)+470*U())*(1.-A*.63);
            const FVector P=Target+FVector(-7200*A*Life,-720+200*U(),365*A)+R.VRand()*(300+400*A);
            Cloud(P,W*1.7,W,FColor(255,154,57,uint8((1.-A)*240*Life)),2,i);
        }
        for(int i=0;i<127;++i){
            const FVector V(-544-6200*U(),-5400*U(),4860*(U()-.2));
            const double A=Hit-.39*U();
            if(A<0||A>2.5)continue;
            const FVector P=Target+V*A-FVector(0,0,480*A*A);
            Batch.Quad(P,V*.033,Up*11,FColor(255,139,46,uint8(240*(1-A/2.5))),3);
        }
    }
    if(Ground>-.16){
        R.Initialize(1919);
        for(int i=0;i<184;++i){
            const double Birth=U()*3.8;
            const double A=Ground-Birth;
            const double Across=U(),Wide=U(),Run=U();
            if(A<0||A>6.2)continue;
            const double HeightPulse=FMath::Max(0.,(2190*Wide+1410)*A-588*A*A);
            const FVector P(10920-5770*Birth+Run*2210-1280*A,2660-(910+2810*Across)*A,410+HeightPulse*.79);
            const double W=(425+FMath::Sqrt(A)*1520)*(.62+Run*.45);
            Cloud(P,W*1.25,W*.78,FColor(184,202,213,uint8(151*FMath::SmoothStep(0.,.22,A)*(1.-FMath::SmoothStep(2.1,6.2,A)))),0,i);
        }
    }
    if(Rest){
        R.Initialize(6595);
        for(int i=0;i<42;i++){
            const double A=FMath::Frac(T*.091+i*.618);
            Cloud(Target+FVector(3080*A,-1220*A,7210*A)+R.VRand()*715,760+1520*A,810+1720*A,FColor(18,19,23,uint8(163*(1.-A))),0,i);
        }
    }
    Batch.Flush(Plume);
    FilmTime=T;
}
bool APPPilot::StartFilm(bool Compact){
    bNative4K=false;
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    NativeReel=PPFilm::Begin();
    if(NativeReel){
        BufferSeconds=0;bHadFrame=false;
        UE_LOG(LogTemp,Display,TEXT("PP_CINEMA Request %d"),NativeReel);
        return true;
    }
    return false;
#else
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("RecordDescent"))||FParse::Param(FCommandLine::Get(),TEXT("SignalCheck"))||
       FParse::Param(FCommandLine::Get(),TEXT("TraverseCheck"))||FParse::Param(FCommandLine::Get(),TEXT("ShortFlight")))return false;
#endif
    FString File=FPaths::ProjectContentDir()/TEXT("Movies/Vigil.mp4");
#if PLATFORM_WINDOWS
    FString Master=FPaths::ProjectContentDir()/TEXT("Movies/Equator4K.mp4");
#if WITH_EDITOR
    Master=FPaths::ProjectSavedDir()/TEXT("Cinema/Equator-3840x1608-60p.mp4");
    if(FParse::Param(FCommandLine::Get(),TEXT("PPCodecCheck")))Master=FPaths::ProjectSavedDir()/TEXT("Cinema/CodecCheck006.mp4");
#endif
    if(!Compact&&!FParse::Param(FCommandLine::Get(),TEXT("PPCompact"))&&IFileManager::Get().FileExists(*Master)){
        File=Master;bNative4K=true;
    }
#endif
    Projection=NewObject<UMediaPlayer>(this);
    Projection->PlayOnOpen=true;Projection->SetLooping(false);
    Picture=NewObject<UMediaTexture>(this);
    Picture->AutoClear=true;Picture->NewStyleOutput=true;Picture->SRGB=true;
    Picture->SetMediaPlayer(Projection);Picture->UpdateResource();
    Soundtrack=NewObject<UMediaSoundComponent>(this);AddInstanceComponent(Soundtrack);
    Soundtrack->bAllowSpatialization=false;Soundtrack->bAutoActivate=true;
    Soundtrack->SetMediaPlayer(Projection);Soundtrack->RegisterComponent();Soundtrack->Start();
    BufferSeconds=0;bHadFrame=false;
    if(Projection->OpenFile(File))return true;
    CloseFilm();
    return bNative4K && StartFilm(true);
#endif
}
void APPPilot::PauseFilm(bool HoldFrame){
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    if(NativeReel)PPFilm::Hold(NativeReel,HoldFrame);
#endif
    if(!Projection)return;
    if(HoldFrame){Projection->PlayOnOpen=false;Projection->Pause();}
    else{Projection->PlayOnOpen=true;Projection->Play();}
}
void APPPilot::CloseFilm(){
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    PPFilm::Close(NativeReel);NativeReel=0;
#endif
    if(auto* Port=CinemaViewport.Get())Port->bDisableWorldRendering=false;
    CinemaViewport.Reset();
    if(Soundtrack){Soundtrack->Stop();Soundtrack->SetMediaPlayer(nullptr);Soundtrack->DestroyComponent();Soundtrack=nullptr;}
    if(Picture){Picture->SetMediaPlayer(nullptr);Picture=nullptr;}
    if(Projection){Projection->Close();Projection=nullptr;}
}
void APPPilot::StartSimulation(){
    Elapsed=0;Ship()->StartFlight();Camera->bUsePawnControlRotation=false;
    Camera->SetAbsolute(true,true,false);Ship()->Shot(0,Camera);
}
void APPPilot::Cut(float Delta){
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    if(NativeReel){
        const int Response=PPFilm::Event(NativeReel);
        if(Response==2){UE_LOG(LogTemp,Display,TEXT("PP_CINEMA Complete"));FinishCut();return;}
        if(Response==1){
            if(!bHadFrame){
                UE_LOG(LogTemp,Display,TEXT("PP_CINEMA Playing"));
                if(auto* Port=GetWorld()->GetGameViewport();Port&&!Port->bDisableWorldRendering){
                    CinemaViewport=Port;Port->bDisableWorldRendering=true;
                }
                bHadFrame=true;
            }
            Elapsed+=Delta;return;
        }
        BufferSeconds+=Delta;
        if(Response!=3 && BufferSeconds<12.f)return;
        UE_LOG(LogTemp,Warning,TEXT("PP_CINEMA Playback error, switching to realtime"));
        if(bHadFrame&&Elapsed>12.f){FinishCut();return;}
        CloseFilm();StartSimulation();return;
    }
#endif
    if(Projection){
        float Time=float(Projection->GetTime().GetTotalSeconds());
        const float End=float(Projection->GetDuration().GetTotalSeconds());
        if(bHadFrame&&End>1 && (Time>=End-.064f||(!Projection->IsPlaying() && Elapsed>End-.74f))){
            FinishCut();return;
        }
        if(!Projection->HasError()&&Picture&&Picture->GetWidth()>=240&&Time>Elapsed+.002f){
            if(!bHadFrame){
                // Leave the HUD, pause input and media clock live. The full scene
                // is hidden behind this opaque frame and costs GPU time at 60 Hz.
                if(auto* Port=GetWorld()->GetGameViewport();Port&&!Port->bDisableWorldRendering){
                    CinemaViewport=Port;
                    Port->bDisableWorldRendering=true;
                }
                UE_LOG(LogTemp,Display,TEXT("VIGIL_MOVIE size=%dx%d seconds=%.2f audio=%d player=%s"),Picture->GetWidth(),Picture->GetHeight(),End,Projection->GetNumTracks(EMediaPlayerTrack::Audio),*Projection->GetPlayerName().ToString());
            }
            bHadFrame=true;BufferSeconds=0;Elapsed=Time;
        }else BufferSeconds+=Delta;
        if(!Projection->HasError() && BufferSeconds<(bHadFrame?3.4f:6.6f))return;
        bool Enough=bHadFrame && Elapsed>15.f;
        UE_LOG(LogTemp,Warning,TEXT("VIGIL_MOVIE unavailable at %.2f, fallback"),Elapsed);
        CloseFilm();
        if(Enough){FinishCut();return;}
        if(bNative4K){Elapsed=0.f;if(StartFilm(true))return;}
        StartSimulation();
    }
    const float Last=Elapsed;
    Elapsed+=Delta;
    if(Elapsed>=34.f){FinishCut();return;}
    Ship()->Shot(Elapsed,Camera);
    auto Play=[&](FName Name,float Gain){
        if(auto* Sound=Clips.FindRef(Name).Get())if(auto* A=UGameplayStatics::SpawnSound2D(this,Sound,Gain))CutAudio.Add(A);
    };
    if(Last==0.f)Play(TEXT("Descent"),.70f);
    if(Last<3.6f&&Elapsed>=3.6f)Play(TEXT("Fault"),.41f);
    if(Last<7.f&&Elapsed>=7.f)Play(TEXT("VentBurst"),.24f);
    if(Last<10.4f&&Elapsed>=10.4f)Play(TEXT("Breach"),.483f);
    if(Last<16.1f&&Elapsed>=16.1f)Play(TEXT("Plunge"),.348f);
    if(Last<24.6f&&Elapsed>=24.6f)Play(TEXT("Skid"),.483f);
}
void APPPilot::FinishCut(){
    if(!bCut)return;
    for(auto& A:CutAudio)if(IsValid(A.Get()))A->FadeOut(.28f,0);
    CutAudio.Reset();CloseFilm();if(Ship()->Flight)Ship()->EndFlight();bCut=false;
    Camera->SetAbsolute(false,false,false);Camera->bUsePawnControlRotation=true;
    Camera->SetRelativeLocationAndRotation(FVector(0,0,BaseEyeHeight-53),FRotator::ZeroRotator);
    Ship()->CheckCrossing(GetActorLocation());Cue(TEXT("Revive"));
    Controller->SetControlRotation(FRotator(64,47,-7));Camera->SetFieldOfView(60);
}
