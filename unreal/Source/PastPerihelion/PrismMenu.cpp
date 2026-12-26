// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MediaTexture.h"
namespace P7Draw {
void Frame::menu(){
    rect(0,0,W,D,Black);img(TEXT("Home"),0,0,W,D,1,true);
    fade(0,0,W*.584f,D,A(Black,.83f),true);
    fade(0,D-193,W,193,A(Navy,.761f),false,true);
    const float x=W*.064f, t=Ease((Time-.08f)*1.231f);
    logo(x+19,58,21,Jade);
    track(TEXT("ASTERIA"),x+63,38,16,5.2f,White,Strong);
    label(TEXT("07    /    MISSION CONTROL"),x+63,66,12.2f,Mute,315,Mono);
    button(W-300,39,114,38,PP_WORD("制作人员","Credits"),U::PickPage,U::Credits,White);
    button(W-174,39,102,38,En?TEXT("中文"):TEXT("ENGLISH"),U::ToggleLocale,0,White);
    float top=Y-273;
    line(x,top+11,x+56*t,top+11,Jade,2.48f);
    label(En?TEXT("PROJECT   /   PRISM"):TEXT("棱 镜    /    主 控 系 统"),x+74,top,14.7f,Jade,391,Strong);
    float tx=x-28*(1-t);
    if(!En){
        track(TEXT("近日点之后"),tx-4,top+28,73,13,A(Ivory,t),Title);
        track(TEXT("PAST  PERIHELION"),x+1,top+151,14.5f,7.16f,A(Mute,t),Strong);
    }else{
        track(TEXT("PAST"),tx,top+28,39,7,A(Ivory,t),Title);
        track(TEXT("PERIHELION"),tx-1,top+77,56,4.6f,A(Ivory,t),Title);
        track(TEXT("近日点之后"),x,top+173,14,9,A(Mute,t),Book);
    }
    const float y=top+236.f;
    const bool has=Q.Occupied[0];
    auto link=[&](int i,FString title,FString desc,int op,int arg,bool focus){
        float rise=Ease((Time-.18f-.062f*i)*2.51f);
        float x0=x-21.f*(1-rise),y0=y+72.f*i;
        bool over=hit(x0-11,y0-4,377,65,op,arg,0,focus);
        float a=over?Ease(Q.HoverAge*6.f):0;
        C tint=focus?Jade:Ivory;
        if(focus||over){
            fade(x0-9,y0-5,361,64,A(tint,(.086f+.073f*a)*rise),true);
            rect(x0-11,y0-4,2.61f,62,A(tint,rise));
        }
        if(over)line(x0+3,y0+59,x0+58+224*a,y0+59,A(tint,.682f),1.51f);
        label(Digits(i+1),x0+9,y0+7,13,A(tint,.66f*rise),37,Mono);
        float off=x0+47+9*a;
        label(title,off,y0-3,23,A(over||focus?tint:White,rise),273,Strong);
        label(desc,off,y0+32,13,A(Mute,rise),333,Book);
        if(over||focus){
            float fx=x0+295.f+a*13.f;
            line(fx,y0+14,fx+7,y0+21,A(tint,rise),1.6f);
            line(fx+7,y0+21,fx,y0+28,A(tint,rise),1.6f);
        }
    };
    int i=0;
    if(has){link(0,PP_WORD("继续指挥","Continue"),Q.Files[0],U::ContinueSlot,0,true);++i;}
    link(i++,PP_WORD("新的远航","New voyage"),PP_WORD("从地球同步轨道开始","Begin in Earth orbit"),U::NewStory,0,!has);
    link(i++,PP_WORD("冰原开局","Cold start"),PP_WORD("跳至坠毁后的主控自检","Go straight to the crash site"),U::Landing,0,false);
    link(i++,PP_WORD("头盔记录","Helmet archive"),PP_WORD("0.0.6   /   船员第一人称体验","0.0.6   /   Crew perspective"),U::Archive,0,false);
    const float by=D-116;
    for(int j=0;j<4;++j){
        const int actions[]={U::Load,U::Settings,U::Help,U::Exit};
        auto caption=j==0?PP_WORD("读取记录","Load"):j==1?PP_WORD("设置","Settings"):j==2?PP_WORD("指引","Guide"):PP_WORD("退出","Exit");
        float xx=x-12+117*j;
        bool hot=hit(xx,by,105,48,U::PickPage,actions[j]);
        line(xx+4,by,xx+99,by,hot?Jade:Border,hot?2.51f:1);
        mid(caption,xx+51,by+(hot?11:15),17,hot?Jade:White,98,Strong);
    }
    const float fx=W*.723f,fy=D*.399f;
    // Fine altitude compass over the actual hand-lit orbital render.
    if(W/D<2.24f&&W/D>1.54f){
        const float r=FMath::Max(W*.213f,D*.376f);
        for(int j=0;j<2;++j)arc(fx,fy,r+4*j,72.f+1.03f*j,157.f-8.f*j,A(White,j?.126f:.26f),1.1f,65);
        for(int j=0;j<40;++j){
            float a=FMath::DegreesToRadians(76.f+j*1.913f);
            V v(FMath::Sin(a),-FMath::Cos(a));
            float b=r+9.f,e=r+(j%5?14.f:21.f);
            line(fx+v.X*b,fy+v.Y*b,fx+v.X*e,fy+v.Y*e,A(White,j%5?.32f:.497f));
        }
        float theta=FMath::DegreesToRadians(82.f+FMath::Fmod(Time*1.44f,65.f));
        diamond(fx+r*FMath::Sin(theta),fy-r*FMath::Cos(theta),4.6f,Jade,1.43f);
    }
    end(TEXT("SOL     /     III        ·        35 786 KM"),W-74,D-108,14,Mute,390,Mono);
    end(En?TEXT("EARTH    /    KEPLER YARD"):TEXT("地球同步轨道     /     开普勒船坞"),W-74,D-77,18,Ivory,361,Book);
    line(x-7,D-51,W-71,D-51,Border);
    label(TEXT("PP    /    0.0.7     +     PRISM"),x-4,D-38,13,A(White,.72f),322,Mono);
    end(PP_WORD("公开测试版","Public playtest"),W-72,D-41,14,Mute,411);
}
void Frame::movie(){
    rect(0,0,W,D,C::Black);
    int n=P::ReelOf(J.PhaseId);
    if(n<0)return;
    if(Q.Reading){transcript(n);return;}
    float w=FMath::Min(W,D*3840.f/1608.f),h=w*1608.f/3840.f;
    const float y=Y-h*.5f;
    if(Q.Picture&&Q.FrameLive)H.DrawTexture(Q.Picture,K*(X-w*.5f),K*y,K*w,K*h,0,0,1,1,C::White,BLEND_Opaque);
    else if(!Q.MediaBad){
        logo(X,Y-41,23,Jade);arc(X,Y-41,47,Time*180,Time*180+110,A(Jade,.661f),1.21f);
        mid(PP_WORD("读取航行记录","Reading flight log"),X,Y+29,17,Mute,420);
    }
    if(Q.MediaBad){
        mid(PP_WORD("这段记录无法播放","This segment is unavailable"),X,Y-81,29,White,724,Title);
        mid(PP_WORD("可以改读这段文字记录，或重试高清版。","Read the transcript or retry the HD stream."),X,Y-21,17,Mute,788);
        button(X-366,Y+55,226,51,PP_WORD("重试高清版","Retry HD"),U::RetryClip);
        button(X-124,Y+55,258,51,PP_WORD("阅读记录","Read log"),U::ReadLog,0,Jade,true,0,true);
        button(X+150,Y+55,216,51,PP_WORD("跳过本段","Skip reel"),U::SkipClip,0,Mute,false,.62f);
        return;
    }
    const float m=Q.MediaTime;
    FString tag;
    const TCHAR* text=N::Cue(n,m,tag);
    if(text[0]){
        float by=FMath::Min(D-55,y+h+19.f);
        if(by<y+h)fade(0,by-64,W,D-by+64,A(Black,.879f),false,true);
        mid(text,X,by,23.1f,Ivory,W-316,Book,true);
        label(tag,X-w*.5f+44,FMath::Max(12.f,y-36),14.7f,Mute,492,Mono,0,true);
    }
    if(!Q.Page){
        float t=Sat(1.f-(Tm-2.7f)/1.24f);
        if(Q.Pointer.Y<89*K||Q.Pointer.Y>(D-93)*K||Q.HoldTime>0)t=1;
        if(t>0){
            end(Q.LowBitrate?TEXT("HD   /   60p"):TEXT("4K   /   60p"),W-181,18,14,A(Mute,t),144,Mono);
            if(t>.29f)button(W-154,9,132,39,PP_WORD("跳过","Skip"),U::SkipClip,0,White,false,.62f,true);
        }else{
            hit(W-154,9,132,44,U::SkipClip,0,.62f,true);
            if(Q.HoldTime>.01f)arc(W-74,36,15,0,360*Sat(Q.HoldTime/.62f),Jade,2.f);
        }
        if(Tm<2.9f)end(Q.Handheld?PP_WORD("长按跳过本段","Hold Skip to advance"):PP_WORD("空格跳过本段","Space skips this clip"),W-38,D-33,13,A(Mute,Sat(2.9f-Tm)),231);
    }
    if(Q.FrameLive){
        float v=FMath::Max(Sat(1-m*2.7f),Sat((m-P::ClipDuration[n]+.39f)*2.7f));
        rect(X-w*.5f,y,w,h,A(C::Black,v));
    }
}
void Frame::sheets(){
    if(Q.Page!=U::Editorial&&Q.Page!=U::SwitchRoom){
        rect(0,0,W,D,A(Black,In*(Q.Page==U::Router?.34f:.617f)));
        fade(0,0,W,134,A(Black,.59f*In));
    }
    Modal=true;
    switch(Q.Page){
        case U::Credits:credits();break;
        case U::Pause:pause();break;
        case U::Options:districts();break;
        case U::Settings:settings();break;
        case U::Save:case U::Load:files();break;
        case U::Help:guide();break;
        case U::Crisis:events();break;
        case U::Crew:crew();break;
        case U::Bill:law();break;
        case U::Machine:case U::Entries:case U::Inventory:command();break;
        case U::ChooseLina:case U::Talk:companion();break;
        case U::Router:facet();break;
        case U::Editorial:meeting();break;
        case U::SwitchRoom:reserve();break;
        case U::ForecastPanel:outlook();break;
        case U::Ending:case U::EndConfirm:win();break;
        default:confirm();break;
    }
}
void Frame::pause(){
    float x=X-231,y=Y-311+21*(1-In);
    panel(x,y,462,622);
    heading(x+31,y+27,400,PP_WORD("暂停指挥","Paused"),TEXT("07    /    HOLD"));
    int32 ops[]={U::Resume,U::PickPage,U::PickPage,U::PickPage,U::PickPage,U::Home,U::Quit};
    int32 args[]={0,U::Save,U::Load,U::Settings,U::Help,0,0};
    const TCHAR* texts[]={PP_WORD("继续","Resume"),PP_WORD("保存记录","Save"),PP_WORD("读取记录","Load"),
        PP_WORD("画质、声音与语言","Video, sound and language"),PP_WORD("操作指引","Controls"),
        PP_WORD("返回主菜单","Main menu"),PP_WORD("退出游戏","Quit to desktop")};
    for(int i=0;i<7;++i)button(x+31,y+135+i*62,400,49,texts[i],i==1&&S.Finish?0:ops[i],args[i],i==6?Amber:Jade,i==0,0,i==0);
    mid(PP_WORD("模拟时钟与航行记录均已暂停","Simulation and media paused"),X,y+579,15,Mute,417);
}
void Frame::settings(){
    float x=X-432,y=Y-339+21*(1-In);
    panel(x,y,864,678);
    x+=38;
    heading(x,y+29,788,PP_WORD("系统设置","System settings"),TEXT("DISPLAY    /    AUDIO    /    INPUT"));
    for(int i=0;i<9;i++){
        float row=y+124+54.f*i;
        const TCHAR* texts[]={PP_WORD("界面与字幕","Language"),PP_WORD("画质预设","Quality preset"),PP_WORD("帧率上限","Frame limit"),
            PP_WORD("总音量","Master level"),PP_WORD("游戏配乐","Score level"),PP_WORD("危险时暂停","Pause on hazards"),
            PP_WORD("辅助驾驶","Flight assist"),PP_WORD("开局指引","First-run guide"),PP_WORD("航行记录","Flight log")};
        label(texts[i],x,row+8,17,White,235,Strong);
        if(i==0)button(x+266,row,522,42,En?TEXT("English      /      切换至简体中文"):TEXT("简体中文     /     Switch to English"),U::ToggleLocale);
        if(i==1||i==2){
            int32 rates[]={30,60,120,0};
            for(int j=0;j<4;j++){
                const TCHAR* tier[]={PP_WORD("低","Low"),PP_WORD("中","Medium"),PP_WORD("高","High"),PP_WORD("极高","Epic")};
                FString text=i==1?FString(tier[j]):j<3?Int(rates[j]):FString(PP_WORD("不限","Free"));
                button(x+266+132.f*j,row,126,42,text,i==1?U::SetPreset:U::SetFrames,i==1?j:rates[j],Jade,i==1?Q.Quality==j:Q.FrameLimit==rates[j]);
            }
        }else if(i==3||i==4){
            int32 amount=i==3?Q.VolumeLevel:Q.MusicLevel;
            button(x+266,row,57,42,TEXT("−"),U::SetAudio,-1,White,false,0,false,i-3);
            bar(x+347,row+18,274,8,.1f*amount,Jade,true);
            end(Int(amount*10)+TEXT("%"),x+710,row+9,17,Jade,78,Mono);
            button(x+731,row,57,42,TEXT("+"),U::SetAudio,1,White,false,0,false,i-3);
        }else if(i==8){
#if PLATFORM_WINDOWS
            for(int j=0;j<3;++j){
                const TCHAR* name=j==0?PP_WORD("自动","Auto"):j==1?TEXT("HD"):PP_WORD("文字记录","Text only");
                button(x+266+176*j,row,170,42,name,U::VideoMode,j,Jade,Q.MoviePlan==j);
            }
#else
            button(x+266,row,258,42,PP_WORD("高清影片","HD movie"),U::VideoMode,0,Jade,Q.MoviePlan!=2);
            button(x+530,row,258,42,PP_WORD("文字记录","Text only"),U::VideoMode,2,Jade,Q.MoviePlan==2);
#endif
        }else if(i>4){
            bool checked=i==5?Q.bPauseOnNotice:i==6?Q.TapAssist:Q.HelpOnStart;
            const TCHAR* desc=i==5?PP_WORD("寒潮与新故障","Fronts and outages"):i==6?PP_WORD("自动对准并点火","Auto-trim and burn"):PP_WORD("复苏后显示","Show after revival");
            label(desc,x+274,row+9,16,Mute,321);
            button(x+603,row,185,42,checked?PP_WORD("开启","Enabled"):PP_WORD("关闭","Disabled"),i==5?U::ToggleAuto:i==6?U::FlightAid:U::Briefing,0,Jade,checked);
        }
    }
    label(PP_WORD("影片含闪光和撞击声。选择文字记录可自行翻页，保留驾驶操作。","Movies contain flashes and impacts. Read at your own pace in text mode. Flight controls stay active."),x,y+612,15,White,785);
    label(Q.Handheld?PP_WORD("播放方式从下一次读取记录起生效。轻触语言名称切换。","Mode applies when a reel opens. Tap the language to switch."):PP_WORD("播放方式从下一次读取记录起生效。按 L 切换语言。","Mode applies when a reel opens. L changes language."),x,y+638,14,Mute,785);
}
void Frame::files(){
    bool save=Q.Page==U::Save;
    float x=X-408,y=Y-311+21*(1-In);
    panel(x,y,816,622);x+=38;
    heading(x,y+26,740,save?PP_WORD("写入记录","Save voyage"):PP_WORD("读取记录","Load voyage"),TEXT("PRISM    /    007"));
    for(int i=0;i<4;++i){
        float row=y+131+105.f*i;
        rect(x,row,740,92,A(White,.047f));
        label(i?Digits(i):TEXT(" A"),x+17,row+22,28,i?White:Jade,77,Title);
        label(i?PP_WORD("手动存档","Manual record"):PP_WORD("自动存档","Autosave"),x+92,row+13,18,White,311,Strong);
        label(Q.Files[i],x+92,row+51,15,Mute,417);
        if(i||!save)button(x+536,row+23,185,46,save?PP_WORD("写入","Save"):PP_WORD("进入","Load"),
            save?U::PickSave:Q.Occupied[i]?U::PickLoad:0,i,Jade,save&&i==1,!save&&Q.Campaign()?.59f:0);
    }
    label(PP_WORD("棱镜空间的进度按已重连的通道保存。旧存档请从头盔记录进入。","Completed links are saved. Open Helmet archive for older records."),x,y+566,15,Mute,739);
}
void Frame::confirm(){
    float x=X-343,y=Y-164+19*(1-In);
    panel(x,y,686,328,Amber);x+=35;
    const bool fresh=Q.Page==U::Fresh,home=Q.Page==U::Retire,save=Q.Page==U::Overwrite;
    heading(x,y+26,616,save?PP_WORD("覆盖这条记录？","Replace this record?"):fresh?PP_WORD("开始新的航次？","Start a new voyage?"):
        home?PP_WORD("返回主菜单？","Return to the menu?"):PP_WORD("退出游戏？","Close the game?"),TEXT("CONFIRM    /    07"),Amber);
    FString explain=save?Q.Files[Q.Slot]:fresh?PP_WORD("新的自动存档将取代上一次自动存档。三个手动槽位不受影响。","This replaces your autosave. Your three manual slots are preserved."):
        Q.Campaign()&&!S.Finish?PP_WORD("当前进度会写入自动存档。","Your current progress will be saved."):PP_WORD("已有记录将保留。","Your saved records are preserved.");
    wrap(explain,x,y+132,611,19,White);
    button(x,y+241,195,51,PP_WORD("取消","Cancel"),U::Close);
    button(x+211,y+241,405,51,PP_WORD("按住确认","Hold to confirm"),save?U::ConfirmSave:fresh?U::AcceptFresh:home?U::AcceptRetire:U::ConfirmExit,0,Amber,true,.731f,true);
}
} // namespace P7Draw
