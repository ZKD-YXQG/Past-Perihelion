// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PPShip.h"
#include "RiftParticles.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"

namespace P7Reserve{
constexpr double Lane(int32 i){return (1.5-i)*55.;}
const FVector Origin(0.,0.,178000.);
constexpr float SwitchTime=1.04f;
const FLinearColor Cold(.261f,.775f,1.f),Fire(1.f,.396f,.071f);
}
void APrismPawn::SetCell(int32 bank){
    const auto& s=J.S;
    Bank=FMath::Clamp(bank,0,2);BusRoute=s.Spent(Bank);Contacts=0;
    PowerFlash=HoldTime=0;FeedbackTime=.227f;
    if(BusRoute){
        for(int m=1;m<=15;++m)if(PP7::Bits(m)==2&&PP7::State::Potential(Bank,m)==(BusRoute==1?48:36)){
            Contacts=m;break;
        }
    }else BusRoute=1;
}
void APrismPawn::PrepareReserve(){
    using namespace P7Reserve;
    ReserveRoom=Group(Origin);
    if(Handheld){
        // Forward mobile does not reliably resolve several overlapping rack
        // lamps. Aim a non-shadowing work light at the actual lever faces.
        auto* task=NewObject<UDirectionalLightComponent>(ReserveRoom);
        ReserveRoom->AddInstanceComponent(task);task->SetupAttachment(ReserveRoom->GetRootComponent());
        task->SetRelativeRotation(FVector(.27,1.,-.43).Rotation());
        task->SetLightColor(FLinearColor(.816f,.925f,1.f));task->SetIntensity(5.31f);
        task->SetCastShadows(false);task->RegisterComponent();
    }
    for(const TCHAR* shell:{TEXT("SiteTerminalWall"),TEXT("SiteSwitchboard"),TEXT("SiteRailGate")})
        if(auto* unit=Ship->MountModel(ReserveRoom,shell);FString(shell)==TEXT("SiteRailGate")&&unit)
            unit->SetRelativeLocation(FVector(-290,0,0));
    for(int i=0;i<4;++i){
        auto* arm=Ship->MountModel(ReserveRoom,TEXT("SiteIsolator"));
        arm->SetRelativeLocation({Lane(i),-27.,149.});Poles.Add(arm);
        auto* needle=Ship->MountModel(ReserveRoom,TEXT("SiteNeedle"));
        if(needle)needle->SetRelativeLocation({Lane(i),-25.,211.});
        Needles.Add(needle);
        auto* light=Lamp7(ReserveRoom,{Lane(i),-38.,190.},Cold,960.f,81.);
        PilotLamps.Add(light);
    }
    CutOut=Ship->MountModel(ReserveRoom,TEXT("SiteContactor"));
    Lamp7(ReserveRoom,{-142.,-116.,283.},{.53f,.753f,1.f},8310,510);
    Lamp7(ReserveRoom,{138.,-87.,261.},{1.f,.699f,.391f},4840,322);
    Lamp7(ReserveRoom,{-19.,-191.,108.},{.42f,.636f,.89f},3710,431);
    Lamp7(ReserveRoom,{238.,4.,149.},{1.f,.221f,.031f},1640,196);
    ReserveGlow=Lamp7(ReserveRoom,{-114.,-36.,91.},Fire,641,203);
    ReserveFX=Triangles(ReserveRoom,Ship->Puff);
}
void APrismPawn::ReserveTick(float dt){
    using namespace P7Reserve;
    if(!ReserveRoom||!CutOut||Poles.Num()!=4)return;
    const auto& s=J.S;
    const bool used=s.Spent(Bank)!=0;
    const bool charge=BusRoute==1;
    const float fraction=used?1.f:Down.Op==PrismUI::CloseBus?FMath::Clamp(HoldTime/SwitchTime,0.f,1.f):0.f;
    const FLinearColor shade=charge?Cold:Fire;
    const double t=Uptime;
    const double shake=FMath::SmoothStep(.873f,1.337f,PowerFlash);
    const FVector eye(-17.+2.81*FMath::Sin(t*.221),-369.+2.26*FMath::Cos(t*.21),161.+1.15*FMath::Sin(t*.29));
    const FVector aim(41.,-8.,149.+shake*FMath::Sin(54.*t)*1.05);
    const double aspect=FMath::Max(Screen.X/FMath::Max(1.,Screen.Y),1.);
    const float fov=float(FMath::RadiansToDegrees(2.*FMath::Atan(.697*FMath::Max(1.,aspect/1.78))));
    Look(Origin+eye,Origin+aim,fov,-.54f);
    const bool accessible=s.Access(Bank)==PP7::Accepted;
    const bool ready=accessible&&PP7::Bits(Contacts)==2&&PP7::State::Potential(Bank,Contacts)==(charge?48:36);
    for(int i=0;i<4;++i){
        const bool selected=(Contacts&(1<<i))!=0;
        const float target=selected?1.f:0.f;
        Latch[i]=FMath::FInterpConstantTo(Latch[i],target,dt,4.89f);
        const double k=FMath::SmoothStep(0.f,1.f,Latch[i]);
        Poles[i]->SetRelativeRotation(FRotator(.0,.0,42.-84.*k));
        if(Needles.IsValidIndex(i)&&Needles[i]){
            // A de-energised cell returns to zero. The pointer travels along
            // the same 0..36 V arc as the tick marks on the ceramic dial.
            const double volts=accessible?PP7::State::Potential(Bank,1<<i)*k:0.;
            const double angle=-.694+4.39*volts/36.;
            Needles[i]->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(angle),0.,0.));
        }
        PilotLamps[i]->SetLightColor(shade);
        PilotLamps[i]->SetIntensity(!accessible?64.f:Latch[i]*(2184.f+314*FMath::Sin(7.2*t))+54.f);
    }
    const double close=FMath::SmoothStep(.04f,.925f,fraction);
    CutOut->SetRelativeLocation({-145,-22,149.+(charge?1:-1)*close*49.});
    ReserveGlow->SetLightColor(shade);
    ReserveGlow->SetRelativeLocation({-145,-49,149.+(charge?1:-1)*close*49.});
    ReserveGlow->SetIntensity(381.f+float(4520.*close+shake*18123.)+(ready?1215.f:0.f));
    FPPBillboards layer;
    const FVector right=Lens->GetRightVector(),up=Lens->GetUpVector();
    auto hue=[&](uint8 a){return charge?FColor(97,214,251,a):FColor(255,134,49,a);};
    for(int i=0;i<4;++i){
        auto col=accessible?hue(uint8(238*Latch[i])):FColor(0,0,0,0);
        layer.Quad({Lane(i),-27,196},right*6.9,up*3.1,col,1);
        for(int j=0;j<5;++j){
            const auto k=FMath::Frac(.72*t+j*.2);
            layer.Quad({Lane(i)+9,-17,18.+k*47},right*2.,up*7.,col,1);
        }
    }
    if(fraction>.01f){
        const FVector pt(-145,-42,149.+(charge?1:-1)*close*49.);
        const double w=12.+18.*shake;
        layer.Quad(pt,right*w,up*w,hue(uint8(156.*close)),1);
        for(int i=0;i<23;++i){
            double k=FMath::Frac(t*3.429+i*.162);
            const FVector v(29.*FMath::Sin(i*5.612),-14.-(i%6),31.*FMath::Cos(i*2.146));
            const double intensity=(used?shake:close)*FMath::Square(1.-k);
            layer.Quad(pt+v*k-FVector(0,0,32*k*k),right*.38,(v-FVector(0,0,64*k))*.073,
                FColor(245,148,74,uint8(197.*intensity)),3);
        }
    }
    // Slow ventilation carries dust past the camera at three depths.
    for(int i=0;i<91;++i){
        const double u=FMath::Frac(i*.7367+t*.017);
        layer.Quad({(u-.5)*378.,-88.-36.*(i%6),79.+169.*FMath::Frac(i*.32176)+4.*FMath::Sin(t+i)},
            right*.35,up*.69,FColor(213,179,143,62),1);
    }
    layer.Flush(ReserveFX);
    PowerFlash=FMath::Max(0.f,PowerFlash-dt);
}

