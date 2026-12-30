// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PPShip.h"
#include "PrismSurvey.h"
#include "PrismLexicon.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundBase.h"

namespace PrismAudio { USoundBase* Lookup(APrismPawn* p,const TCHAR* name); }
namespace EchoBus {
constexpr int Pixels=PP7::Atlas::Side*4;
constexpr int Hits=8;
constexpr int Chips=52;
// A strike precedes the start of the 196 ms feed collapse by 34 ms.
constexpr float Delay[Hits]={float(PP7::Prop::TripAt[4]-.23),float(PP7::Prop::TripAt[3]-.23),
    float(PP7::Prop::TripAt[5]-.23),float(PP7::Prop::TripAt[2]-.23),
    float(PP7::Prop::TripAt[1]-.23),20.79f,27.84f,33.47f};
static FLinearColor Point(FVector v){return FLinearColor(float(v.X),float(v.Y),float(v.Z),1.f);}
static uint8 Byte(float value){return uint8(FMath::Clamp(FMath::RoundToInt(value*255.f),0,255));}
}

void APrismPawn::ClearEcho(bool finishReport){
    for(UAudioComponent* audio:{CarrierNoise.Get(),EchoPing.Get(),CheckSound.Get()})
        if(IsValid(audio))audio->Stop();
    if(!finishReport){
        if(IsValid(EchoVoice))EchoVoice->Stop();
        EchoVoice=nullptr;
    }
    SoundRow=-1;
    CarrierNoise=nullptr;EchoPing=nullptr;CheckSound=nullptr;
    if(Optical)Optical->SetScalarParameterValue(TEXT("Mode"),0.f);
}
void APrismPawn::ResetEcho(bool resume){
    // A pilot may take over on the same frame as the third seal. Allow
    // the final spoken result to finish over the transition to flight.
    ClearEcho(!resume&&J.PhaseId==PP7::Pilotage&&J.Marks==7);
    VoiceCues=LiveSites=Feeds=0;SensorFlash=PlaneAge=ScanInterval=FeedbackStatic=0;
    LastCollision=-1;ImpactAge=100;SensorLoss=J.Distortion();
    // Preserve the previous loss while returning from the power router:
    // the recovered feed and the spoken confirmation belong on the ground.
    const bool connect=J.PhaseId==PP7::Field&&!resume&&Scene==2&&J.Optics.Stable(J.S)&&!EchoReady;
    EchoReady=!connect&&J.Optics.Stable(J.S);
    if(connect)SensorLoss=.44f;
    if(J.PhaseId==PP7::SelfCheck)SensorLoss=.852f;
    if(resume&&J.PhaseId==PP7::Checklist&&(J.Marks||J.Testing())){PhaseAge=9.6f;VoiceCues=7;}
    if(J.PhaseId==PP7::Safing){
        PhaseAge=float(J.Console.ReserveUsed);
        if(resume&&PhaseAge>.51f)VoiceCues|=64;
        if(resume&&PhaseAge>=25.12f)VoiceCues|=128;
        SensorLoss=.583f;
    }
    if(resume&&J.Emergency()){
        for(int i=0;i<EchoBus::Hits;++i)if(J.Seconds>=EchoBus::Delay[i])LastCollision=i;
        if(J.Seconds>3.51f)VoiceCues|=8;
    }
}
void APrismPawn::PlaySignal(const TCHAR* name,float gain,bool line){
    if(!VolumeLevel||!GetWorld())return;
    auto* wave=PrismAudio::Lookup(this,name);if(!wave)return;
    auto& target=line?EchoVoice:EchoPing;
    if(IsValid(target)&&target->IsPlaying())target->FadeOut(.095f,0.f);
    target=UGameplayStatics::SpawnSound2D(this,wave,.104f*gain*VolumeLevel,1.f,0.f,nullptr,false,true);
}
void APrismPawn::SequenceAudio(int32 row){
    const TCHAR* clips[]={TEXT("P9_Pressure"),TEXT("P9_Deflector"),TEXT("P9_Support")};
    if(row>=0&&row<3)PlaySignal(clips[row],.87f,true);
}
void APrismPawn::TickReserve(float dt){
    // Consume the frame first. Every latch checkpoint carries its actual
    // timestamp, even if both writes land in a single long frame.
    const double before=J.Console.ReserveUsed;
    if(J.SafingTick(dt)){
        const bool hard=!J.Console.Closing;
        if(hard){ClearEcho();Sound(TEXT("P7_Cut"),.76f);}
        UE_LOG(LogTemp,Display,TEXT("RELAY_CUTOFF automatic=%d interlock=%d"),int(hard),J.Interlocks);
        Go(PP7::DescentFilm);return;
    }
    if(!J.Console.Closing){
        const int prior=J.Interlocks;
        for(int i=0;i<2;++i)if(!(J.Interlocks&(1<<i))&&J.Console.ReserveUsed>=(i?5.47:2.66))
            Act(PrismUI::SetLatch,i);
        if(prior==J.Interlocks&&J.Console.ReserveUsed>=10.&&
           int(before/5.)!=int(J.Console.ReserveUsed/5.))Stamp();
    }
    const int whole=FMath::CeilToInt(J.Console.Remaining());
    if(!J.Console.Closing&&whole!=LastReserveCue){
        LastReserveCue=whole;
        if(whole<=3)PlaySignal(TEXT("P9_Fuse"),.22f);
    }
}
void APrismPawn::EchoAudio(float dt){
    const bool held=Page!=PrismUI::Closed;
    const int row=J.Testing()?J.Console.Running:-1;
    if(row!=SoundRow){
        if(IsValid(CheckSound))CheckSound->FadeOut(.085f,0.f);
        SoundRow=row;CheckSound=nullptr;
        if(row>=0){
            const TCHAR* takes[]={TEXT("P9_SealRun"),TEXT("P9_DriveRun"),TEXT("P9_AirRun")};
            if(auto* wave=PrismAudio::Lookup(this,takes[row]))
                CheckSound=UGameplayStatics::SpawnSound2D(this,wave,.078f*VolumeLevel,1.f,J.Console.Time(),nullptr,false,true);
        }
    }
    if(IsValid(CheckSound)){
        CheckSound->SetPaused(held);
        CheckSound->SetVolumeMultiplier(.078f*VolumeLevel);
    }
    if(IsValid(EchoVoice))EchoVoice->SetPaused(held);
    if(IsValid(EchoPing))EchoPing->SetPaused(held);
    if(IsValid(CarrierNoise))CarrierNoise->SetPaused(held);
    if(held)return;
    auto line=[this](int bit,bool due,const TCHAR* name){
        if(!due||(VoiceCues&bit))return;
        VoiceCues|=bit;PlaySignal(name,.91f,true);
    };
    if(Detecting()){
        if(!(VoiceCues&1))PlaySignal(TEXT("P9_Scan"),.77f);
        line(1,true,TEXT("P9_Open"));
        line(2,PhaseAge>=3.37f,TEXT("P9_Shape"));
        line(4,PhaseAge>=6.41f,TEXT("P9_Light"));
    }else if(J.PhaseId==PP7::Safing&&!J.Console.Closing){
        line(64,J.Console.ReserveUsed>.11,TEXT("P9_Overload"));
        line(128,J.Console.ReserveUsed>=25.,TEXT("P9_Five"));
    }else if(J.Emergency())line(8,J.Seconds>=3.86f,TEXT("P9_Failure"));
    else if(J.PhaseId==PP7::SelfCheck)line(16,PhaseAge>=3.16f,TEXT("P9_Vitals"));
    if(J.PhaseId==PP7::Field){
        const bool ready=J.Optics.Stable(J.S);
        if(!EchoReady&&ready){
            line(32,true,TEXT("P9_Stable"));PlaySignal(TEXT("P9_Scan"),.423f);
            Tell(PP_WORD("电压稳定。只能接收已连线的摄像头。","Voltage stable. Only linked cameras can transmit."),false,4.2f);
        }
        EchoReady=ready;
    }
    const bool distress=J.Emergency()||J.PhaseId==PP7::Safing;
    const float wet=distress?.48f:.143f;
    float level=VolumeLevel*.1f*wet*FMath::Square(SensorLoss);
    if(J.PhaseId==PP7::Safing)level*=FMath::Max(.19f,1.f-PhaseAge*.16f);
    if(J.Attempt)level*=.23f;
    if(SensorLoss>.06f&&VolumeLevel&&!IsValid(CarrierNoise)){
        if(auto* clip=PrismAudio::Lookup(this,TEXT("P9_Carrier")))
            CarrierNoise=UGameplayStatics::SpawnSound2D(this,clip,.001f,1.f,0.f,nullptr,false,true);
    }
    FeedbackStatic=FMath::FInterpTo(FeedbackStatic,level,dt,6.f);
    if(IsValid(CarrierNoise)){
        CarrierNoise->SetVolumeMultiplier(FeedbackStatic);
        if(level<.00001f&&FeedbackStatic<.0006f){CarrierNoise->Stop();CarrierNoise=nullptr;}
    }
}
FVector APrismPawn::DronePosition(float fraction)const{
    const auto& state=J.S;
    if(!state.AirTime||!PP7::ValidSite(state.FlyTo))return PanelPosition(PP7::Berths);
    const auto arc=PP7::SurveyPath(state,fraction);
    const FVector home=PanelPosition(arc.Pad)+FVector(0,-313.,411.);
    const FVector end=PanelPosition(state.FlyTo)+FVector(0.,-306.,674.);
    const FVector course=(end-home).GetSafeNormal2D();
    auto pos=FMath::Lerp(home,end,arc.Along)+(FVector::UpVector^course)*(416.*FMath::Sin(arc.Phase*2.*UE_DOUBLE_PI));
    pos.Z+=3810.*arc.Clearance+11.*FMath::Sin(2.2*PhaseAge);
    pos.Z=FMath::Max(pos.Z,Ship->Position(pos.X,pos.Y,APPShip::Height(pos.X,pos.Y)+283.).Z);
    return pos;
}

