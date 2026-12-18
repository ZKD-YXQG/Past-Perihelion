#include "PPShip.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
void APPHud::DrawHUD(){
    Super::DrawHUD();if(!Canvas||!GEngine||!PlayerOwner)return;
    const auto* Pilot=Cast<APPPilot>(PlayerOwner->GetPawn());if(!Pilot||Pilot->bClearView)return;
    APPShip* Ship=Pilot->Ship();if(!Ship)return;
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const float K=FMath::Clamp(FMath::Min(W/1150.f,H/720.f),.35f,2.4f);
    const float Pad=24*K;const FLinearColor Cyan(.27f,.89f,.96f),White(.88f,.93f,.96f),Amber(1.f,.61f,.20f);
    const FLinearColor Dark(.018f,.035f,.056f,.90f);
    auto Txt=[&](const FString& T,float X,float Y,FLinearColor C,float Scale=1.f){
        static const auto Font=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        FCanvasTextItem Item(FVector2D(X,Y),FText::FromString(T),FSlateFontInfo(Font,13.f*K*Scale),C);Item.Font=GEngine->GetMediumFont();Canvas->DrawItem(Item);
    };
    const int S=static_cast<int>(Ship->Stage());
    using EWake=APPPilot::EWake;
    const bool Female=Pilot->Wake==EWake::Female;
    if(Pilot->Wake==EWake::Waiting){
        const float X=52*K,Y=H*.5f-192*K;
        DrawRect(Dark,X,Y,568*K,384*K);
        DrawRect(Amber,X,Y,4*K,384*K);
        auto Line=[&](float Row,const TCHAR* T,FLinearColor C,float Size=1.f){
            Txt(T,X+30*K,Y+Row*K,C,Size);
        };
        Line(23,TEXT("PAST PERIHELION     /     0.0.1     +     FIRST LIGHT"),Cyan,.86f);
        Line(59,TEXT("近日点之后   /   复苏"),White,1.65f);
        Line(119,TEXT("航行记录   T-00:07:12     辐射暴，疑似超新星爆发"),Amber);
        Line(153,TEXT("反推失效。星舰坠毁在一颗气态巨星的卫星上。"),White);
        Line(187,TEXT("半艘船埋在北纬 48 度的冰原下，大部分舱段已损毁。"),White);
        Line(242,TEXT("备用电源仅够唤醒一人。谁先睁开眼睛？"),Cyan,1.07f);
        Line(293,TEXT("[ 1 ]   男主 / 程序员兼机械师      [ 2 ]   女主 / 地质学家"),White,1.09f);
        Line(343,TEXT("按主键盘数字键选择   ·   另一人将在远端舱段醒来"),Amber,.85f);
        return;
    }
    if(S==1 || S==2){
        const float Y=H-209*K;
        DrawRect(Dark,Pad,Y,575*K,93*K);
        DrawRect(Cyan,Pad,Y,3*K,93*K);
        Txt(Female?TEXT("无线电   /   工程舱   ·   程序员兼机械师"):TEXT("无线电   /   样品舱   ·   地质学家"),Pad+14*K,Y+10*K,Cyan,.92f);
        const TCHAR* Reply=Female?TEXT("“我在工程舱。检修机收到你的信号了。听得见吗？”"):TEXT("“我在样品舱。门被冰堵住了。有人听见吗？”");
        if(Ship->bLinked) Reply=Female?TEXT("“我替你压住开关。慢慢来，我会一直在这儿。”"):TEXT("“我按住了联锁。手还在抖吧？先喘口气，我等你。”");
        if(S==2) Reply=TEXT("“门开了。你往前走，别关掉无线电。”");
        Txt(Reply,Pad+14*K,Y+37*K,White);
        Txt(Ship->bLinked?TEXT("双向通话   /   已接通"):TEXT("[ F ]   我在。别挂断。"),Pad+14*K,Y+65*K,Amber,.92f);
    }
    if(S==3){
        const FVector Here=Pilot->ViewPosition()-Ship->GetActorLocation();
        const bool Outside=Ship->bOutside,Found=Ship->bSurveyed;
        const FVector Goal=Outside&&!Found?Ship->Beacon():FVector(1225,-370,110);
        const FVector Dir=Goal-Here;
        const bool NearDoor=Dir.Size2D()<300;
        const bool NearSignal=Outside&&!Found&&Dir.Size()<350;
        const float Turn=FRotator::NormalizeAxis(Dir.Rotation().Yaw-Pilot->GetControlRotation().Yaw);
        const TCHAR* Bearing=FMath::Abs(Turn)<12?TEXT("正前方"):Turn>0?TEXT("向右转"):TEXT("向左转");
        const bool Complete=Found&&!Outside;
        const TCHAR* Task=Complete?TEXT("记录已带回   /   可继续探索"):Outside?(Found?TEXT("返回蓝灯外门"):TEXT("寻找橙色信标")):TEXT("观测窗右侧   /   外门");
        DrawRect(Dark,Pad,Pad,440*K,95*K);
        DrawRect(Cyan,Pad,Pad,3*K,95*K);
        Txt(Outside?TEXT("04    /    坠毁现场     +     北纬 48 度"):TEXT("03    /    观测舱     +     三人存活"),Pad+15*K,Pad+9*K,Cyan,.91f);
        Txt(Task,Pad+15*K,Pad+35*K,White,1.1f);
        FString Guide=FString::Printf(TEXT("%.1f m    %s   %.0f°"),Dir.Size2D()/100.,Bearing,FMath::Abs(Turn));
        if(!Outside && NearDoor) Guide=Ship->bAirlock?TEXT("外门已开启   /   直接步行通过"):TEXT("[ F ]  打开外门");
        if(NearSignal)Guide=Female?TEXT("[ F ]  采样并回收记录器"):TEXT("[ F ]  连接检修总线并回收记录器");
        if(Pilot->Rover && NearSignal)Guide=TEXT("已定位记录器   /   Q 返回后亲自回收");
        if(Here.Size2D()>8000)Guide=TEXT("接近系留极限，请折返");
        Txt(Guide,Pad+15*K,Pad+67*K,Amber,.92f);
        if(Outside){
            DrawRect(Dark,W-Pad-339*K,Pad,339*K,89*K);
            const float Right=W-Pad-326*K;
            if(Pilot->Rover){
                Txt(TEXT("R-01   /   检修机器人"),Right,Pad+10*K,Cyan);
                Txt(FString::Printf(TEXT("链路   %.1f / 42 m"),FVector::Dist2D(Pilot->ViewPosition(),Pilot->GetActorLocation())/100.),Right,Pad+36*K,White);
                Txt(TEXT("WASD  遥控    Q  返回本人"),Right,Pad+61*K,Amber,.89f);
            }else if(Pilot->bScanning){
                const double Groove=FMath::Abs(Here.Y+1460-.62*Here.X);
                const bool Ore=Groove<210 && Here.X>-4150 && Here.X<600;
                Txt(TEXT("地质探针   /   地表读数"),Right,Pad+10*K,Cyan);
                Txt(Ore?TEXT("撞击沟   ·   含铁矿物异常"):TEXT("表层水冰   ·   夹杂岩屑"),Right,Pad+36*K,White);
                Txt(FString::Printf(TEXT("相对高度  %+.1f m     Q  收起"),Ship->Height(Here.X,Here.Y)/100.),Right,Pad+61*K,Amber,.89f);
            }else{
                Txt(Female?TEXT("[ Q ]   开启地质探针"):TEXT("[ Q ]   遥控检修机器人"),Right,Pad+12*K,Cyan);
                Txt(Female?TEXT("沿撞击沟寻找含铁矿物"):TEXT("地面侦察   /   42 m 链路"),Right,Pad+47*K,White,.91f);
            }
        }
        if(!Ship->bAirlock || Found){
            DrawRect(Dark,Pad,H-199*K,591*K,83*K);
            Txt(Found?TEXT("飞行记录器    /    驾驶员的留言"):Female?TEXT("工程舱    /    机械师"):TEXT("样品舱    /    地质学家"),Pad+14*K,H-187*K,Cyan,.9f);
            const TCHAR* Call=Female?TEXT("“我让检修机点亮了外门。你去取记录器，我守着信道。”"):TEXT("“看见雪地里那道黑沟了吗？顺着它找。别踩蓝冰。”");
            Txt(Found?TEXT("“我在驾驶舱。无人机切手控了……你们俩，回个话。”"):Call,Pad+14*K,H-151*K,White,.95f);
        }
        if(Ship->MessageUntil>GetWorld()->GetTimeSeconds()) {
            DrawRect(Dark,Pad,H-103*K,570*K,36*K);
            Txt(Ship->Message,Pad+12*K,H-96*K,Amber,.94f);
        }
        DrawRect(Dark,Pad,H-56*K,468*K,33*K);
        Txt(TEXT("WASD  移动    |    F  交互    |    Tab  界面    |    R  重选"),Pad+9*K,H-50*K,White,.88f);
        return;
    }
    DrawRect(Dark,Pad,Pad,438*K,89*K);
    DrawRect(S==0?Amber:Cyan,Pad,Pad,3*K,89*K);
    Txt(Female?TEXT("近日点之后   /   02  地质学家"):TEXT("近日点之后   /   01  程序员兼机械师"),Pad+15*K,Pad+8*K,Cyan,.95f);
    Txt(Ship->Objective(),Pad+15*K,Pad+34*K,White,1.12f);
    static const TCHAR* Steps[]={TEXT("01  /  MAIN BUS OFFLINE"),TEXT("02  /  ALIGN HATCH SERVOS"),TEXT("03  /  ENTER OBSERVATION"),TEXT("03  /  SIGNAL ACQUIRED")};
    Txt(S==1&&!Ship->bLinked?TEXT("02  /  INCOMING CALL"):Steps[S],Pad+15*K,Pad+65*K,S==0?Amber:Cyan,.8f);
    const float X=W*.5f,Y=H*.5f;const int32 Id=Pilot->AimTarget();
    const FLinearColor Ret=Id?Amber:White;
    DrawLine(X-7*K,Y,X-3*K,Y,Ret,1.5f*K);DrawLine(X+3*K,Y,X+7*K,Y,Ret,1.5f*K);
    DrawLine(X,Y-7*K,X,Y-3*K,Ret,1.5f*K);DrawLine(X,Y+3*K,X,Y+7*K,Ret,1.5f*K);
    if((S==0 || (S==1 && Ship->bLinked)) && !Id){
        const FVector Spot=S==0?Ship->Position(-40,-255,163):Ship->Position(347,193,175);
        if(FVector::DotProduct(Spot-Pilot->Camera->GetComponentLocation(),Pilot->Camera->GetForwardVector())>0){
            FVector2D Pos;
            if(PlayerOwner->ProjectWorldLocationToScreen(Spot,Pos,true) && Pos.X>28*K && Pos.X<W-42*K && Pos.Y>120*K && Pos.Y<H-100*K){
                DrawRect(Dark,Pos.X-19*K,Pos.Y-11*K,38*K,23*K);
                Txt(S==0?TEXT("01"):TEXT("02"),Pos.X-10*K,Pos.Y-9*K,Amber,.9f);
            }
        }
    }
    if(Id){
        DrawRect(Dark,X-146*K,Y+22*K,292*K,40*K);
        Txt(Ship->Hint(Id),X-134*K,Y+29*K,Ret,.99f);
        if(Ship->Progress()>0){DrawRect(FLinearColor(.11f,.15f,.18f),X-145*K,Y+63*K,290*K,4*K);
            DrawRect(Cyan,X-145*K,Y+63*K,290*K*Ship->Progress(),4*K);}
    }
    if(!Ship->Message.IsEmpty()&&Ship->MessageUntil>GetWorld()->GetTimeSeconds()){
        DrawRect(Dark,Pad,H-104*K,490*K,38*K);Txt(Ship->Message,Pad+10*K,H-97*K,Amber);
    }
    DrawRect(Dark,Pad,H-56*K,437*K,33*K);
    Txt(S==3?TEXT("Tab  隐藏界面    |    R  重选    |    Alt+F4  退出"):TEXT("WASD  移动     |     鼠标  观察     |     长按 E  维修"),Pad+9*K,H-50*K,White,.9f);
}







