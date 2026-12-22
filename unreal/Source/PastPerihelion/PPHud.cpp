#include "PPShip.h"
#include "MediaTexture.h"
#include "VigilCrew.h"
#include "RiftMap.h"
#include "GameFramework/GameUserSettings.h"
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
    auto* Pilot=Cast<APPPilot>(PlayerOwner->GetPawn());if(!Pilot || (Pilot->bClearView&&!Pilot->Selecting()&&!Pilot->HasMenu()))return;
    APPShip* Ship=Pilot->Ship();if(!Ship)return;
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const float K=FMath::Clamp(FMath::Min(W/1220.f,H/806.f),.38f,2.75f);
    const float Hair=FMath::Max(1.f,.96f*K);
    const float Pad=24*K;const FLinearColor Cyan(.27f,.89f,.96f),White(.88f,.93f,.96f),Amber(1.f,.61f,.20f);
    const FLinearColor Dark(.018f,.035f,.056f,.43f);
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
                i<Fraction*64?C:FLinearColor(.8f,.93f,1,.39f),1.7f*K);
        }
    };
    auto HoldButton=[&](float CX,float CY){
        const float Radius=FMath::Clamp(15.f*K,9.f,39.f);
        Ring(CX,CY,Radius,Pilot->Hold,Cyan);
        for(float D:{-1.f,1.f})DrawLine(CX+D*(Radius+3*K),CY,CX+D*(Radius+7*K),CY,Cyan,Hair);
        Txt(TEXT("F"),CX-4*K,CY-10*K,White,.92f);
    };
    Pilot->Buttons.Reset();Pilot->Hardware.Reset();
    using Panel=APPPilot::EPanel;
    const FLinearColor Ink(.004f,.012f,.025f,.88f),Muted(.52f,.68f,.76f),Line(.48f,.76f,.84f,.26f);
    float MX=-1,MY=-1;
    if(PlayerOwner->bShowMouseCursor)PlayerOwner->GetMousePosition(MX,MY);
    auto Region=[&](float L,float T,float Width,float Height,int Id){
        FBox2D R(FVector2D(L,T),FVector2D(L+Width,T+Height));
        Pilot->Buttons.Add({R,Id});
        return R.IsInside(FVector2D(MX,MY));
    };
    if(Pilot->Panel==Panel::Service){
#include "ColdPanel.inc"
        return;
    }
    if(Pilot->Panel==Panel::Pulse||Pilot->Panel==Panel::Switchboard){
#include "VigilPanel.inc"
        return;
    }
    if(Pilot->Panel==Panel::Coolant || Pilot->Panel==Panel::Tuner || Pilot->Panel==Panel::Grid || Pilot->Panel==Panel::Shelter || Pilot->Panel==Panel::Chart){
#include "FieldPanels.inc"
    }
    if(Pilot->HasMenu()){
        const auto Page=Pilot->Panel;
        const bool Title=Page==Panel::Title;
        const bool Confirm=Page==Panel::Confirm;
        const float A=62*K,Span=415*K;
        DrawRect(FLinearColor(.003f,.01f,.02f,Title?.08:.44),0,0,W,H);
        for(int i=0;i<180;i++){
            float alpha=.95f*(1.f-FMath::SmoothStep(.24f,.69f,i/180.f));
            const float X0=FMath::RoundToFloat(i*W/180.f);DrawRect(FLinearColor(.002f,.009f,.019f,alpha),X0,0,FMath::RoundToFloat((i+1)*W/180.f)-X0,H);
        }
        const float Top=Y-300*K;
        Ring(A+15*K,Top+15*K,12*K,.82f,Cyan);
        DrawLine(A-3*K,Top+23*K,A+33*K,Top+7*K,Amber,2*K);
        Txt(TEXT("P A S T   P E R I H E L I O N     /     0 7"),A+48*K,Top+3*K,Cyan,.82f);
        const TCHAR* Heading=Title?TEXT("近日点之后"):Page==Panel::Pause?TEXT("暂停航行"):Page==Panel::Graphics?TEXT("画质设置"):Page==Panel::Write?TEXT("保存进度"):Page==Panel::Read?TEXT("读取存档"):TEXT("确认操作");
        Txt(Heading,A-3*K,Top+44*K,White,Title?2.64f:2.14f);
        const TCHAR* Lead=Title?TEXT("冰封卫星   /   三个生命信号，一次唤醒机会"):Page==Panel::Pause?TEXT("任务已暂停   ·   ESC 返回"):Page==Panel::Graphics?TEXT("选择后立即生效"):Page==Panel::Write?TEXT("手动记录独立保存，自动存档不受影响"):Page==Panel::Read?TEXT("读取后远程设备将自动收回"):
            Pilot->Pending==5?TEXT("退出游戏？未保存的进度会丢失。"):Pilot->Pending>=21&&Pilot->Pending<=23?TEXT("要覆盖此存档吗？原记录无法恢复。"):TEXT("将离开当前进度。确定继续吗？");
        Txt(Lead,A,Top+128*K,Confirm?Amber:Muted,.94f);
        float L=Top+192*K;
        auto Row=[&](int Id,const FString& Label,const FString& Value=FString()){
            const bool Hover=Region(A,L,Span,44*K,Id);
            const bool Selected=Hover||Pilot->Focus==Pilot->Buttons.Num()-1;
            if(Selected){
                DrawRect(FLinearColor(.085f,.31f,.38f,Hover?.83f:.51f),A,L,Span,44*K);
                DrawRect(Cyan,A,L,2*K,44*K);
                for(int J=0;J<4;J++)DrawLine(A+Span-(21-J*5)*K,L+44*K,A+Span-(16-J*5)*K,L+36*K,Cyan,Hair);
            }
            DrawRect(Line,A,L+44*K,Span,K*.7f);
            Txt(Label,A+16*K,L+9*K,Selected?White:Muted,1.07f);
            if(!Value.IsEmpty())Txt(Value,A+156*K,L+12*K,Selected?White:Cyan,.85f);
            else {
                const float Tip=A+Span-19*K;
                for(float Side:{-1.f,1.f})DrawLine(Tip-6*K,L+(22+6*Side)*K,Tip,L+22*K,Selected?Amber:Muted,1.55f*K);
            }
            L+=51*K;
        };
        if(Title){
            if(Pilot->Slots[0]!=TEXT("空存档"))Row(30,TEXT("继续航行"),Pilot->Slots[0]);
            Row(1,TEXT("新游戏"));Row(2,TEXT("读取存档"));Row(4,TEXT("画质设置"));Row(5,TEXT("退出游戏"));
        }else if(Page==Panel::Pause){
            Row(0,TEXT("继续游戏"));if(Pilot->Ready())Row(3,TEXT("保存进度"));
            Row(2,TEXT("读取存档"));Row(4,TEXT("画质设置"));Row(6,TEXT("返回主菜单"));Row(5,TEXT("退出游戏"));
        }else if(Confirm){
            Row(0,TEXT("取消"));Row(99,TEXT("确定"));
        }else if(Page==Panel::Graphics){
            auto* Pref=UGameUserSettings::GetGameUserSettings();
            const TCHAR* Labels[]={TEXT("低"),TEXT("中"),TEXT("高"),TEXT("极高")};
            for(int I=0;I<4;I++)Row(10+I,Labels[I],Pref->GetOverallScalabilityLevel()==I?TEXT("当前预设"):TEXT("应用"));
            Row(14,TEXT("垂直同步"),Pref->IsVSyncEnabled()?TEXT("开"):TEXT("关"));
            Row(15,TEXT("帧率上限"),Pref->GetFrameRateLimit()>0?FString::Printf(TEXT("%.0f FPS"),Pref->GetFrameRateLimit()):FString(TEXT("无限制")));
            Row(0,TEXT("返回"));
        }else{
            const bool Write=Page==Panel::Write;
            for(int i=Write?1:0;i<=3;i++)Row((Write?20:30)+i,i==0?FString(TEXT("自动存档")):FString::Printf(TEXT("记录  0%d"),i),Pilot->Slots[i]);
            Row(0,TEXT("返回"));
        }
        Txt(Pilot->Feedback.IsEmpty()?TEXT("↑  ↓   选择      ENTER   确认      ESC   返回"):Pilot->Feedback,A,Top+566*K,Amber,.85f);
        DrawRect(Line,W-272*K,H-79*K,224*K,K);
        Txt(TEXT("冷启动    /    v0.0.5"),W-257*K,H-65*K,White,.96f);
        return;
    }
    if(Pilot->bCut&&Pilot->NativeReel){
        DrawRect(FLinearColor::Black,0,0,W,H);
        if(!Pilot->bHadFrame)Txt(TEXT("07    /    正在读取航行记录"),Pad,H-72*K,Muted,.93f);
        return;
    }
    if(Pilot->bCut&&Pilot->Picture){
        DrawRect(FLinearColor::Black,0,0,W,H);
        if(Pilot->bHadFrame){
            const float Width=FMath::Min(W,H*1920.f/804.f),Height=Width*804.f/1920.f;
            DrawTexture(Pilot->Picture,(W-Width)*.5f,(H-Height)*.5f,Width,Height,0,0,1,1,FLinearColor::White,BLEND_Opaque);
        }
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        Txt(TEXT("跳过"),W-113*K,H-49*K,Muted,.9f);
#else
        Txt(TEXT("SPACE   跳过"),W-143*K,H-43*K,Muted,.78f);
#endif
        return;
    }
    if(Pilot->bCut){
        const float T=Pilot->Elapsed;
        const FLinearColor Risk(1,.28f,.105f);
        const float Bar=H*.097f;
        DrawRect(FLinearColor::Black,0,0,W,Bar);DrawRect(FLinearColor::Black,0,H-Bar,W,Bar);
        Txt(TEXT("P P    /    0 7     +     FLIGHT RECORDER"),Pad,Bar*.5f-10*K,Cyan,.86f);
        Txt(FString::Printf(TEXT("T %+.2f   /   S"),T-24.6f),W-174*K,Bar*.5f-10*K,White,.91f);
        const TCHAR* Faults[]={TEXT("避让雷达    /    回波丢失"),TEXT("自动导航    /    姿态失控"),TEXT("偏转护罩    /    供能中断")};
        const float Edge=Pad+9*K;
        for(int j=0;j<3;j++){
            const float Start=3.6f+j*1.68f;
            if(T<Start||T>11.8f)continue;
            const float Top=Bar+(35+30*j)*K;
            DrawRect(Dark,Edge,Top,254*K,29*K);DrawRect(Risk,Edge,Top,3*K,26*K);
            Txt(Faults[j],Edge+13*K,Top+4*K,j==2?Risk:White,.92f);
        }
        if(T>3.4f&&T<10.4f){
            const float A=W-108*K,B=Bar+96*K;
            for(int j=1;j<=3;j++)Ring(A,B,20*j*K,0,Cyan);
            for(int j=0;j<12;j++){
                float Angle=j*.523599f;
                DrawLine(A+K*60*FMath::Cos(Angle),B+K*60*FMath::Sin(Angle),A+K*66*FMath::Cos(Angle),B+K*66*FMath::Sin(Angle),Cyan,Hair);
            }
            const float Sweep=T<3.6f?T*5:2.6f+.06f*FMath::Sin(T*29);
            DrawLine(A,B,A+K*60*FMath::Cos(Sweep),B+K*60*FMath::Sin(Sweep),T<3.6f?Cyan:Risk,Hair);
            if(T>7.8)Ring(A+(10.4f-T)*19*K,B-(10.4f-T)*13*K,3*K,1,Risk);
        }
        const TCHAR* LineText=T<3.6?TEXT("移民星舰  07     /     进入卫星引力区"):T<7.9?TEXT("超新星辐射脉冲   /   主总线故障"):T<10.4?TEXT("碰撞警告   /   左舷来袭"):T<14?TEXT("陨石撞击   /   推进舱失压"):T<17.8?TEXT("主推进器离线   /   姿态控制失效"):T<21.8?TEXT("驾驶席接管   /   切换至手动迫降"):T<24.6?TEXT("拉起   /   下降率超限"):T<29.68?TEXT("地表撞击   /   对接筒断裂"):TEXT("主信号中断    /    休眠舱生命信号  03");
        Txt(LineText,Pad,H-Bar*.5f-11*K,T<3.8?White:Amber,1.04f);
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        Txt(TEXT("点此跳过"),W-129*K,H-Bar*.5f-11*K,Cyan,.96f);
#else
        if(!FParse::Param(FCommandLine::Get(),TEXT("RecordDescent")))
            Txt(TEXT("SPACE    跳过"),W-150*K,H-Bar*.5f-11*K,Cyan,.86f);
#endif
        DrawRect(Risk,0,H-Bar,W*FMath::Min(1.f,T/24.6f),Hair);
        const float Pulse=FMath::Max(0.f,1.f-FMath::Abs(T-10.43f)*4.3f);
        if(Pulse>0)DrawRect(FLinearColor(1,.6f,.32f,Pulse*.76f),0,0,W,H);
        const float Burst=FMath::SmoothStep(28.21f,28.43f,T)*(1.f-FMath::SmoothStep(28.47f,28.72f,T));
        if(Burst>0)DrawRect(FLinearColor(.66f,.82f,1,Burst),0,Bar,W,H-2*Bar);
        if(T>32.35f)DrawRect(FLinearColor(0,0,0,FMath::SmoothStep(32.35f,33.76f,T)),0,0,W,H);
        return;
    }
    if(First||Pilot->Selecting()){
        const float A=X-379*K;
        DrawRect(FLinearColor(0,0,0,.41f),0,0,W,H);
        DrawRect(Ink,A,Y-190*K,758*K,372*K);
        DrawRect(Cyan,A,Y-190*K,154*K,3*K);
        Txt(First?TEXT("01    /    紧急复苏"):TEXT("01    /    远端休眠舱   ·   主供电已恢复"),A+34*K,Y-160*K,Cyan,.92f);
        Txt(First?TEXT("谁先睁开眼睛？"):TEXT("唤醒一位同伴"),A+34*K,Y-127*K,White,1.69f);
        Txt(First?TEXT("应急电池仅够一人苏醒。舰内通讯尚未恢复。"):TEXT("走廊已经塌陷。你们只能通过无线电协作。"),A+34*K,Y-72*K,Muted);
        for(int I=1;I<=2;I++){
            const int CrewId=First?I:Pilot->Candidate(I);
            const float Left=X+(I==1?-346:9)*K;
            const bool Hover=Region(Left,Y-15*K,337*K,105*K,89+I);
            const bool Sel=Pilot->Pick==I || Hover;
            DrawRect(Sel?FLinearColor(.056f,.23f,.29f,.92f):FLinearColor(.021f,.053f,.083f,.98f),Left,Y-15*K,337*K,105*K);
            DrawRect(Sel?Amber:Cyan,Left,Y-15*K,3*K,105*K);
            Txt(FString::Printf(TEXT("%d   /   %s"),I,CrewId==1?TEXT("程序员兼机械师"):CrewId==2?TEXT("地质学家"):TEXT("驾驶员 · 宇航员")),Left+15*K,Y+4*K,White,1.07f);
            Txt(CrewId==1?TEXT("检修机器人   ·   液压抢修"):CrewId==2?TEXT("地质探针   ·   岩芯取样"):TEXT("无人机   ·   高低空测绘"),Left+15*K,Y+45*K,Sel?Amber:Cyan,.92f);
        }
        Txt(First?TEXT("点选船员或按 1 / 2 开始"):Pilot->Pick?TEXT("长按 F 确认，另一人将继续休眠"):TEXT("点选船员或按 1 / 2 选择"),A+34*K,Y+124*K,Amber,.96f);
        if(!First&&Pilot->Pick)HoldButton(X,H*.81f);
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
    FString Task,Detail;FVector Goal;
    Pilot->Guide(Task,Goal,Detail);
    const FVector Here=Pilot->ViewPosition()-Ship->GetActorLocation();
    if(!Ship->bOutside)Goal=Ship->Deck(Goal);
    const FVector Dir=Goal-Here;
    const float Angle=Dir.Size2D()<50?0.f:FRotator::NormalizeAxis(Dir.Rotation().Yaw-Pilot->GetControlRotation().Yaw);
    const bool Outside=Ship->bOutside;
    const int C=Ship->Companion,M=Ship->Mission;
    const float BoxW=338*K;
    const float Anchor=Pad+12*K;
    for(int i=0;i<48;i++){
        const float L=FMath::RoundToFloat(i*BoxW/48.f),R=FMath::RoundToFloat((i+1)*BoxW/48.f);
        DrawRect(FLinearColor(.003f,.012f,.027f,.67*(1-FMath::SmoothStep(.59f,1.f,i/48.f))),Pad+L,Pad,R-L,102*K);
    }
    DrawLine(Pad,Pad,Pad+52*K,Pad,Cyan,Hair*2);
    DrawLine(Pad,Pad,Pad,Pad+15*K,Cyan,Hair);
    Txt(M>=7?TEXT("02    /    余温"):M>=4?TEXT("02    /    重逢"):M?TEXT("01    /    回声"):TEXT("01    /    独醒"),Anchor,Pad+6*K,Cyan,.78f);
    if(M>=1&&M<=3)Txt(FString::Printf(TEXT("  0%d    /    04"),M==3&&Ship->Trail.Mast?4:M),Anchor+148*K,Pad+6*K,Amber,.76f);
    Txt(Task,Anchor,Pad+28*K,White,1.04f);
    Txt(Detail,Anchor,Pad+54*K,Muted,.82f);
    if(M!=19){
        Txt(FString::Printf(TEXT("%.1f m    %s  %.0f°"),Dir.Size2D()/100.,FMath::Abs(Angle)<12?TEXT("前方"):Angle>0?TEXT("向右"):TEXT("向左"),FMath::Abs(Angle)),Anchor,Pad+77*K,Amber,.8f);
        for(int i=-6;i<=6;i++){
            float Ax=Anchor+(193+i*8)*K;
            DrawLine(Ax,Pad+88*K,Ax,Pad+(i%3?85:81)*K,Muted,Hair);
        }
        float Pin=Anchor+(193+FMath::Clamp(Angle,-90.f,90.f)*.53f)*K;
        DrawRect(Amber,Pin-K,Pad+79*K,2*K,12*K);
    }
    if(M>=7&&Ship->Partner){
        const auto* Mate=Ship->Partner.Get();
        const auto Where=Mate->Anchor()-Here;
        const float YP=Outside?H*.273f:Pad+40*K;
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        const float Row=FMath::Max(YP,H*.282f);
#else
        const float Row=YP;
#endif
        DrawRect(Dark,W-Pad-205*K,Row,205*K,37*K);
        const TCHAR* State=Ship->LockedCrew()?Mate->IsWorking?TEXT("作业中"):TEXT("就位中"):Mate->Stationed?TEXT("T  召回"):TEXT("T  留守");
        Txt(FString::Printf(TEXT("%s     %.1f m"),State,Where.Size2D()*.01),W-Pad-191*K,Row+8*K,Mate->Stationed?Amber:Cyan,.878f);
        if(Where.Size2D()>637){
            const float DirAngle=FMath::DegreesToRadians(float(Where.Rotation().Yaw-Pilot->GetControlRotation().Yaw));
            const float TX=X+FMath::Sin(DirAngle)*118*K,TY=Y-FMath::Cos(DirAngle)*89*K;
            Ring(TX,TY,5*K,1,Cyan);
            DrawLine(TX-3*K,TY,TX+3*K,TY,Cyan,Hair);
        }
    }
    const bool Saved=GetWorld()->GetTimeSeconds()<Pilot->SaveFlash;
    const TCHAR* Crew= !C?TEXT("AI    /    通讯离线"):C==3?TEXT("03   /   驾驶员"):C==1?TEXT("01   /   机械师"):TEXT("02   /   地质学家");
    DrawRect(Dark,W-Pad-164*K,Pad,164*K,33*K);
    Txt(Saved?TEXT("已保存"):!Pilot->OnRadio()?TEXT("复苏中"):Crew,W-Pad-151*K,Pad+7*K,Saved?Amber:Cyan,.84f);
    for(int j=0;j<4;j++)DrawRect(C&&Pilot->OnRadio()?Cyan:Muted,W-Pad-(31-j*6)*K,Pad+(21-j*3)*K,3*K,(4+j*3)*K);
    if(Outside){
        const float Heat=Ship->Trail.Heat;
        const auto TempColor=Heat<28.f?Amber:Cyan;
        const float Right=W-Pad-164*K;
        DrawRect(Dark,Right,Pad+34*K,164*K,99*K);
        Txt(FString::Printf(TEXT("%s    %3.0f%%"),Pilot->Warm()?TEXT("回温"):TEXT("储热"),Heat),Right+13*K,Pad+40*K,TempColor,.85f);
        DrawRect(Line,Right+14*K,Pad+66*K,136*K,3*K);
        DrawRect(TempColor,Right+14*K,Pad+66*K,136*K*Heat*.01,3*K);
        Txt(FString::Printf(TEXT("风速  %02.0f m/s"),6.f+Ship->WindStrength()*23.f),Right+13*K,Pad+74*K,Muted,.79f);
        Txt(FString::Printf(TEXT("M  地图     %d / 4"),Ship->Trail.Count()),Right+13*K,Pad+101*K,White,.85f);
        if(M==3&&!Ship->Trail.Mast && Dir.Size2D()<1960 && (Pilot->Rover||Pilot->bScanning)){
            const float P=FMath::Min(Pilot->SurveyLock/1.4f,1.f);
            DrawRect(Dark,X-115*K,Y-88*K,230*K,44*K);
            Txt(P>.999?TEXT("稳定   /   保持位置"):P>0?TEXT("稳定中"):C==3?TEXT("高度 15 至 20 米，悬停"):TEXT("靠近基座后停下"),X-101*K,Y-82*K,P>.999?Cyan:Amber,.94f);
            DrawRect(Line,X-98*K,Y-55*K,196*K,4*K);DrawRect(Cyan,X-98*K,Y-55*K,196*K*P,4*K);
        }
        FString Status=Female?TEXT("Q   地质探针"):TEXT("Q   检修机器人");
        if(C && Pilot->OnRadio())Status+=C==3?TEXT("     E   无人机"):C==2?TEXT("     E   探针"):TEXT("     E   检修机");
        if(Pilot->bDrone)Status=FString::Printf(TEXT("航高 %.1f m    /    空格升   C 降   E 返航"),(Here.Z-Ship->Height(Here.X,Here.Y))/100.);
        else if(Pilot->Rover)Status=FString::Printf(TEXT("R-01   /   %.1f / %.0f m     %s 收回"),FVector::Dist2D(Pilot->ViewPosition(),Pilot->GetActorLocation())/100.,Pilot->Reach()/100.f,C==1?TEXT("E"):TEXT("Q"));
        else if(Pilot->bScanning)Status=M==1&&C==2?TEXT("探针   /   定位盐冰剖面"):M==2&&C==2?TEXT("探针   /   寻找致密岩层"):Ship->Rift(Here.X,Here.Y)<160?TEXT("探针   /   冰裂沟边缘松动"):TEXT("探针   /   扫描金属与水冰");
        if(Pilot->bScanning && Ship->bSurveyed && Ship->Trail.Carrier<3 && !C){
            Status=Ship->Trail.Carrier==0?TEXT("探针  /  靠近左侧冰楔测量回波"):
                Ship->Trail.Carrier==1?TEXT("左  3.2 cm  /  继续测右侧冰楔"):TEXT("左  3.2 cm     右  8.7 cm    /    选择薄层");
        }
        if(Pilot->bScanning && C==2 && (M==1||M==2)){
            const double Signal=FMath::Clamp(1.-Dir.Size2D()/3600.,0.,1.);
            Status=Dir.Size2D()<276 ? (M==1?TEXT("盐冰   /   高孔隙率   ·   禁止锚固"):TEXT("玄武岩   /   低孔隙率   ·   可锚固")):
                FString::Printf(TEXT("探针   /   反射信号  %.0f%%   ·   E 收回"),Signal*100.);
        }
        if(!C&&!Pilot->Rover&&!Pilot->bScanning)Status+=TEXT("       Shift   加速");
        if(Here.Size2D()>34900)Status=TEXT("接近系留极限，请立即折返");
        DrawRect(Ink,W-Pad-394*K,H-68*K,394*K,40*K);
        Txt(Status,W-Pad-380*K,H-59*K,White,.87f);
    }
    if(!Outside && (Pilot->Rover||Pilot->CanService())){
        DrawRect(Ink,W-Pad-309*K,H-68*K,309*K,40*K);
        Txt(Pilot->Rover?TEXT("Q    断开检修机     /     返回本人"):TEXT("Q    连接 05 号舱内检修机"),W-Pad-293*K,H-59*K,White,.93f);
    }
    if(Action){
        static const TCHAR* Labels[]={TEXT(""),TEXT("检查配电台"),TEXT("操作调压阀"),TEXT("试开隔离板"),TEXT("取回记录器"),TEXT("装入主电芯"),TEXT("确认苏醒"),TEXT("解析记录器"),TEXT("完成勘察"),TEXT("提交方案"),TEXT("修复联锁"),TEXT("启动绞盘"),TEXT("与同伴交谈"),TEXT(""),TEXT("打开旁通阀"),TEXT("释放破冰栓"),TEXT("穿戴背包"),TEXT("校准天线"),TEXT("隔离电芯"),TEXT("分配供能"),TEXT("锁定支点"),TEXT("回收零件"),TEXT("读取留言"),TEXT("连接旁路"),TEXT("启动热喷嘴"),TEXT("复位联轴器"),TEXT("启动飞轮"),TEXT("接通主供电"),
        TEXT("诊断休眠舱"),TEXT("交接稳压阀"),TEXT("同步脉冲"),TEXT("取伴热管"),TEXT("交接上游阀"),TEXT("开启下游阀"),
        TEXT("开始协作"),TEXT("解锁钻头"),TEXT("提起换热芯"),TEXT("安装换热芯"),TEXT("分配余热"),TEXT("交谈"),TEXT("拉开维修抽屉"),TEXT("驱动应急绞盘"),TEXT("测左侧冰楔"),TEXT("测右侧冰楔"),TEXT("施加短脉冲"),TEXT("取下保温箱")};
        const TCHAR* Verb=Action==8?(C==3?TEXT("拍摄断面"):C==2?TEXT("提取样本"):TEXT("抢修节点")):Action<UE_ARRAY_COUNT(Labels)?Labels[Action]:TEXT("交互");
        DrawRect(Dark,X-81*K,Y+25*K,162*K,39*K);
        HoldButton(X-58*K,Y+44*K);
        Txt(Verb,X-29*K,Y+34*K,White,.89f);
    }else{
        DrawRect(White,X-Hair,Y-Hair,Hair*2,Hair*2);
        for(int Sign:{-1,1})DrawLine(X+Sign*5*K,Y,X+Sign*8*K,Y,White,Hair);
    }
    if(Ship->MessageUntil>GetWorld()->GetTimeSeconds()){
        DrawRect(Ink,X-437*K,H-147*K,874*K,43*K);DrawRect(Amber,X-437*K,H-147*K,2*K,43*K);
        Txt(Ship->Message,X-420*K,H-136*K,White,.88f);
    }
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    Ring(W*.16f,H*.78f,47*K,0,Cyan);
    Txt(TEXT("移动"),W*.16f-17*K,H*.78f-10*K,White,.86f);
    HoldButton(W*.88f,H*.8f);
    Txt(TEXT("菜单"),W*.924f,H*.122f,Amber);
    if(Outside||Pilot->CanService()||Pilot->Rover){
        Txt(TEXT("Q"),W*.903f,H*.55f,Cyan,1.3f);
        if(C)Txt(TEXT("E"),W*.77f,H*.55f,Cyan,1.3f);
        if(Pilot->bDrone){Txt(TEXT("升"),W*.63f,H*.69f,Cyan,1.2f);Txt(TEXT("降"),W*.63f,H*.83f,Cyan,1.2f);}
    }
#else
    if(!Outside && !Ship->bAirlock){DrawRect(Dark,Pad,H-57*K,345*K,31*K);
    Txt(TEXT("WASD   移动      F   长按      Tab   界面      Esc   菜单"),Pad+10*K,H-52*K,White,.76f);}
#endif
}