void APrismPawn::ReadCameras(bool upload){
    namespace P=PP7;
    using namespace EchoBus;
    auto& s=J.S;
    const auto base=Ship->GetActorLocation();
    const int previous=J.Optics.ClosedBy;
    LiveSites=0;Feeds=0;
    auto receive=[&](FVector point,float radius,int unit){
        if(radius<=0||Feeds>=P::Units+2)return;
        auto& v=FeedsNow[Feeds++];
        v={float((point.X-base.X)*.01),float((point.Y-base.Y)*.01),radius,unit};
        J.Optics.Observe(s,v);
        for(int i=0;i<P::Sites;++i)if(v.Contains(P::Map[i].X*.01f,P::Map[i].Y*.01f))LiveSites|=1<<i;
    };
    // The only surviving fixed lens is the lock intercom. It cannot see
    // distant stations, even when the central processor has been restored.
    receive(PanelPosition(P::Berths),s.Started?17.f:22.f,-1);
    if(s.Started){
        for(int i=0;i<P::Units;++i){
            const float r=J.Optics.RangeOf(s,i);
            if(r>0)receive(Remote==i?RigPoint:AgentPosition(i),r,i);
        }
        if(s.AirTime&&P::ValidSite(s.FlyTo)){
            auto flight=P::SurveyPath(s,SimRemainder);
            receive(DronePosition(SimRemainder),float(34.+82.*flight.Clearance),P::Units);
        }
    }
    if(!previous&&J.Optics.ClosedBy){
        Sound(TEXT("P9_Fuse"),.63f);
        Tell(PP_WORD("发电机合闸。进入棱镜，接回电力母线。","Breaker closed. Restore the power bus in the Prism."),false,4.9f);
    }
    if(!upload||!SightMap)return;
    if(SurveyBase.Num()!=Pixels*Pixels){
        SurveyBase.Init(FColor::Black,Pixels*Pixels);
        // The elevation prior is gathered once. Only the static hull
        // register and the unmodified terrain sampler participate. No
        // traces through buildings, units, contacts or loot are performed.
        auto bed=[](int x,int y){
            const float east=P::Atlas::OriginX+(x+.5f)*P::Atlas::Spacing;
            const float north=P::Atlas::OriginY+(y+.5f)*P::Atlas::Spacing;
            return FMath::RoundToFloat(float(APPShip::Height(east*100.,north*100.))/75.f)*.75f;
        };
        for(int y=0;y<Pixels;++y)for(int x=0;x<Pixels;++x){
            const float i=(x+.5f)*.25f-.5f,j=(y+.5f)*.25f-.5f;
            int a=FMath::FloorToInt(i),b=FMath::FloorToInt(j);
            const float z=FMath::Lerp(FMath::Lerp(bed(a,b),bed(a+1,b),i-a),
                                      FMath::Lerp(bed(a,b+1),bed(a+1,b+1),i-a),j-b);
            SurveyBase[y*Pixels+x]=FColor(0,0,Byte((z+64.f)/192.f),0);
        }
        if(const auto* hull=Ship->WreckSkin.Get()){
            int samples=0;
            for(int n=0;n<FMath::Min(12,hull->GetNumSections());++n){
                auto* block=Ship->WreckSkin->GetProcMeshSection(n);if(!block)continue;
                for(const auto& point:block->ProcVertexBuffer){
                    const auto& v=point.Position;
                    if(v.Z<110.)continue;
                    const int x=FMath::FloorToInt((v.X*.01-P::Atlas::OriginX)/3.75);
                    const int y=FMath::FloorToInt((v.Y*.01-P::Atlas::OriginY)/3.75);
                    if(x<1||x>=Pixels-1||y<1||y>=Pixels-1)continue;
                    auto& bin=SurveyBase[y*Pixels+x].A;
                    if(!bin)++samples;
                    bin=FMath::Max(bin,Byte(FMath::RoundToFloat(float(v.Z)/250.f)*2.5f/132.f));
                }
            }
            UE_LOG(LogTemp,Display,TEXT("ECHO_RELIEF bins=%d"),samples);
            for(int k=0;k<2;++k){
                const auto old=SurveyBase;
                for(int y=1;y<Pixels-1;++y)for(int x=1;x<Pixels-1;++x){
                    int sum=0,count=0;
                    for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u){
                        int z=old[(y+v)*Pixels+x+u].A;
                        if(z>0){sum+=z;++count;}
                    }
                    auto& bin=SurveyBase[y*Pixels+x].A;
                    if(count>=3)bin=uint8(bin?(sum+int(bin)*count)/(count*2):sum/count);
                }
            }
        }
    }
    TArray<FColor> data=SurveyBase;
    for(int y=0;y<Pixels;++y)for(int x=0;x<Pixels;++x){
        FColor& c=data[y*Pixels+x];
        const float xm=P::Atlas::OriginX+(x+.5f)*3.75f,ym=P::Atlas::OriginY+(y+.5f)*3.75f;
        c.G=J.Optics.Charted(x/4,y/4)?255:0;
        for(int k=0;k<Feeds&&c.R<255;++k){
            const auto& src=FeedsNow[k];
            const float squared=FMath::Square(xm-src.X)+FMath::Square(ym-src.Y);
            const float r2=FMath::Square(src.Radius);
            if(squared<r2)c.R=FMath::Max(c.R,Byte(3.44f*(1.f-squared/r2)));
        }
    }
    // UE copies to the render thread after the game thread has returned.
    // The cleanup captures no pawn, world or stale array address.
    auto* region=new FUpdateTextureRegion2D(0,0,0,0,Pixels,Pixels);
    uint8* bytes=static_cast<uint8*>(FMemory::Malloc(data.Num()*sizeof(FColor)));
    FMemory::Memcpy(bytes,data.GetData(),data.Num()*sizeof(FColor));
    SightMap->UpdateTextureRegions(0,1,region,Pixels*4,4,bytes,
        [](uint8* ptr,const FUpdateTextureRegion2D* rect){FMemory::Free(ptr);delete rect;});
}

