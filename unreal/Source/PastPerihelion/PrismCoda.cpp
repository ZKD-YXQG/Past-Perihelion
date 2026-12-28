// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "RiftParticles.h"
#include "VigilCrew.h"
#include "PPShip.h"
#include "PrismClearance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"

// A real-time epilogue runs against the player's own outpost. Crew positions
// are stage blocking only. Never advance the civil clock or change the save.
void APrismPawn::CastOff(){
    namespace P=PP7;
    CodaAge=0;PageAge=0;ToastTime=0;HoldTime=0;Down={};KeyButton={};Buttons.Reset();Inhibit=.36f;
    Selected=Follow=-1;FlightCamera=false;ControlAxis=FVector2D::ZeroVector;
    if(!FinaleRoot){
        FinaleRoot=Group({},SiteArt);
        Crossing=Ship->MountModel(FinaleRoot,TEXT("SiteSledge"));
        Tow=Triangles(FinaleRoot,Pore);
        Shine=Triangles(FinaleRoot,Ship->Puff);
        PulseLight=Lamp7(FinaleRoot,{},FLinearColor(1.f,.669f,.293f),1477,1521);
    }
    FinaleRoot->SetActorHiddenInGame(false);
    const bool trek=J.S.Finish==P::PassageSouth;
    Crossing->SetVisibility(trek);
    Tow->SetVisibility(trek);
    // Pick the flattest clear snow lane past the anchor, not a random spawn.
    const auto gate=PanelPosition(P::Causeway);
    float best=MAX_flt;
    for(int j=0;j<73;++j){
        auto p=gate+FVector(((j+1)/2)*(j%2==0?104.:-104.),-1540,0);
        float cost=FMath::Abs(float(p.X-gate.X))*.012f;
        // A clear downhill view towards Aegir from the final camera mark.
        const double high=APPShip::Height(p.X,p.Y-1294.);
        for(int a=1;a<38;++a){
            const double offset=854.*a;
            const double ridge=APPShip::Height(p.X+offset*.41,p.Y-1294.-offset);
            cost+=float(FMath::Max(0.,(ridge-high)/offset-.039))*113.;
        }
        for(int k=-1;k<=18;++k){
            const double y=p.Y-128*k;
            const double floor=APPShip::Height(p.X,y);
            for(int i=-2;i<=2;++i){
                const double x=p.X+i*112.;
                const double height=APPShip::Height(x,y);
                FVector probe(x,y,Ship->GetActorLocation().Z+height+92.);
                cost+=float(FMath::Abs(floor-height))*.026f;
                if(i==0)cost+=float(FMath::Abs(floor-APPShip::Height(p.X,y-128)))*.31f;
                if(P::InApron(x,y,84.)||GetWorld()->OverlapBlockingTestByChannel(probe,FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeSphere(62.f),FCollisionQueryParams(SCENE_QUERY_STAT(CodaLane),false,this)))
                    cost+=1691.f;
            }
            if(cost>best)break;
        }
        if(cost<best){Trailhead=p;best=cost;}
    }
    Sound(trek?TEXT("P7_Thrust"):TEXT("P7_Pulse"),.43f,.79f);
    UE_LOG(LogTemp,Display,TEXT("PRISM_CODA route=%d first=%d companion=%d"),J.S.Finish,J.S.First,J.S.Lina);
}
void APrismPawn::EndScene(FVector& eye,float dt){
    if(!FinaleRoot)CastOff();
    namespace P=PP7;
    const bool trek=J.S.Finish==P::PassageSouth;
    const double t=FMath::Clamp(double(CodaAge),0.,15.);
    const double rise=FMath::SmoothStep(.2,14.93,t);
    const double drift=FMath::SmoothStep(.0,14.,t);
    const double sail=FMath::SmoothStep(.3,2.7,t)*(1.-FMath::SmoothStep(13.,15.,t));
    const auto base=Ship->GetActorLocation();
    auto floorAt=[&](FVector p,double z=0.){
        p.Z=base.Z+APPShip::Height(p.X,p.Y)+z;return p;
    };
    auto frame=[&](const FVector& p){
        const auto normal=FVector(APPShip::Height(p.X-44,p.Y)-APPShip::Height(p.X+44,p.Y),
                                  APPShip::Height(p.X,p.Y-44)-APPShip::Height(p.X,p.Y+44),88.).GetSafeNormal();
        return FRotationMatrix::MakeFromYZ(FVector(0,1,0),normal).Rotator();
    };
    for(auto* v:{&Paths,&AgentRims,&WorkLights})for(auto& obj:*v)obj->SetActorHiddenInGame(true);
    for(auto& line:Cables)line->SetVisibility(false);
    Surveyor->SetActorHiddenInGame(!trek);
    auto relay=PanelPosition(P::Relay);
    const FVector pivot=trek?floorAt(Trailhead+FVector(0,-1294.*drift,0)):relay;
    const FVector feed=relay+FVector(0,-462,820);
    if(trek){
        Crossing->SetWorldLocationAndRotation(pivot,frame(pivot));
        const FVector robot=floorAt(pivot+FVector(0,-273.,0),45.);
        auto* tractor=Members[P::Rook].Get();
        tractor->SetActorHiddenInGame(false);
        auto orientation=frame(robot);
        tractor->SetActorLocationAndRotation(robot,FRotationMatrix::MakeFromXZ(FVector(0.,-1.,0.),orientation.RotateVector(FVector::UpVector)).Rotator());
        Park[0]->SetRelativeRotation(FRotator(-11.,6.,0.));
        for(int i=0;i<6;++i)Rolling[i]->SetRelativeRotation(FRotator(-4415.*drift,0,0));
        const auto a=Crossing->GetComponentTransform().TransformPosition({0,-111,33});
        const auto b=tractor->GetActorTransform().TransformPosition({-32.,0.,-2.});
        Filament(Tow,{a,(a+b)*.5-FVector(0,0,6.),b},FVector(1,0,1),1.78f,false);
        const FVector drone=pivot+FVector(612.-782.*rise,-648.-1114.*rise,391.+121.*rise+28.*FMath::Sin(.671*t));
        Surveyor->SetActorLocationAndRotation(drone,FRotator(-3.,-107.,FMath::Sin(t*.627)*5.));
        const double dolly=-.132+1.37*rise;
        eye=pivot+FVector(-737.*FMath::Cos(dolly)-149.*rise,-59.+1109.*FMath::Sin(dolly),137.-92.*rise);
        eye.Z=FMath::Max(eye.Z,floorAt(eye,44.).Z);
        const FVector firstLook=pivot+FVector(0,-153.-187.*rise,81.+215.*FMath::Square(rise));
        const double glance=FMath::SmoothStep(11.2,14.83,t);
        Look(eye,FMath::Lerp(firstLook,eye+FVector(435,-1104,524),glance),67.f+8.3f*rise,-1.17f+.761f*rise);
        PulseLight->SetWorldLocationAndRotation(pivot+FVector(0,0,187),FRotator::ZeroRotator);
        PulseLight->SetLightColor({1,.62f,.24f});PulseLight->SetIntensity(3174.f);
    }else{
        const double a=-.361+.994*rise;
        eye=relay+FVector(1457.*FMath::Sin(a),-1913.-858.*rise,257.+494.*rise);
        eye.Z=FMath::Max(eye.Z,floorAt(eye,144.).Z);
        Look(eye,relay+FVector(21.,-664.+241.*rise,168.+543.*rise),62.f+7.1f*rise,-.66f);
        PulseLight->SetWorldLocation(feed+FVector(0,-72,0));
        PulseLight->SetLightColor({.45f,.797f,1.f});
        PulseLight->SetIntensity(684.f+FMath::SmoothStep(.94,4.44,t)*(136714.+71100.*FMath::Sin(4.73*t)));
    }
    for(int i=0;i<3;++i){
        auto* human=Cast<AVigilCrew>(Members[i].Get());
        human->SetActorHiddenInGame(false);
        const auto pt=trek?pivot+FVector(i==0?-123.:i==1?126.:-91.,i==0?122.:i==1?-91.:-482.,0.):
            pivot+FVector((i-1)*197.,i==1?-961.:-847.,0.);
        const auto facing=trek?FRotator(0,-90.+5.*FMath::Sin(i*2.1+t*.9),0):
             FRotator(0,i==0?39.:i==1?85.:141.,0.);
        human->SetActorLocationAndRotation(floorAt(pt,88),facing);
        human->Salute=!trek&&i==J.S.First?float(FMath::Clamp(5.74-t,0.,1.83)):0.f;
        const double v=trek?1294.*(FMath::SmoothStep(.0,14.,t+dt)-drift):0.;
        human->Expedition(*this,dt,float(v),false);
    }
    for(int i=trek?P::Wren:P::Rook;i<P::Units;++i)Members[i]->SetActorHiddenInGame(true);
    FPPBillboards fx;
    const auto right=Lens->GetRightVector(),up=Lens->GetUpVector();
    if(trek){
        for(int i=0;i<34;++i){
            double u=FMath::Frac(.91*t+i*.13977);
            const auto rear=pivot+FVector((i%2?43:-43)+43.*u,84.+u*136.,17.+38.*u);
            const double size=14.+47.*u;
            fx.Quad(rear,right*size,up*size*.713,FColor(211,229,255,uint8(84.*sail*(1-u))),0,i*.32);
        }
    }else{
        const double pulse=FMath::SmoothStep(.82,4.7,t)*(.42+.5*FMath::Square(FMath::Cos(2.212*t)));
        fx.Quad(feed-FVector(0,41.,0),right*167.,up*171.,FColor(71,183,255,uint8(128*pulse)),1);
        fx.Quad(feed-FVector(0,41.,0),right*413.,up*14.,FColor(136,191,255,uint8(97*pulse)),1);
        for(int i=0;i<41;++i){
            const auto d=FVector(0,-1,.111);
            const double z=FMath::Frac(.24*t+i/41.)*2614.;
            const double r=27.+z*.039;
            fx.Quad(feed+d*z,right*r,up*r,FColor(111,199,255,uint8(31*pulse*(1-z/2614.))),1);
        }
    }
    fx.Flush(Shine);
    if(Page==PrismUI::EndConfirm&&CodaAge<15.f){
        CodaAge+=dt;if(CodaAge>=15.f){PageAge=0;Inhibit=.24f;Buttons.Reset();KeyButton={};Down={};}
    }
}
namespace P7Draw{
void Frame::coda(){
    const float elapsed=Q.CodaAge;
    const bool trek=S.Finish==P::PassageSouth;
    const C hue=trek?Amber:Jade;
    float edge=FMath::Min(.171f*D,FMath::Max(49.f,(D-W*.43f)*.5f));
    rect(0,0,W,edge,Black);
    rect(0,D-edge,W,edge,Black);
    const float f=Ease(elapsed/1.44f);
    const float endFade=Sat((elapsed-14.09f)*1.1f);
    rect(0,0,W,D,A(Black,FMath::Max(1.f-f,endFade)));
    label(TEXT("EOS    /    0")+Int(S.Day())+TEXT("     •     ")+N::At(S.Clock),49,edge*.5f-11,15,A(hue,f),386,Mono);
    button(W-185,FMath::Max(4.f,edge*.5f-21),145,42,PP_WORD("跳过","Skip"),U::EndShot,0,White,false,.409f,true);
    const bool captions=PPText::MovieCaptions();
    button(W-335,FMath::Max(4.f,edge*.5f-21),138,42,captions?PP_WORD("字幕 · 开","CC On"):PP_WORD("字幕 · 关","CC Off"),U::ToggleCaptions,0,hue,captions);
    bar(0,D-2,W,2,elapsed/15.f,A(hue,.6f));
    if(!captions)return;
    const int beat=elapsed<5.3f?0:elapsed<10.2f?1:2;
    const float time0=beat==0?0.f:beat==1?5.3f:10.2f;
    const float stop=beat==0?5.3f:beat==1?10.2f:14.76f;
    const float a=FMath::Min(Ease((elapsed-time0-.15f)*2.f),Sat((stop-elapsed)*2.1f));
    FString sentence;
    const TCHAR* who=PP_WORD("主控","PRIMARY");
    if(!beat){
        who=N::Name(S.First);
        if(S.First==P::Pilot)sentence=trek?PP_WORD("带上吊索。南坡的第一道裂缝，交给我。","Take the sling. I'll get us across the first crevasse."):
            PP_WORD("信标对准了赤道。现在轮到他们来找我们。","I've aimed the relay at the equator. Now they can find us.");
        else if(S.First==P::Geologist)sentence=trek?PP_WORD("装种子的那只箱子，我一直抱着。","I've kept the seed case in my arms all this time."):
            PP_WORD("你听，冰下面有水在流。","Listen. There's running water under the ice.");
        else sentence=trek?PP_WORD("保温箱的卡扣有点紧。你在里面还好吗？","The latch on your case is a little tight. Are you all right in there?"):
            PP_WORD("这回不用拆东西了。我打算给这里装一扇窗。","No more salvage. I'm putting in a window.");
    }else if(beat==1){
        sentence=S.Option(P::LostCrew)?PP_WORD("我把那份名单读到最后。雨雪覆住了他们睡过的地方。","I read the manifest to the end. Snow settles over the berths."):
            trek?PP_WORD("主机离开舰体的那一刻，我听见了雪橇底下的碎冰。","When the mainframe clears the hull, I hear ice crack under my runners."):
            PP_WORD("我又发出一次呼叫。这一次，三个声音同时回答了我。","I call again. This time three voices answer at once.");
    }else if(S.Lina){
        who=PP_WORD("林娜","LINA");
        sentence=trek?PP_WORD("往左看。山谷尽头，那是水面反的光。","Look left. That light at the end of the valley is sunlight on water."):
            PP_WORD("我会留着这段画面。第一晚，我们没关灯。","I'll keep this image. The first night we left the lights on.");
    }else sentence=trek?PP_WORD("曙光，目的地已更新。我和他们一起往南。","Eos. Destination updated. I'm going south with them."):
        PP_WORD("我曾经是一艘船。今天，他们叫我家。","I used to be a ship. Today they call me home.");
    mid(who,X,D-edge*.64f-25,14,A(hue,a),299,Strong,true);
    mid(sentence,X,D-edge*.51f-1,19,A(White,a),W-173,Strong,true);
}
}
