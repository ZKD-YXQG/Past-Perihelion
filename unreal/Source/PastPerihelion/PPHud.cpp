#include "PPShip.h"
#include "MediaTexture.h"
#include "VigilCrew.h"
#include "RiftMap.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Canvas.h"
#include "PPGlyphRun.h"
#include "PrismPen.h"
#include "ColdCinema.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
namespace {
struct FFlightLine {float Begin,End;const TCHAR* Track;const TCHAR* Zh;const TCHAR* En;};
const FFlightLine FlightLines[]={
#include "FlightLog.inc"
};
}
void APPHud::DrawHUD(){
    Super::DrawHUD();if(!Canvas||!GEngine||!PlayerOwner)return;
    auto* Pilot=Cast<APPPilot>(PlayerOwner->GetPawn());if(!Pilot || (Pilot->bClearView&&!Pilot->Selecting()&&!Pilot->HasMenu()))return;
    APPShip* Ship=Pilot->Ship();if(!Ship)return;
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    PPFilm::GameFrame();
#endif
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const float K=FMath::Max(.05f,FMath::Min(W/1220.f,H/806.f));
    const float Hair=FMath::Max(1.f,.96f*K);
    const float Pad=24*K;const FLinearColor Cyan(.27f,.89f,.96f),White(.88f,.93f,.96f),Amber(1.f,.61f,.20f);
    const FLinearColor Dark(.018f,.035f,.056f,.43f);
    auto Txt=[&](const FString& T,float X,float Y,FLinearColor C,float Scale=1.f,float Limit=0.f,bool Center=false){
        static const auto Font=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        static const auto Latin=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/Roboto-Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        const float ideal=K*(52.f/3.f)*Scale;
        const int32 pixels=FMath::Max(3,FMath::RoundToInt(FMath::Clamp(12.f,ideal,ideal*1.16f)*Canvas->GetDPIScale()));
        FPPGlyphRun Item(*Canvas,PPText::English()&&!T.Contains(TEXT("中文"))?Latin:Font,T,pixels,C);
        const float span=Item.Fit(Limit);
        Item.Place(X,Y+.63f*(ideal-Item.HeightPx()/Canvas->GetDPIScale()),span,Center?1:0);
        Canvas->DrawItem(Item);
    };

    using EWake=APPPilot::EWake;
    const bool First=Pilot->Wake==EWake::Waiting;
    const bool Female=Pilot->Wake==EWake::Female;
    const float X=W*.5f,Y=H*.5f;
    const int Action=Pilot->Action();
    P7Draw::FChartPen RulingPen(Canvas);
    auto Hairline=[&](float ax,float ay,float bx,float by,FLinearColor tint,float width){
        RulingPen.Line(FVector2D(ax,ay),FVector2D(bx,by),tint,width);
    };
    auto Ring=[&](float CX,float CY,float R,float Fraction,FLinearColor C){
        const float stop=360.f*FMath::Clamp(Fraction,0.f,1.f);
        const FVector2D at(CX,CY);
        RulingPen.Orbit(at,R,R,0,stop,360,FLinearColor(.8f,.93f,1,.39f),1.7f*K);
        RulingPen.Orbit(at,R,R,0,0,stop,C,1.7f*K);
    };
    auto HoldButton=[&](float CX,float CY){
        const float Radius=FMath::Clamp(15.f*K,9.f,39.f);
        Ring(CX,CY,Radius,Pilot->Hold,Cyan);
        for(float D:{-1.f,1.f})Hairline(CX+D*(Radius+3*K),CY,CX+D*(Radius+7*K),CY,Cyan,Hair);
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
        Hairline(A-3*K,Top+23*K,A+33*K,Top+7*K,Amber,2*K);
        Txt(TEXT("P A S T   P E R I H E L I O N     /     0 7"),A+48*K,Top+3*K,Cyan,.82f);
        const TCHAR* Heading=Title?PP_WORD("近日点之后","Past Perihelion"):Page==Panel::Pause?PP_WORD("暂停航行","Flight paused"):Page==Panel::Graphics?PP_WORD("画质设置","Graphics"):Page==Panel::Write?PP_WORD("保存进度","Save game"):Page==Panel::Read?PP_WORD("读取存档","Load game"):PP_WORD("确认操作","Confirm");
        Txt(Heading,A-3*K,Top+44*K,White,Title?2.64f:2.14f,Span);
        const TCHAR* Lead=Title?PP_WORD("冰封卫星   /   三个生命信号，一次唤醒机会","A frozen moon   /   Three survivors. Power to wake one."):Page==Panel::Pause?PP_WORD("任务已暂停   ·   ESC 返回","Paused   ·   ESC to resume"):Page==Panel::Graphics?PP_WORD("选择后立即生效","Changes apply immediately"):Page==Panel::Write?PP_WORD("手动记录独立保存，自动存档不受影响","Manual saves leave your autosave intact."):Page==Panel::Read?PP_WORD("读取后远程设备将自动收回","Remote tools will return on load."):
            Pilot->Pending==5?PP_WORD("退出游戏？未保存的进度会丢失。","Quit? Unsaved progress will be lost."):Pilot->Pending>=21&&Pilot->Pending<=23?PP_WORD("要覆盖此存档吗？原记录无法恢复。","Overwrite this save? This cannot be undone."):PP_WORD("将离开当前进度。确定继续吗？","Leave your current game?");
        Txt(Lead,A,Top+128*K,Confirm?Amber:Muted,.94f,Span+53*K);
        float L=Top+(Page==Panel::Graphics?164:192)*K;
        auto Row=[&](int Id,const FString& Label,const FString& Value=FString()){
            const bool Hover=Region(A,L,Span,44*K,Id);
            const bool Selected=Hover||Pilot->Focus==Pilot->Buttons.Num()-1;
            if(Selected){
                DrawRect(FLinearColor(.085f,.31f,.38f,Hover?.83f:.51f),A,L,Span,44*K);
                DrawRect(Cyan,A,L,2*K,44*K);
                for(int J=0;J<4;J++)Hairline(A+Span-(21-J*5)*K,L+44*K,A+Span-(16-J*5)*K,L+36*K,Cyan,Hair);
            }
            DrawRect(Line,A,L+44*K,Span,K*.7f);
            Txt(Label,A+16*K,L+9*K,Selected?White:Muted,1.07f,(Value.IsEmpty()?364:133)*K);
            if(!Value.IsEmpty())Txt(Value,A+156*K,L+12*K,Selected?White:Cyan,.85f,247*K);
            else {
                const float Tip=A+Span-19*K;
                for(float Side:{-1.f,1.f})Hairline(Tip-6*K,L+(22+6*Side)*K,Tip,L+22*K,Selected?Amber:Muted,1.55f*K);
            }
            L+=(Page==Panel::Graphics?48:51)*K;
        };
        if(Title){
            if(Pilot->Slots[0]!=PP_WORD("空存档","Empty"))Row(30,PP_WORD("继续航行","Continue"),Pilot->Slots[0]);
            Row(1,PP_WORD("新游戏","New game"));Row(2,PP_WORD("读取存档","Load game"));Row(4,PP_WORD("画质设置","Graphics"));Row(7,PP_WORD("语言","Language"),PP_WORD("English   ·   L","中文   ·   L"));Row(5,PP_WORD("退出游戏","Quit game"));
        }else if(Page==Panel::Pause){
            Row(0,PP_WORD("继续游戏","Resume"));if(Pilot->Ready())Row(3,PP_WORD("保存进度","Save game"));
            Row(2,PP_WORD("读取存档","Load game"));Row(4,PP_WORD("画质设置","Graphics"));Row(7,PP_WORD("语言","Language"),PP_WORD("English   ·   L","中文   ·   L"));Row(6,PP_WORD("返回主菜单","Main menu"));Row(5,PP_WORD("退出游戏","Quit game"));
        }else if(Confirm){
            Row(0,PP_WORD("取消","Cancel"));Row(99,PP_WORD("确定","Confirm"));
        }else if(Page==Panel::Graphics){
            auto* Pref=UGameUserSettings::GetGameUserSettings();
            const TCHAR* Labels[]={PP_WORD("低","Low"),PP_WORD("中","Medium"),PP_WORD("高","High"),PP_WORD("极高","Ultra")};
            for(int I=0;I<4;I++)Row(10+I,Labels[I],Pref->GetOverallScalabilityLevel()==I?PP_WORD("当前预设","Current"):PP_WORD("应用","Apply"));
            Row(14,PP_WORD("垂直同步","VSync"),Pref->IsVSyncEnabled()?PP_WORD("开","On"):PP_WORD("关","Off"));
            Row(16,PP_WORD("影片字幕","Captions"),PPText::MovieCaptions()?PP_WORD("开","On"):PP_WORD("关","Off"));
            Row(15,PP_WORD("帧率上限","FPS limit"),Pref->GetFrameRateLimit()>0?FString::Printf(TEXT("%.0f FPS"),Pref->GetFrameRateLimit()):FString(PP_WORD("无限制","Unlimited")));
            Row(0,PP_WORD("返回","Back"));
        }else{
            const bool Write=Page==Panel::Write;
            for(int i=Write?1:0;i<=3;i++)Row((Write?20:30)+i,i==0?FString(PP_WORD("自动存档","Autosave")):PP_FORMAT("记录  0%d","Save  0%d",i),Pilot->Slots[i]);
            Row(0,PP_WORD("返回","Back"));
        }
        Txt(Pilot->Feedback.IsEmpty()?PP_WORD("↑  ↓   选择      ENTER   确认      ESC   返回","Up/Down  Select    ENTER  Confirm    ESC  Back"):Pilot->Feedback,A,Top+565*K,Amber,.85f,Span+55*K);
        DrawRect(Line,W-272*K,H-79*K,224*K,K);
        Txt(PP_WORD("赤道航线    /    0.0.6 DEV","Equator   /   0.0.6 DEV"),W-257*K,H-65*K,White,.96f,223*K);
        return;
    }
    auto LoadPlate=[&](){
        const FLinearColor Gold(.963f,.676f,.342f);
        DrawRect(FLinearColor(.005f,.015f,.018f),0,0,W,H);
        const FVector2D center(X,Y-26*K);
        const float degrees=float(FMath::Fmod(Pilot->GetWorld()->GetRealTimeSeconds()*53.,360.));
        for(float tilt:{-26.f,26.f})
            RulingPen.Orbit(center,85*K,26*K,tilt,0,360,Line,Hair);
        RulingPen.Orbit(center,60*K,60*K,0,0,360,Muted,Hair);
        RulingPen.Orbit(center,48*K,48*K,0,degrees,degrees+103.f,Gold,1.89f*K);
        for(float sign:{-1.f,1.f}){
            Hairline(X+sign*100*K,center.Y,X+sign*210*K,center.Y,Line,Hair);
            Hairline(X,center.Y-20*K,X+sign*11*K,center.Y,Gold,Hair);
            Hairline(X,center.Y+20*K,X+sign*11*K,center.Y,Gold,Hair);
        }
        Txt(PP_WORD("07    /    正在读取航行记录","07   /   Reading flight log"),X,Y+76*K,White,1.03f,W*.77f,true);
    };
    if(Pilot->bCut&&Pilot->NativeReel){
        if(!Pilot->bHadFrame)LoadPlate();
        else DrawRect(FLinearColor::Black,0,0,W,H);
        return;
    }
    auto CaptionControl=[&](){
        const bool on=PPText::MovieCaptions();
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        const float ax=W-322*K,ay=13*K;
        Region(ax,ay,134*K,48*K,16);
        DrawRect(Ink,ax,ay,134*K,48*K);
        Txt(on?PP_WORD("字幕 · 开","CC On"):PP_WORD("字幕 · 关","CC Off"),ax+67*K,ay+15*K,on?Cyan:White,.94f,118*K,true);
#else
        if(!FParse::Param(FCommandLine::Get(),TEXT("RecordDescent")))
            Txt(on?PP_WORD("C  字幕开","C  CC On"):PP_WORD("C  字幕关","C  CC Off"),W-307*K,23*K,on?Cyan:Muted,.85f,121*K);
#endif
    };
    if(Pilot->bCut&&Pilot->Picture){
        if(!Pilot->bHadFrame)LoadPlate();
        else{
            DrawRect(FLinearColor::Black,0,0,W,H);
            const float Width=FMath::Min(W,H*1920.f/804.f),Height=Width*804.f/1920.f;
            DrawTexture(Pilot->Picture,(W-Width)*.5f,(H-Height)*.5f,Width,Height,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            const float Media=Pilot->Elapsed;
            if(PPText::MovieCaptions())for(const auto& Caption:FlightLines){
                if(Media<Caption.Begin || Media>=Caption.End)continue;
                const bool Main=Caption.Begin<5.f;
                const float Fade=FMath::SmoothStep(0.f,Main?1.36f:.27f,FMath::Min(Media-Caption.Begin,Caption.End-Media));
                const TCHAR* LineText=PPText::English()?Caption.En:Caption.Zh;
                const FLinearColor Paper(.91f,.954f,1.f,Fade);
                const FLinearColor Fog(.002f,.012f,.021f,Fade*.72f);
                const FLinearColor IndexInk(.4f,.881f,.919f,Fade);
                if(Main){
                    const float Base=Y+.164f*Height;
                    Txt(LineText,X+K,Base+K,Fog,2.14f,Width*.84f,true);
                    Txt(LineText,X,Base,Paper,2.14f,Width*.84f,true);
                    Txt(Caption.Track,X,Base+55*K,IndexInk,.81f,Width*.67f,true);
                }else{
                    const float Inset=.054f*Width;
                    const float Left=X-Width*.5f+Inset;
                    const float Base=FMath::Min(Y+Height*.5f+8*K,H-78*K);
                    const float Span=Width-2*Inset;
                    if(Base<Y+Height*.5f)DrawRect(Fog,Left-9*K,Base-5*K,Span+18*K,61*K);
                    DrawRect(IndexInk,Left,Base+3*K,2*K,42*K);
                    Txt(Caption.Track,Left+13*K,Base,IndexInk,.77f,Span-142*K);
                    Txt(LineText,Left+13*K,Base+19*K,Paper,1.08f,Span-144*K);
                }
                break;
            }
        }
        CaptionControl();
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        Txt(PP_WORD("跳过","Skip"),W-113*K,H-49*K,Muted,.9f);
#else
        Txt(PP_WORD("SPACE   跳过","SPACE  Skip"),W-143*K,H-43*K,Muted,.78f);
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
        const TCHAR* Faults[]={PP_WORD("避让雷达    /    回波丢失","Radar    /    No return"),PP_WORD("自动导航    /    姿态失控","Guidance    /    Attitude lost"),PP_WORD("偏转护罩    /    供能中断","Deflector    /    No power")};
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
                Hairline(A+K*60*FMath::Cos(Angle),B+K*60*FMath::Sin(Angle),A+K*66*FMath::Cos(Angle),B+K*66*FMath::Sin(Angle),Cyan,Hair);
            }
            const float Sweep=T<3.6f?T*5:2.6f+.06f*FMath::Sin(T*29);
            Hairline(A,B,A+K*60*FMath::Cos(Sweep),B+K*60*FMath::Sin(Sweep),T<3.6f?Cyan:Risk,Hair);
            if(T>7.8)Ring(A+(10.4f-T)*19*K,B-(10.4f-T)*13*K,3*K,1,Risk);
        }
        const TCHAR* LineText=T<3.6?PP_WORD("曙光赤道进近   /   碎石环已锁定，偏转护盾启动","Eos equator approach   /   Ring detected. Deflector online."):T<7.9?PP_WORD("超新星辐射脉冲   /   主总线故障","Supernova pulse   /   Main bus failure"):T<10.4?PP_WORD("护盾离线   /   K12 左舷接近","Shield down   /   K12 closing on port"):T<14?PP_WORD("陨石撞击   /   推进舱失压","Impact   /   Drive bay venting"):T<17.8?PP_WORD("主推进器离线   /   姿态控制失效","Main drive lost   /   No attitude control"):T<21.8?PP_WORD("制动失败   /   沿原进近轨迹下坠","Braking failed   /   Ballistic descent on approach"):T<24.6?PP_WORD("错过赤道着陆窗   /   北纬 61° 迫近","Equatorial landing lost   /   Descending at 61° N"):T<29.68?PP_WORD("曙光北部冰原   /   对接筒断裂","Eos northern ice   /   Docking tube severed"):PP_WORD("主信号中断    /    休眠舱生命信号  03","Signal lost    /    03 cryopod life signs");
        CaptionControl();
        if(PPText::MovieCaptions())Txt(LineText,Pad,H-Bar*.5f-11*K,T<3.8?White:Amber,1.04f,W-198*K);
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        Txt(PP_WORD("点此跳过","Tap to skip"),W-129*K,H-Bar*.5f-11*K,Cyan,.96f);
#else
        if(!FParse::Param(FCommandLine::Get(),TEXT("RecordDescent")))
            Txt(PP_WORD("SPACE    跳过","SPACE   Skip"),W-150*K,H-Bar*.5f-11*K,Cyan,.86f);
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
        Txt(First?PP_WORD("01    /    紧急复苏","01    /    EMERGENCY REVIVAL"):PP_WORD("01    /    远端休眠舱   ·   主供电已恢复","01    /    REMOTE PODS   ·   MAIN POWER ONLINE"),A+34*K,Y-160*K,Cyan,.92f);
        Txt(First?PP_WORD("谁先睁开眼睛？","Who wakes first?"):PP_WORD("唤醒一位同伴","Wake a crewmate"),A+34*K,Y-127*K,White,1.69f);
        Txt(First?PP_WORD("应急电池仅够一人苏醒。舰内通讯尚未恢复。","The battery can wake one person. Communications are offline."):PP_WORD("走廊已经塌陷。你们只能通过无线电协作。","The corridor has collapsed. You can only work together by radio."),A+34*K,Y-72*K,Muted);
        for(int I=1;I<=2;I++){
            const int CrewId=First?I:Pilot->Candidate(I);
            const float Left=X+(I==1?-346:9)*K;
            const bool Hover=Region(Left,Y-15*K,337*K,105*K,89+I);
            const bool Sel=Pilot->Pick==I || Hover;
            DrawRect(Sel?FLinearColor(.056f,.23f,.29f,.92f):FLinearColor(.021f,.053f,.083f,.98f),Left,Y-15*K,337*K,105*K);
            DrawRect(Sel?Amber:Cyan,Left,Y-15*K,3*K,105*K);
            Txt(FString::Printf(TEXT("%d   /   %s"),I,CrewId==1?PP_WORD("程序员兼机械师","Programmer / mechanic"):CrewId==2?PP_WORD("地质学家","Geologist"):PP_WORD("驾驶员 · 宇航员","Pilot / astronaut")),Left+15*K,Y+4*K,White,1.07f,309*K);
            Txt(CrewId==1?PP_WORD("检修机器人   ·   液压抢修","Repair rover   ·   Hydraulics"):CrewId==2?PP_WORD("地质探针   ·   岩芯取样","Geo probe   ·   Core samples"):PP_WORD("无人机   ·   高低空测绘","Drone   ·   Aerial mapping"),Left+15*K,Y+45*K,Sel?Amber:Cyan,.92f);
        }
        Txt(First?PP_WORD("点选船员或按 1 / 2 开始","Select a crew member or press 1 / 2 to start"):Pilot->Pick?PP_WORD("长按 F 确认，另一人将继续休眠","Hold F to confirm. The other pod will stay sealed."):PP_WORD("点选船员或按 1 / 2 选择","Select a crewmate or press 1 / 2"),A+34*K,Y+124*K,Amber,.96f);
        if(!First&&Pilot->Pick)HoldButton(X,H*.81f);
        return;
    }
    if(!Pilot->Ready()){
        const float T=Pilot->Intro;
        const float Close=1-FMath::SmoothStep(.7f,3.6f,T)+.55f*FMath::Exp(-FMath::Square((T-3.55f)/.21f));
        DrawRect(FLinearColor::Black,0,0,W,Y*Close);
        DrawRect(FLinearColor::Black,0,H-Y*Close,W,Y*Close);
        DrawRect(Dark,X-281*K,H*.74f,562*K,78*K);
        Txt(PP_WORD("舰载 AI    /    紧急复苏程序","Ship AI    /    Emergency revival"),X-261*K,H*.74f+10*K,Cyan,.9f);
        Txt(T<2?PP_WORD("检测到撞击。正在解除低温保护。","Impact detected. Releasing cryogenic locks."):T<4?PP_WORD("睁开眼睛，慢慢呼吸。你的心率正在恢复。","Open your eyes. Breathe slowly. Your pulse is stabilizing."):PP_WORD("另外两人仍在休眠。请先接通左侧的应急回路。","Two in stasis. Restore the reserve circuit on your left."),X-261*K,H*.74f+39*K,White,1.f,520*K);
        return;
    }
    FString Task,Detail;FVector Goal;
    Pilot->Guide(Task,Goal,Detail);
    const FVector Here=Pilot->ViewPosition()-Ship->GetActorLocation();
    if(!Ship->bOutside)Goal=Ship->Deck(Goal);
    const FVector Dir=Goal-Here;
    const float Angle=Dir.Size2D()<50?0.f:FRotator::NormalizeAxis(Dir.Rotation().Yaw-(Pilot->Rover&&!Pilot->bDrone?Pilot->Rover->GetActorRotation().Yaw:Pilot->GetControlRotation().Yaw));
    const bool Outside=Ship->bOutside;
    const int C=Ship->Companion,M=Ship->Mission;
    const float BoxW=338*K;
    const float Anchor=Pad+12*K;
    for(int i=0;i<48;i++){
        const float L=FMath::RoundToFloat(i*BoxW/48.f),R=FMath::RoundToFloat((i+1)*BoxW/48.f);
        DrawRect(FLinearColor(.003f,.012f,.027f,.67*(1-FMath::SmoothStep(.59f,1.f,i/48.f))),Pad+L,Pad,R-L,102*K);
    }
    Hairline(Pad,Pad,Pad+52*K,Pad,Cyan,Hair*2);
    Hairline(Pad,Pad,Pad,Pad+15*K,Cyan,Hair);
    Txt(M>=7?PP_WORD("02    /    余温","02   /   Residual heat"):M>=4?PP_WORD("02    /    重逢","02   /   Reunion"):M?PP_WORD("01    /    回声","01   /   Echoes"):PP_WORD("01    /    独醒","01   /   Alone"),Anchor,Pad+6*K,Cyan,.78f);
    if(M>=1&&M<=3)Txt(FString::Printf(TEXT("  0%d    /    04"),M==3&&Ship->Trail.Mast?4:M),Anchor+148*K,Pad+6*K,Amber,.76f);
    Txt(Task,Anchor,Pad+28*K,White,1.04f,BoxW-12*K);
    Txt(Detail,Anchor,Pad+54*K,Muted,.82f,BoxW-12*K);
    if(M!=19){
        Txt(FString::Printf(TEXT("%.1f m    %s  %.0f°"),Dir.Size2D()/100.,FMath::Abs(Angle)<12?PP_WORD("前方","Ahead"):Angle>0?PP_WORD("向右","Right"):PP_WORD("向左","Left"),FMath::Abs(Angle)),Anchor,Pad+77*K,Amber,.8f);
        for(int i=-6;i<=6;i++){
            float Ax=Anchor+(193+i*8)*K;
            Hairline(Ax,Pad+88*K,Ax,Pad+(i%3?85:81)*K,Muted,Hair);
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
        const TCHAR* State=Ship->LockedCrew()?Mate->IsWorking?PP_WORD("作业中","Working"):PP_WORD("就位中","Moving"):Mate->Stationed?PP_WORD("T  召回","T  Recall"):PP_WORD("T  留守","T  Wait");
        Txt(FString::Printf(TEXT("%s     %.1f m"),State,Where.Size2D()*.01),W-Pad-191*K,Row+8*K,Mate->Stationed?Amber:Cyan,.878f);
        if(Where.Size2D()>637){
            const float DirAngle=FMath::DegreesToRadians(float(Where.Rotation().Yaw-Pilot->GetControlRotation().Yaw));
            const float TX=X+FMath::Sin(DirAngle)*118*K,TY=Y-FMath::Cos(DirAngle)*89*K;
            Ring(TX,TY,5*K,1,Cyan);
            Hairline(TX-3*K,TY,TX+3*K,TY,Cyan,Hair);
        }
    }
    const bool Saved=GetWorld()->GetTimeSeconds()<Pilot->SaveFlash;
    const TCHAR* Crew= !C?PP_WORD("AI    /    通讯离线","AI   /   Comms offline"):C==3?PP_WORD("03   /   驾驶员","03   /   Pilot"):C==1?PP_WORD("01   /   机械师","01   /   Mechanic"):PP_WORD("02   /   地质学家","02   /   Geologist");
    DrawRect(Dark,W-Pad-164*K,Pad,164*K,33*K);
    Txt(Saved?PP_WORD("已保存","Saved"):!Pilot->OnRadio()?PP_WORD("复苏中","Waking"):Crew,W-Pad-151*K,Pad+7*K,Saved?Amber:Cyan,.84f);
    for(int j=0;j<4;j++)DrawRect(C&&Pilot->OnRadio()?Cyan:Muted,W-Pad-(31-j*6)*K,Pad+(21-j*3)*K,3*K,(4+j*3)*K);
    if(Outside){
        const float Heat=Ship->Trail.Heat;
        const auto TempColor=Heat<28.f?Amber:Cyan;
        const float Right=W-Pad-164*K;
        DrawRect(Dark,Right,Pad+34*K,164*K,99*K);
        Txt(FString::Printf(TEXT("%s    %3.0f%%"),Pilot->Warm()?PP_WORD("回温","Warming"):PP_WORD("储热","Heat"),Heat),Right+13*K,Pad+40*K,TempColor,.85f);
        DrawRect(Line,Right+14*K,Pad+66*K,136*K,3*K);
        DrawRect(TempColor,Right+14*K,Pad+66*K,136*K*Heat*.01,3*K);
        Txt(PP_FORMAT("风速  %02.0f m/s","Wind  %02.0f m/s",6.f+Ship->WindStrength()*23.f),Right+13*K,Pad+74*K,Muted,.79f);
        Txt(PP_FORMAT("M  地图     %d / 4","M  Map     %d / 4",Ship->Trail.Count()),Right+13*K,Pad+101*K,White,.85f);
        if(M==3&&!Ship->Trail.Mast && Dir.Size2D()<1960 && (Pilot->Rover||Pilot->bScanning)){
            const float P=FMath::Min(Pilot->SurveyLock/1.4f,1.f);
            DrawRect(Dark,X-115*K,Y-88*K,230*K,44*K);
            Txt(P>.999?PP_WORD("稳定   /   保持位置","Stable   /   Hold"):P>0?PP_WORD("稳定中","Steadying"):C==3?PP_WORD("高度 15 至 20 米，悬停","Hover at 15–20 m"):PP_WORD("靠近基座后停下","Stop near the base"),X-101*K,Y-82*K,P>.999?Cyan:Amber,.94f);
            DrawRect(Line,X-98*K,Y-55*K,196*K,4*K);DrawRect(Cyan,X-98*K,Y-55*K,196*K*P,4*K);
        }
        FString Status=Female?PP_WORD("Q   地质探针","Q  Probe"):PP_WORD("Q   检修机器人","Q  Rover");
        if(C && Pilot->OnRadio())Status+=C==3?PP_WORD("     E   无人机","     E  Drone"):C==2?PP_WORD("     E   探针","     E  Probe"):PP_WORD("     E   检修机","     E  Rover");
        if(Pilot->bDrone)Status=PP_FORMAT("航高 %.1f m    /    空格升   C 降   E 返航","ALT %.1f m   /   Space up   C down   E return",(Here.Z-Ship->Height(Here.X,Here.Y))/100.);
        else if(Pilot->Rover)Status=PP_FORMAT("R-01   /   %.1f / %.0f m     %s 收回","R-01   /   %.1f / %.0f m    %s recall",FVector::Dist2D(Pilot->ViewPosition(),Pilot->GetActorLocation())/100.,Pilot->Reach()/100.f,C==1?TEXT("E"):TEXT("Q"));
        else if(Pilot->bScanning)Status=M==1&&C==2?PP_WORD("探针   /   定位盐冰剖面","Probe   /   Brine ice profile"):M==2&&C==2?PP_WORD("探针   /   寻找致密岩层","Probe   /   Locating dense rock"):Ship->Rift(Here.X,Here.Y)<160?PP_WORD("探针   /   冰裂沟边缘松动","Probe   /   Unstable crevasse edge"):PP_WORD("探针   /   扫描金属与水冰","Probe   /   Metal and water ice");
        if(Pilot->bScanning && Ship->bSurveyed && Ship->Trail.Carrier<3 && !C){
            Status=Ship->Trail.Carrier==0?PP_WORD("探针  /  靠近左侧冰楔测量回波","Scan the left ice wedge up close"):
                Ship->Trail.Carrier==1?PP_WORD("左  3.2 cm  /  继续测右侧冰楔","Left  3.2 cm   /   Scan the right"):PP_WORD("左  3.2 cm     右  8.7 cm    /    选择薄层","L  3.2 cm   R  8.7 cm   /   Pick thinner ice");
        }
        if(Pilot->bScanning && C==2 && (M==1||M==2)){
            const double Signal=FMath::Clamp(1.-Dir.Size2D()/3600.,0.,1.);
            Status=Dir.Size2D()<276 ? (M==1?PP_WORD("盐冰   /   高孔隙率   ·   禁止锚固","Saline ice   /   Too porous to anchor"):PP_WORD("玄武岩   /   低孔隙率   ·   可锚固","Basalt   /   Safe to anchor")):
                PP_FORMAT("探针   /   反射信号  %.0f%%   ·   E 收回","Probe   /   Echo  %.0f%%   ·   E recall",Signal*100.);
        }
        if(!C&&!Pilot->Rover&&!Pilot->bScanning)Status+=PP_WORD("       Shift   加速","       Shift  Run");
        if(Here.Size2D()>34900)Status=PP_WORD("接近系留极限，请立即折返","Tether limit near. Turn back now.");
        DrawRect(Ink,W-Pad-394*K,H-68*K,394*K,40*K);
        Txt(Status,W-Pad-380*K,H-59*K,White,.87f,368*K);
    }
    if(Pilot->Rover&&!Pilot->bDrone){
        DrawRect(Dark,Pad,H-68*K,346*K,40*K);
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        Txt(PP_WORD("摇杆纵向行驶，横向转弯，右侧环视","Stick to drive and steer. Drag right to look."),Pad+11*K,H-58*K,White,.82f,322*K);
#else
        Txt(PP_WORD("W S  前进与倒车     A D  转弯     鼠标  环视","W S  Drive    A D  Steer    Mouse  Look"),Pad+11*K,H-58*K,White,.82f,322*K);
#endif
    }
    if(!Outside && (Pilot->Rover||Pilot->CanService())){
        DrawRect(Ink,W-Pad-309*K,H-68*K,309*K,40*K);
        Txt(Pilot->Rover?PP_WORD("Q    断开检修机     /     返回本人","Q    Recall rover   /   Helmet view"):PP_WORD("Q    连接 05 号舱内检修机","Q    Link to rover in bay 05"),W-Pad-293*K,H-59*K,White,.93f);
    }
    if(Action){
        const TCHAR* Labels[]={TEXT(""),PP_WORD("检查配电台","Check panel"),PP_WORD("操作调压阀","Adjust valve"),PP_WORD("试开隔离板","Try door"),PP_WORD("取回记录器","Get recorder"),PP_WORD("装入主电芯","Fit main cell"),PP_WORD("确认苏醒","Wake crew"),PP_WORD("解析记录器","Decode log"),PP_WORD("完成勘察","End survey"),PP_WORD("提交方案","Submit plan"),PP_WORD("修复联锁","Repair lock"),PP_WORD("启动绞盘","Start winch"),PP_WORD("与同伴交谈","Talk to crew"),TEXT(""),PP_WORD("打开旁通阀","Open bypass"),PP_WORD("释放破冰栓","Break ice"),PP_WORD("穿戴背包","Equip pack"),PP_WORD("校准天线","Tune relay"),PP_WORD("隔离电芯","Isolate cell"),PP_WORD("分配供能","Route power"),PP_WORD("锁定支点","Lock anchor"),PP_WORD("回收零件","Salvage"),PP_WORD("读取留言","Read log"),PP_WORD("连接旁路","Fit bypass"),PP_WORD("启动热喷嘴","Heat nozzle"),PP_WORD("复位联轴器","Reset coupling"),PP_WORD("启动飞轮","Spin flywheel"),PP_WORD("接通主供电","Main power"),
        PP_WORD("诊断休眠舱","Check pod"),PP_WORD("交接稳压阀","Hand off valve"),PP_WORD("同步脉冲","Sync pulse"),PP_WORD("取伴热管","Get heat trace"),PP_WORD("交接上游阀","Hand off inlet"),PP_WORD("开启下游阀","Open outlet"),
        PP_WORD("开始协作","Work together"),PP_WORD("解锁钻头","Free drill"),PP_WORD("提起换热芯","Lift core"),PP_WORD("安装换热芯","Fit core"),PP_WORD("分配余热","Route spare heat"),PP_WORD("交谈","Talk"),PP_WORD("拉开维修抽屉","Open drawer"),PP_WORD("驱动应急绞盘","Crank winch"),PP_WORD("测左侧冰楔","Scan left"),PP_WORD("测右侧冰楔","Scan right"),PP_WORD("施加短脉冲","Pulse"),PP_WORD("取下保温箱","Get case")};
        const TCHAR* Verb=Action==8?(C==3?PP_WORD("拍摄断面","Photograph"):C==2?PP_WORD("提取样本","Take sample"):PP_WORD("抢修节点","Repair node")):Action<UE_ARRAY_COUNT(Labels)?Labels[Action]:PP_WORD("交互","Interact");
        DrawRect(Dark,X-81*K,Y+25*K,162*K,39*K);
        HoldButton(X-58*K,Y+44*K);
        Txt(Verb,X-29*K,Y+34*K,White,.89f,106*K);
    }else{
        DrawRect(White,X-Hair,Y-Hair,Hair*2,Hair*2);
        for(int Sign:{-1,1})Hairline(X+Sign*5*K,Y,X+Sign*8*K,Y,White,Hair);
    }
    if(Ship->MessageUntil>GetWorld()->GetTimeSeconds()){
        DrawRect(Ink,X-437*K,H-147*K,874*K,43*K);DrawRect(Amber,X-437*K,H-147*K,2*K,43*K);
        Txt(Ship->Message,X-420*K,H-136*K,White,.88f,841*K);
    }
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    Ring(W*.16f,H*.78f,47*K,0,Cyan);
    Txt(PP_WORD("移动","Move"),W*.16f-17*K,H*.78f-10*K,White,.86f);
    HoldButton(W*.88f,H*.8f);
    Txt(PP_WORD("菜单","Menu"),W*.924f,H*.122f,Amber);
    if(Outside||Pilot->CanService()||Pilot->Rover){
        Txt(TEXT("Q"),W*.903f,H*.55f,Cyan,1.3f);
        if(C)Txt(TEXT("E"),W*.77f,H*.55f,Cyan,1.3f);
        if(Pilot->bDrone){Txt(PP_WORD("升","Up"),W*.63f,H*.69f,Cyan,1.2f);Txt(PP_WORD("降","Down"),W*.63f,H*.83f,Cyan,1.2f);}
    }
#else
    if(!Outside && !Ship->bAirlock){DrawRect(Dark,Pad,H-57*K,345*K,31*K);
    Txt(PP_WORD("WASD   移动      F   长按      Tab   界面      Esc   菜单","WASD  Move    Hold F    Tab  HUD    Esc  Menu"),Pad+10*K,H-52*K,White,.76f);}
#endif
}