void APrismPawn::UpdateEcho(float dt){
    namespace P=PP7;
    const bool ground=Scene==3&&(J.PhaseId==P::Field||J.PhaseId==P::SelfCheck)&&!Coda();
    const bool emergency=J.Emergency()||J.PhaseId==P::Safing;
    const bool chart=Scene==1&&J.IsFlight()&&PilotPlan;
    const bool boot=Scene==1&&Detecting();
    const bool active=ground||chart||boot||(Scene==1&&emergency);
    if(!Page&&active)PlaneAge+=dt;
    float loss=J.Distortion();
    if(J.PhaseId==P::SelfCheck)loss=FMath::Lerp(.961f,.692f,FMath::Clamp(PhaseAge/6.1f,0.f,1.f));
    if(J.PhaseId==P::Safing)loss=J.Console.Closing?1.f:.566f+.433f*FMath::SmoothStep(.0f,28.6f,float(J.Console.ReserveUsed));
    if(J.Emergency())loss=FMath::Min(.98f,loss+.163f*SensorFlash);
    SensorLoss=FMath::FInterpTo(SensorLoss,loss,dt,emergency?6.3f:1.91f);
    if(ground||emergency||boot||CarrierNoise||EchoVoice||EchoPing||J.Testing()||SoundRow>=0)EchoAudio(dt);
    if(!active){
        if(Optical)Optical->SetScalarParameterValue(TEXT("Mode"),0.f);
        return;
    }
    if(!Optical&&FApp::CanEverRender()){
        Optical=Mat7(TEXT("Echo"));
        if(Optical){
            Lens->AddOrUpdateBlendable(Optical,1.f);
            SightMap=UTexture2D::CreateTransient(EchoBus::Pixels,EchoBus::Pixels,PF_B8G8R8A8);
            SightMap->NeverStream=true;SightMap->SRGB=false;
            SightMap->AddressX=TA_Clamp;SightMap->AddressY=TA_Clamp;
            SightMap->Filter=TF_Bilinear;SightMap->CompressionSettings=TC_Masks;
            SightMap->UpdateResource();
            Optical->SetTextureParameterValue(TEXT("EchoTex"),SightMap);
        }
    }
    ScanInterval-=dt;
    if(ground&&(ScanInterval<=0.f||!Feeds)){
        ReadCameras(true);ScanInterval=Remote>=0?.045f:Handheld?.213f:.097f;
    }
    if(!Optical)return;
    const bool helmet=ground&&DirectSource;
    Optical->SetScalarParameterValue(TEXT("Mode"),boot?1.f:ground?3.f:2.f);
    Optical->SetScalarParameterValue(TEXT("Startup"),PhaseAge);
    Optical->SetScalarParameterValue(TEXT("GlitchTime"),PlaneAge);
    Optical->SetScalarParameterValue(TEXT("Instability"),SensorLoss);
    Optical->SetScalarParameterValue(TEXT("DirectView"),helmet?1.f:0.f);
    Optical->SetScalarParameterValue(TEXT("ChartOnly"),chart?1.f:0.f);
    Optical->SetVectorParameterValue(TEXT("Datum"),EchoBus::Point(ground?Ship->GetActorLocation():Vessel->GetActorLocation()));
    Optical->SetVectorParameterValue(TEXT("Optic"),EchoBus::Point(LastEye));
}

