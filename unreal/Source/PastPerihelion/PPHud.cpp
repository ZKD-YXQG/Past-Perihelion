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
    const auto* Pilot=Cast<APPPilot>(PlayerOwner->GetPawn());if(!Pilot || (Pilot->bClearView&&!Pilot->Selecting()))return;
    APPShip* Ship=Pilot->Ship();if(!Ship)return;
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const float K=FMath::Clamp(FMath::Min(W/1150.f,H/720.f),.35f,2.4f);
    const float Pad=24*K;const FLinearColor Cyan(.27f,.89f,.96f),White(.88f,.93f,.96f),Amber(1.f,.61f,.20f);
    const FLinearColor Dark(.018f,.035f,.056f,.58f);
    auto Txt=[&](const FString& T,float X,float Y,FLinearColor C,float Scale=1.f){
        static const auto Font=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        FCanvasTextItem Item(FVector2D(X,Y),FText::FromString(T),FSlateFontInfo(Font,13.f*K*Scale),C);Item.Font=GEngine->GetMediumFont();Canvas->DrawItem(Item);
    };

    using EWake=APPPilot::EWake;
    const bool First=Pilot->Wake==EWake::Waiting;
    const bool Female=Pilot->Wake==EWake::Female;
    const float X=W*.5f,Y=H*.5f;
    const int Action=Pilot->Action();
    auto Ring=[&](float CX,float CY,float R,float Fraction,FLinearColor C){
        for(int i=0;i<64;i++){
            const float A=i*.09817477f,B=A+.09817477f;
            DrawLine(CX+R*FMath::Sin(A),CY-R*FMath::Cos(A),CX+R*FMath::Sin(B),CY-R*FMath::Cos(B),
                i<Fraction*64?C:FLinearColor(.8f,.93f,1,.32f),3*K);
        }
    };
    auto HoldButton=[&](float CX,float CY){
        Ring(CX,CY,25*K,Pilot->Hold,Cyan);
        Txt(TEXT("F"),CX-6*K,CY-13*K,White,1.18f);
    };
    if(First||Pilot->Selecting()){
        const float A=X-367*K;
        DrawRect(Dark,A,Y-185*K,734*K,362*K);
        DrawRect(Cyan,A,Y-185*K,734*K,2*K);
        Txt(First?TEXT("PAST PERIHELION    /    0.0.2     +     BLUE TERMINATOR"):TEXT("02   /   主供电已恢复     +     可复苏人数   01"),A+32*K,Y-159*K,Cyan,.94f);
        Txt(First?TEXT("近日点之后    /    复苏"):TEXT("选择第二位苏醒者"),A+32*K,Y-124*K,White,1.61f);
        Txt(First?TEXT("星舰半埋在冰原中。应急电池仅够舰载 AI 唤醒一人。"):TEXT("两座休眠舱都在远端。复苏后，舱间通讯将重新上线。"),A+32*K,Y-68*K,White);
        for(int I=1;I<=2;I++){
            const int CrewId=First?I:Pilot->Candidate(I);
            const float Left=X+(I==1?-337:10)*K;
            DrawRect(Dark,Left,Y-12*K,327*K,93*K);
            const auto Tone=Pilot->Pick==I?Amber:Cyan;
            DrawRect(Tone,Left,Y-12*K,3*K,93*K);
            Txt(CrewId==1?TEXT("1    /    程序员兼机械师"):CrewId==3?TEXT("2    /    驾驶员 · 宇航员"):I==1?TEXT("1    /    地质学家"):TEXT("2    /    地质学家"),Left+17*K,Y+4*K,Tone,1.06f);
            Txt(CrewId==1?TEXT("机器人遥控   /   工程维修"):CrewId==3?TEXT("无人机手控   /   星舰驾驶"):TEXT("矿物探测   /   生物培育"),Left+17*K,Y+44*K,White,.9f);
        }
        Txt(First?TEXT("按 1 或 2 选择首位苏醒者   ·   其余两人保持低温"):Pilot->Pick?TEXT("长按 F 确认复苏"):TEXT("按 1 或 2 选择，随后长按 F 确认"),A+32*K,Y+115*K,Amber,.91f);
        if(!First && Pilot->Pick)HoldButton(X,H*.82f);
        return;
    }
    if(!Pilot->Ready()){
        const float T=Pilot->Intro;
        const float Close=1-FMath::SmoothStep(.7f,3.6f,T)+.55f*FMath::Exp(-FMath::Square((T-3.55f)/.21f));
        DrawRect(FLinearColor::Black,0,0,W,Y*Close);
        DrawRect(FLinearColor::Black,0,H-Y*Close,W,Y*Close);
        DrawRect(Dark,X-281*K,H*.74f,562*K,78*K);
        Txt(TEXT("舰载 AI    /    紧急复苏程序"),X-261*K,H*.74f+10*K,Cyan,.9f);
        Txt(T<2?TEXT("检测到撞击。正在解除低温保护。"):T<4?TEXT("睁开眼睛，慢慢呼吸。你的心率正在恢复。"):TEXT("另外两人仍在休眠。请先接通左侧的应急回路。"),X-261*K,H*.74f+39*K,White);
        return;
    }
    const auto Stage=Ship->Stage();
    const bool Safe=Stage==ERepairStage::Safe,Outside=Ship->bOutside,Found=Ship->bSurveyed;
    const FVector Here=Pilot->ViewPosition()-Ship->GetActorLocation();
    const bool Chapter2=Safe && Found && !Outside;
    FString Task=Ship->Objective();
    FVector Goal=Stage==ERepairStage::Dark?FVector(-40,-255,124):Stage==ERepairStage::Powered?FVector(352,193,128):FVector(840,0,125);
    if(Safe){
        Goal=Outside&&!Found?Ship->Beacon():Chapter2&&!Ship->bMainPower?FVector(965,220,116):FVector(1221,-370,115);
        Task=Ship->Companion?TEXT("舱间通讯已连接   /   自由探索"):Chapter2?TEXT("在观测舱供电台恢复主电源"):Outside?(Found?TEXT("返回蓝灯气闸"):TEXT("沿撞击沟寻找橙色信标")):TEXT("经观测窗右侧气闸出舱");
    }
    const FVector Dir=Goal-Here;
    const float Angle=FRotator::NormalizeAxis(Dir.Rotation().Yaw-Pilot->GetControlRotation().Yaw);
    const TCHAR* Bearing=FMath::Abs(Angle)<13?TEXT("前方"):Angle>0?TEXT("向右"):TEXT("向左");
    DrawRect(Dark,Pad,Pad,420*K,92*K);
    DrawRect(Cyan,Pad,Pad,3*K,92*K);
    Txt(Ship->Companion||Chapter2?TEXT("02   /   借火"):TEXT("01   /   复苏"),Pad+14*K,Pad+9*K,Cyan,.84f);
    Txt(Task,Pad+14*K,Pad+34*K,White,1.05f);
    const FString Nav=Here.Size2D()>13900?TEXT("接近系留极限，请折返"):FString::Printf(TEXT("%.1f m   /   %s  %.0f°"),Dir.Size2D()/100.,Bearing,FMath::Abs(Angle));
    Txt(Nav,Pad+14*K,Pad+64*K,Amber,.87f);
    if(!Action){Ring(X,Y,4*K,1,White);}
    if(Outside){
        DrawRect(Dark,W-Pad-324*K,Pad,324*K,74*K);
        const float Right=W-Pad-309*K;
        Txt(Female?TEXT("Q   /   地质探针"):TEXT("Q   /   检修机器人 R-01"),Right,Pad+10*K,Cyan,.91f);
        FString Info=Female?TEXT("扫描冰层及矿物异常"):TEXT("遥控侦察   ·   64 m 链路");
        if(Pilot->Rover)Info=FString::Printf(TEXT("%.1f m    /    Q 切回本人"),FVector::Dist2D(Pilot->ViewPosition(),Pilot->GetActorLocation())/100.);
        if(Pilot->bScanning)Info=Ship->Rift(Here.X,Here.Y)<160?TEXT("冰裂沟   ·   边缘松动"):FMath::Abs(Here.Y+1460-.62*Here.X)<210?TEXT("撞击沟   ·   含铁矿物异常"):TEXT("表层水冰   ·   夹杂岩屑");
        Txt(Info,Right,Pad+39*K,White,.9f);
    }
    if(Action>0 && Action<6){
        static const TCHAR* Labels[]={TEXT(""),TEXT("接通应急回路"),TEXT("校准舱门"),TEXT("开启气闸"),TEXT("取回飞行记录器"),TEXT("恢复主供电")};
        HoldButton(X,Y+49*K);
        DrawRect(Dark,X-115*K,Y+84*K,230*K,36*K);
        Txt(FString(TEXT("长按   /   "))+Labels[Action],X-91*K,Y+90*K,White,.9f);
    }
    const bool Notice=Ship->MessageUntil>GetWorld()->GetTimeSeconds();
    if(Notice||Ship->Companion){
        const TCHAR* Reply=Ship->Companion==3?TEXT("驾驶员   /   我在驾驶舱。先把无人机切到手控。"):Ship->Companion==1?TEXT("机械师   /   我看见你的信号了。检修机马上到。"):TEXT("地质学家   /   我听得到。先别动那块蓝冰。");
        DrawRect(Dark,Pad,H-111*K,580*K,41*K);
        Txt(Notice?Ship->Message:FString(Reply),Pad+12*K,H-101*K,White,.94f);
    }
#if PLATFORM_ANDROID
    Ring(W*.16f,H*.78f,47*K,0,Cyan);
    Txt(TEXT("移动"),W*.16f-17*K,H*.78f-10*K,White,.86f);
    HoldButton(W*.88f,H*.8f);
    if(Outside)Txt(TEXT("Q"),W*.875f,H*.55f,Cyan,1.3f);
#else
    DrawRect(Dark,Pad,H-56*K,482*K,33*K);
    Txt(TEXT("WASD  移动    /    长按 F  操作    /    Tab  界面    /    R  重选"),Pad+10*K,H-50*K,White,.86f);
#endif
}