namespace P7Draw {
void Frame::reserve(){
    using namespace P7Reserve;
    const int bank=Q.Bank;
    const int output=Q.BusRoute;
    const int target=output==1?48:36;
    const int volts=P::State::Potential(bank,Q.Contacts);
    const auto access=S.Access(bank);
    const bool ready=access==P::Accepted;
    const bool used=S.Spent(bank)!=0;
    const bool balanced=P::Bits(Q.Contacts)==2&&volts==target;
    const bool full=output==1?S.Charge>=S.MaxCharge()-.01f:S.Temp>=27.99f;
    const C shade=output==1?Jade:Amber;
    const C live=used?Mute:volts>target?Red:shade;
    fade(0,0,W,131,A(Black,.864f));
    fade(0,D-155,W,155,A(Black,.87f),false,true);
    logo(59,47,19,Jade);
    label(PP_WORD("电源分配舱","Power distribution"),96,27,25,Ivory,419,Title,0,true);
    button(W-258,23,227,49,Q.Handheld?PP_WORD("返回指挥台","Back to command"):PP_WORD("返回指挥台    I","Back to command   I"),U::Close,0,White);
    end(TEXT("CAM    17     /     05   •   AUX"),W-287,42,14,White,353,Mono,true);
    const float x=61.f,y=Y-302;
    panel(x-26,y-21,411,657,shade,.934f);
    label(PP_WORD("最后的余电","The last charge"),x,y,24,Ivory,369,Title);
    label(PP_WORD("每只应急匣只能放电一次。","Each bank can discharge once."),x,y+47,16,Mute,359);
    for(int i=0;i<3;++i){
        float left=x+i*122;
        bool empty=S.Spent(i)!=0;
        auto text=empty?PP_FORMAT("0%d  已用","0%d  Spent",i+1):S.Access(i)!=P::Accepted?
            PP_FORMAT("0%d  锁定","0%d  Locked",i+1):PP_FORMAT("0%d  可用","0%d  Ready",i+1);
        button(left,y+92,114,52,text,U::PickCell,i,empty?Mute:i==bank?shade:White,bank==i);
    }
    line(x,y+170,x+358,y+170,Border);
    label(PP_WORD("选择回路","Choose circuit"),x,y+193,16,White,217,Strong);
    end(Q.Handheld?PP_WORD("轻触切换","Tap to switch"):PP_WORD("空格切换","Space to switch"),x+358,y+195,13,Mute,175,Book);
    for(int i=0;i<2;++i){
        const auto tone=i?Amber:Jade;
        auto label7=i?PP_WORD("供暖   36 V","Heat   36 V"):PP_WORD("电网   48 V","Grid   48 V");
        button(x+i*183,y+233,175,51,label7,ready?U::RouteCell:0,i+1,tone,output==i+1);
    }
    label(output==1?PP_FORMAT("储电   %.1f / %.0f kWh","Stored   %.1f / %.0f kWh",S.Charge,S.MaxCharge()):
        PP_FORMAT("当前舱温    %.1f°C","Cabin    %.1f°C",S.Temp),x,y+312,18,Ivory,342,Strong);
    auto note=used?PP_WORD("接触器已熔断，无法重复放电。","The contactor is spent."):
        output==1?PP_FORMAT("可补入 %.1f kWh，超出容量的电量将消散。","Adds %.1f kWh. Any excess is lost.",FMath::Clamp(S.MaxCharge()-S.Charge,0.f,18.f)):
        PP_FORMAT("舱温上升 %.1f°C，苏醒船员挂虑减少 9。","Raises cabin heat by %.1f°C. Awake crew lose 9 stress.",FMath::Clamp(28.f-S.Temp,0.f,7.f));
    wrap(note,x,y+354,352,15.7f,Mute);
    line(x,y+415,x+358,y+415,Border);
    label(used?PP_WORD("放电记录","Last discharge"):PP_WORD("输出电压","Output"),x,y+439,17,White,152,Strong);
    end(FString::Printf(TEXT("%02d  /  %02d V"),volts,target),x+358,y+429,26,live,231,Mono);
    bar(x,y+481,358,5,float(volts)/target,live,true);
    FString msg=used?(output==1?PP_WORD("已接通主电网","Delivered to grid"):PP_WORD("已接通供暖","Delivered to heating")):
        access==P::NoPower?PP_WORD("先接回供电通道","Connect Power first"):access==P::NoPath?PP_WORD("先接回生命通道","Connect Life first"):
        full?PP_WORD("已满，请保留应急匣","Full. Save this bank."):balanced?PP_WORD("按住合闸放电","Hold to discharge"):
        volts>target?PP_WORD("过压保护，断开一组","Overvoltage. Open a switch."):PP_WORD("配平后合闸","Match the voltage first");
    bool enabled=ready&&!full&&balanced;
    button(x,y+531,358,65,msg,enabled?U::CloseBus:0,bank,live,enabled,enabled?SwitchTime:0.f,enabled,output);
    for(int i=0;i<4;++i){
        const FVector anchor=H.Project(Origin+FVector(Lane(i),-29.,149.));
        const FVector low=H.Project(Origin+FVector(Lane(i),-29.,103.));
        if(anchor.Z<=0)continue;
        const float cx=anchor.X/K,cy=anchor.Y/K,bottom=low.Y/K;
        const bool connected=(Q.Contacts&(1<<i))!=0;
        C tone=connected?shade:White;
        const float half=FMath::Clamp((bottom-cy)*.43f,53.f,89.f);
        const float safe=FMath::Max(cx-half,449.f);
        const bool hover=hit(safe,cy-(bottom-cy)*.91f,FMath::Max(0.f,cx+half-safe),(bottom-cy)*1.91f+51,ready?U::FlipContact:0,i);
        if(hover){
            plus(cx-half+6,cy-73,6,shade,1.43f);
            plus(cx+half-6,cy+73,6,shade,1.43f);
        }
        const float w=FMath::Min(131.f,half*2-7);
        rect(cx-w/2,bottom,w,45,connected?shade:A(Navy,.898f));
        C ink=connected?Navy:tone;
        if(hover||connected)rim(cx-w/2,bottom,w,45,hover?Ivory:tone,2.1f);
        mid(Digits(i+1),cx-w/2+18,bottom+12,14,A(ink,.731f),24,Mono);
        mid(Digits(P::State::Potential(bank,1<<i))+TEXT(" V"),cx+11,bottom+8,20,ink,w-43,Strong);
    }
    const auto cue=used?PP_WORD("此匣已用完，可切换至其他应急匣。","Bank discharged. You can select another."):
        ready?Q.Handheld?PP_FORMAT("轻触两只拨杆，使电压之和达到 %d V。","Tap two switches to reach %d V.",target):PP_FORMAT("点击两只拨杆或按 1 至 4，使电压之和达到 %d V。","Click two switches or use keys 1–4 to total %d V.",target):
        PP_WORD("线路中断。可先查看其他应急匣。","Line unavailable. Check the other banks.");
    mid(cue,X+182,D-75,19,Ivory,W-645,Strong,true);
    label(Q.Handheld?PP_WORD("调度暂停    /    轻触应急匣切换","Paused    /    Tap a bank"):PP_WORD("调度暂停    /    Q、E 切换应急匣","Paused    /    Q, E change bank"),38,D-66,15,Jade,411,Strong,0,true);
}
}