namespace EchoBus {
// Find the first deck skin under a proposed impact point. This runs only
// when building the orbital stage. Projectiles, flash and fragments share
// the same co-ordinate and clock, also when resuming a saved burn.
static bool Deck(UProceduralMeshComponent* skin,FVector& point){
    if(!skin)return false;
    double best=-1.e8;
    for(int i=0;i<skin->GetNumSections();++i){
        auto* section=skin->GetProcMeshSection(i);
        if(!section)continue;
        const auto& tri=section->ProcIndexBuffer;
        const auto& mesh=section->ProcVertexBuffer;
        for(int j=0;j+2<tri.Num();j+=3){
            const FVector a=mesh[tri[j]].Position,b=mesh[tri[j+1]].Position,c=mesh[tri[j+2]].Position;
            if(point.X<FMath::Min3(a.X,b.X,c.X)||point.X>FMath::Max3(a.X,b.X,c.X)||
               point.Y<FMath::Min3(a.Y,b.Y,c.Y)||point.Y>FMath::Max3(a.Y,b.Y,c.Y))continue;
            const FVector u=b-a,v=c-a,r=point-a;
            const double div=u.X*v.Y-u.Y*v.X;
            if(FMath::Abs(div)<.01)continue;
            double x=(r.X*v.Y-r.Y*v.X)/div,y=(u.X*r.Y-u.Y*r.X)/div;
            if(x>=0.&&y>=0.&&x+y<=1.)best=FMath::Max(best,a.Z+x*u.Z+y*v.Z);
        }
    }
    if(best<0.)return false;
    point.Z=best;
    return true;
}
}

void APrismPawn::SetUpImpacts(){
    constexpr float Xs[]={-48,21,-17,53,-69,36,91,-34};
    constexpr float Ys[]={-24,15,-13,7,15,-22,5,-12};
    int32 traced=0;
    for(int i=0;i<EchoBus::Hits;++i){
        FVector at(Xs[i]*100.,Ys[i]*100.,3300.);
        bool deck=EchoBus::Deck(VesselSkin,at);
        if(!deck){at.Y=0.;deck=EchoBus::Deck(VesselSkin,at);}
        traced+=deck?1:0;ImpactPoints.Add(at);
        auto* rock=Stones[i].Get();
        const double radius=rock->GetComponentsBoundingBox(true).GetExtent().GetMax();
        if(radius>1.)rock->SetActorScale3D(rock->GetActorScale3D()*((318.+68.*(i%4))/radius));
    }
    // The rest of the stream misses the hull. Keep silhouettes large
    // enough for a pilot to judge closure from optical expansion.
    for(int i=EchoBus::Hits;i<Stones.Num();++i){
        auto* rock=Stones[i].Get();
        const double radius=rock->GetComponentsBoundingBox(true).GetExtent().GetMax();
        const double scale=i%4==0?2650.:(i%3==0?1140.:430.);
        if(radius>1.)rock->SetActorScale3D(FVector(scale/radius)*rock->GetActorScale3D()*
            FVector(1.281,.748+.073*(i%5),1.18-.069*(i%7)));
    }
    UE_LOG(LogTemp,Display,TEXT("ECHO_HULL intersections=%d of %d"),traced,EchoBus::Hits);
    auto* metal=Mat7(TEXT("Facet"),{.219f,.252f,.277f});
    auto* flare=Mat7(TEXT("Facet"),{1.f,.412f,.037f});
    auto* ash=Mat7(TEXT("Facet"),{1.f,.676f,.351f});
    flare->SetScalarParameterValue(TEXT("Radiance"),18.f);
    ash->SetScalarParameterValue(TEXT("Radiance"),5.13f);
    for(int k=0;k<EchoBus::Chips;++k){
        auto* chip=Solid(Vessel,{},FVector(20),k%3==0?metal:k%2?flare:ash,k%3!=0);
        chip->SetCastShadow(false);chip->SetVisibility(false);Spall.Add(chip);
    }
    auto* lamp=Lamp7(Vessel,{0,0,0},{1.f,.594f,.223f},0,5380.);
    lamp->SetVisibility(false);StrikeLamps.Add(lamp);
    Dorsal=FVector(-15400.,-1893.,5220.);
    EchoBus::Deck(VesselSkin,Dorsal);
    const FVector foot=Dorsal;
    Dorsal.Z=FMath::Max(6460.,Dorsal.Z+874.);
    const double mast=Dorsal.Z-foot.Z;
    for(int side:{1,-1}){
        const FVector socket=foot+FVector(133.,side*125.,-9.);
        const FVector axis=Dorsal-socket;
        Solid(Vessel,(Dorsal+socket)*.5,{axis.Length(),21.,23.},metal,false,axis.Rotation());
    }
    // The camera pod sits on a short lightning mast, over the radiator roots.
    Solid(Vessel,Dorsal-FVector(0,0,.5*mast),{67.,67.,mast},metal);
    Solid(Vessel,Dorsal-FVector(75.,0,0),{132.,111.,94.},metal,true);
}

void APrismPawn::TrackImpacts(const FVector& centre,const FQuat& pose){
    namespace P=PP7;
    const bool shutdown=J.PhaseId==P::Safing;
    const bool danger=J.Emergency()||shutdown;
    const float t=shutdown?PhaseAge:J.Seconds;
    const FVector ship=Vessel->GetActorLocation();
    int recent=-1;float age=100.f;
    auto timeOf=[&](int j){return shutdown?.94f+j*2.793f:EchoBus::Delay[j];};
    for(int i=0;i<Stones.Num();++i){
        auto* rock=Stones[i].Get();
        if(!danger){rock->SetActorHiddenInGame(true);continue;}
        if(i<EchoBus::Hits){
            const float elapsed=t-timeOf(i);
            if(elapsed>=0.f&&elapsed<age){age=elapsed;recent=i;}
            const bool active=elapsed>=-3.86f&&elapsed<0;
            rock->SetActorHiddenInGame(!active);
            if(!active)continue;
            const FVector incoming(36900.+i*2341.,(i%2?1.:-1.)*(8730.+i*379.),-8360.-421.*i);
            const FVector offset=ImpactPoints[i]+FVector(0.,0.,110.)-FVector(incoming.X,incoming.Y,-incoming.Z)*elapsed;
            rock->SetActorLocation(ship+pose.RotateVector(offset));
        }else{
            // Unbound fragments pass on either side and behind the sensor.
            // Wrap only far outside its field of view.
            const double x=186000.-FMath::Fmod((21100.+i*379.)*t+29371.*i,276000.);
            const double y=(i%2?-1.:1.)*(12841.+FMath::Fmod(i*11772.,23510.))+.013*x;
            rock->SetActorHiddenInGame(false);
            rock->SetActorLocation(centre+pose.RotateVector({x,y,8060.+FMath::Sin(i*1.27)*9780.+.008*x}));
        }
        rock->SetActorRotation(FRotator(t*23.+i*47.,i*43.+t*9.,-t*16.7));
    }
    if(recent>=0&&recent!=LastCollision&&!Page){
        LastCollision=recent;
        if(age<.36f)Sound(recent%2?TEXT("P9_Grit"):TEXT("P9_Strike"),shutdown?.5f:.76f,.91f+.038f*(recent%5));
    }
    SensorFlash=recent>=0?FMath::Exp(-age*4.95f):0.f;
    ImpactAge=age;
    bool fx=recent>=0&&age<1.96f;
    if(!StrikeLamps.IsEmpty()){
        auto* lamp=StrikeLamps[0].Get();
        lamp->SetVisibility(fx&&age<.88f);
        if(fx){
            lamp->SetRelativeLocation(ImpactPoints[recent]+FVector(0,0,461.));
            lamp->SetIntensity(3.7e7f*SensorFlash);
        }
    }
    for(int k=0;k<Spall.Num();++k){
        auto* part=Spall[k].Get();
        float dt=age-.013f*(k%6);
        const float life=.53f+(k*37%19)*.071f;
        const bool active=fx&&dt>0&&dt<life;
        part->SetVisibility(active);if(!active)continue;
        FRandomStream rng(18311+recent*3107+k*911);
        FVector shards(-rng.FRandRange(1700,10170),rng.FRandRange(-6800,6800),rng.FRandRange(1780,8240));
        FVector p=ImpactPoints[recent]+FVector(0.,0.,98.)+shards*double(dt);
        bool block=k%3==0;
        auto rot=block?FRotator(dt*113.+k*13.,dt*186.,k*16.+dt*243.):shards.Rotation();
        part->SetRelativeLocationAndRotation(p,rot);
        double width=block?rng.FRandRange(.68f,2.11f):rng.FRandRange(.141f,.325f);
        double heat=1.-FMath::SmoothStep(.53,1.,double(dt/life));
        part->SetRelativeScale3D(FVector(block?width*1.36:shards.Size()*.000791,width,width*.61)*heat);
    }
}
void APrismPawn::ViewFromSensors(float dt,const FVector& centre,const FQuat& pose){
    // Pan a real dorsal optic or change the angle of the ranging reconstruction.
    // Neither source contributes a control moment or a world-space sightline.
    const auto at=Vessel->GetActorLocation();
#if WITH_EDITOR
    if(Capture&&BenchCamera){
        const FVector lenses[]={{-305.,-334.,56.},{-495.,-102.,60.},{-251.,-98.,37.},{-187.,-28.,85.},{-54.,-187.,88.}};
        const FVector targets[]={{-252.,0.,0.},{-187.,0.,0.},{-262.,-21.,10.},{-80.,-13.,41.},{-40.,-10.,45.}};
        const FVector eye=at+pose.RotateVector(100.*lenses[BenchCamera-1]);
        Look(eye,at+pose.RotateVector(100.*targets[BenchCamera-1]),BenchCamera==3?42.f:64.f);
        return;
    }
#endif
    const double t=PhaseAge;
    if(J.PhaseId==PP7::Checklist){
        // This camera is the shipyard telemetry reconstruction. Anchor its
        // focal plane to the vessel centreline, including on ultrawide monitors.
        const auto& test=J.Console;
        double width=Screen.Y>0?FMath::Max(1600.,900.*Screen.X/Screen.Y):1600.;
        double ratio=width/1600.;
        double ramp=FMath::SmoothStep(6.76,9.12,t);
        double toView=test.Window();
        FVector idle(-410.,-612.,163.),look(13.,0.,12.);
        FVector frame=idle,subject=look;
        float fov=59.5f;float bank=-3.7f;
        if(test.Running==0){
            frame={-43.,-786.,155.};subject={3.,0.,4.6};fov=54.f;bank=-.7f;
        }else if(test.Running==1){
            const double leave=PP7::Commissioning::Step(3.48f,4.91f,test.Time());
            frame=FMath::Lerp(FVector(-258.,-94.,40.),FVector(-132.,-749.,133.),leave);
            subject=FMath::Lerp(FVector(-217.,0.,1.),FVector(-7.,0.,4.),leave);
            fov=float(50.+10.*leave);bank=float(2.4-3.*leave);
        }else if(test.Running==2){
            const double flow=PP7::Commissioning::Step(1.28f,5.88f,test.Time());
            frame=FMath::Lerp(FVector(-52.,-223.,109.),FVector(21.,-238.,109.),flow);
            subject=FMath::Lerp(FVector(49.,0.,-2.),FVector(76.,0.,1.),flow);
            fov=48.f;bank=-1.7f;
        }
        FVector ray=FMath::Lerp(idle,frame,toView)*ratio;
        float lens=FMath::Lerp(59.5f,fov,float(toView));
        const auto basis=FRotationMatrix((-ray).Rotation());
        const double span=ray.Size()*2.*FMath::Tan(FMath::DegreesToRadians(.5*lens));
        FVector point=at+100.*(FMath::Lerp(look,subject,toView)
             -basis.GetUnitAxis(EAxis::Y)*(198.*span/width)-basis.GetUnitAxis(EAxis::Z)*(19.*span/width));
        FVector start=centre+FVector(-41780.,-62700.,19750.)*ratio;
        Look(FMath::Lerp(start,point+100.*ray,ramp),FMath::Lerp(centre+FVector(0.,0.,850.),point,ramp),
            FMath::Lerp(62.2f,lens,float(ramp)),FMath::Lerp(-6.f,FMath::Lerp(-3.7f,bank,float(toView)),float(ramp)));
    }else if(J.IsFlight()&&PilotPlan){
        const FVector target=centre+FVector(-5100.,0.,600.);
        const FVector arm(-57200.,-41400.,38100.);
        FRotator axis=arm.Rotation();
        axis.Yaw+=EyeOffset;
        axis.Pitch=FMath::Clamp(axis.Pitch-EyeTilt,-46.,74.);
        Look(target+axis.Vector()*(arm.Size()*Dolly),target,53.4f);
    }else{
        // Impact tremor is short, local to the camera and never changes the
        // steering solution. The primary view follows the real hull roll.
        const FVector eye=at+pose.RotateVector(Dorsal+FVector(43,0,48));
        double sway=SensorFlash*FMath::Sin(53.*double(ImpactAge));
        const bool navigation=J.PhaseId==PP7::Destination||J.PhaseId==PP7::Handoff;
        const FVector ray=FVector(100000.,(navigation?26500.:6377.)+sway*1491.,-8720.+sway*1060.);
        const float roll=pose.Rotator().Roll+float(sway*.93);
        const bool pilot=J.IsFlight();
        const FVector lens=pilot?FRotator(EyeTilt,EyeOffset,0).RotateVector(ray):ray;
        const float field=pilot?FMath::Clamp(74.1f*Dolly,47.f,98.f):navigation?66.5f:74.1f;
        Look(eye,eye+pose.RotateVector(lens),field,roll);
    }
}
