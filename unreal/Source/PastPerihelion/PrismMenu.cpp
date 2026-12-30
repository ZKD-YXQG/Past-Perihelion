// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MediaTexture.h"
namespace P7Draw {
void Frame::menu(){
    // Keep the whole hull in the frame. A centre crop cut off the bow on
    // tablets and placed the horizon directly behind the library links.
    rect(0,0,W,D,Black);
    const float imageWidth=FMath::Min(W,D*1.89f);
    const float imageHeight=imageWidth*9.f/16.f;
    const float edge=W-imageWidth,topMargin=Y-.5f*imageHeight;
    img(TEXT("Home"),edge,topMargin,imageWidth,imageHeight,1,false);
    if(edge>1.f)fade(edge,0,264,D,Black,true);
    if(topMargin>1.f){
        fade(0,topMargin,W,73,Black);
        fade(0,D-topMargin-86,W,86,Black,false,true);
    }
    fade(.48f*W,0,W*.52f,139,A(Black,.88f));
    fade(0,0,W*.508f,D,A(C(.007f,.022f,.024f),.965f),true);
    fade(0,D-245,W,245,A(Navy,.89f),false,true);
    grain(0,0,W,D,.024f);
    const float x=W*.064f,t=Ease(Time*2.53f);
    // A title leaf with a ruled binding. Leave the orbital photograph
    // uninterrupted to the right of the spine, including on wide displays.
    const float binding=x-52;
    line(binding,40,binding,D-53,A(Gold,.22f));
    for(float yy:{58.f,Y,D-83})diamond(binding,yy,4,A(Gold,.76f));
    line(binding+4,58,x-21,58,A(Gold,.43f));
    logo(x+19,58,24,Gold);
    // ASTERIA 07 is a hull number. Only the footer carries the build number.
    track(TEXT("ASTERIA"),x+63,38,16,5.2f,White,Strong);
    label(TEXT("07    /    MISSION CONTROL"),x+63,66,12.2f,Mute,315,Mono);
    const TCHAR* library[]={PP_WORD("系统剖视","Ship systems"),PP_WORD("舰体图册","Deck plans"),PP_WORD("制作人员","Credits"),En?TEXT("中文"):TEXT("EN")};
    const int pages[]={U::Works,U::DeckRegister,U::Credits,0};
    const float widths[]={162.f,147.f,128.f,83.f};
    float anchor=W-54;
    for(int j=3;j>=0;--j){
        const float width=widths[j],center=anchor-width*.5f;
        const bool hover=hit(anchor-width,29,width,51,j==3?U::ToggleLocale:U::PickPage,pages[j]);
        mid(library[j],center,43,16,hover?Gold:White,width-14,Book,true);
        if(hover){
            const float reach=Ease(Q.HoverAge/.175f)*width*.29f;
            line(center-reach,74,center+reach,74,Gold,1.3f);
        }
        anchor-=width;
        if(j>0)line(anchor,47,anchor,61,A(Ivory,.25f));
    }
    const float top=Y-273;
    line(x,top+11,x+56*t,top+11,Gold,1.5f);
    diamond(x+60,top+11,3.5f,Gold);
    label(En?TEXT("PROJECT   /   PRISM"):TEXT("棱 镜    /    主 控 系 统"),x+76,top,14.7f,Gold,391,Strong);
    float tx=x-28*(1-t);
    if(!En){
        track(TEXT("近日点之后"),tx-4,top+28,73,13,A(Ivory,t),Title);
        track(TEXT("PAST  PERIHELION"),x+1,top+149,15,7.6f,A(Jade,t),Title);
    }else{
        track(TEXT("PAST"),tx,top+28,39,7,A(Ivory,t),Title);
        track(TEXT("PERIHELION"),tx-1,top+77,56,4.6f,A(Ivory,t),Title);
        track(TEXT("近日点之后"),x,top+169,15,9,A(Jade,t),Title);
    }
    const float y=top+236.f;
    line(x-8,y-21,x+407,y-21,A(Ivory,.29f));
    line(x-8,y-25,x+48,y-25,A(Gold,.52f));
    diamond(x+413,y-21,3.5f,Gold);
    const bool has=Q.Occupied[0];
    auto link=[&](int i,FString title,FString desc,int op,int arg,bool focus){
        const float rise=Ease((Time-.028f*i)*3.73f);
        const float x0=x-16.f*(1-rise),y0=y+68.f*i;
        if(op==U::ContinueSlot||op==U::QuickMeridian){
            while(desc.Contains(TEXT("  ")))desc.ReplaceInline(TEXT("  "),TEXT(" "));
        }
        const bool restart=op==U::QuickMeridian&&Q.Occupied[4];
        const bool over=hit(x0-11,y0-4,op==U::ContinueSlot?425.f:restart?345.f:377.f,65,op,arg,0,focus);
        const float a=over?Ease(Q.HoverAge*5.9f):0;
        const C tint=A(over||focus?Gold:Mute,rise);
        const float off=x0+54+6*a;
        const float base=y0+27;
        if(focus||over){
            fade(x0-9,y0-4,restart?335:420,64,A(tint,.114f+.096f*a),true);
            line(x0-8,y0-4,x0+32+110*a,y0-4,A(tint,.71f));
            line(x0-8,y0+60,x0+32+110*a,y0+60,A(tint,.71f));
            diamond(x0-9,base,4.5f,tint,1.42f);
        }
        const float sx=x0+19;
        if(op==U::NewStory){
            icon(11,sx,base,12.5f,tint);arc(sx,base,16,137,223,tint);
        }else if(op==U::ContinueSlot){
            arc(sx,base,12,36,316,tint,1.54f);
            line(sx,base,sx,base-7,tint,1.6f);line(sx,base,sx+5,base+3,tint,1.6f);
        }else if(op==U::QuickMeridian){
            circle(sx,base,12,tint);
            arc(sx,base,16,42.f+21.f*Time,167.f+21.f*Time,tint,1.54f);
            line(sx-12,base+4,sx+12,base-4,tint);
            diamond(sx+9,base-3,3.33f,tint);
        }else if(op==U::Landing){
            for(int j=0;j<3;++j){
                const float q=FMath::DegreesToRadians(60.f*j);
                V d(FMath::Sin(q),FMath::Cos(q));
                Pen.Line(V(sx,base)-d*13,V(sx,base)+d*13,tint,1.45f);
            }
            circle(sx,base,8,tint);
        }else{
            // Open visor, pressure seal, collar.
            arc(sx,base-1,11,212,505,tint,1.52f);
            line(sx-7,base+10,sx+7,base+10,tint,1.7f);
            line(sx-6,base-4,sx+10,base-4,tint,1.37f);
            line(sx-6,base+3,sx+10,base+3,tint,1.37f);
            arc(sx-6,base-.5f,3.5f,180,360,tint,1.37f);
        }
        line(x0+41,y0+9,x0+41,y0+45,A(tint,.49f));
        label(title,off,y0-3,23,A(over||focus?Ivory:White,rise),245,Title);
        label(desc,off,y0+32,13,A(over||focus?White:Mute,rise),op==U::ContinueSlot?352.f:restart?265.f:307.f,Book);
        if(restart){
            const bool hot=hit(x0+340,y0-1,84,59,U::QuickMeridian,1);
            const C accent=A(hot?Gold:Mute,rise);
            line(x0+340,y0+9,x0+340,y0+47,A(accent,.43f));
            mid(PP_WORD("重开","Restart"),x0+384,y0+16,15,accent,79,Strong);
            return;
        }
        const float index=x0+343;
        if(over||focus){
            const float fx=index-23+10*a;
            line(fx-35,y0+14,fx,y0+14,A(tint,.79f));
            diamond(fx,y0+14,3,tint,1.35f);
        }
        end(Digits(i+1),index+11,y0+4,14,A(tint,.89f),35,Title);
    };
    int i=0;
    if(has){link(0,PP_WORD("继续远航","Resume voyage"),Q.Files[0],U::ContinueSlot,0,true);++i;}
    link(i++,PP_WORD("新的远航","New voyage"),PP_WORD("从地球同步轨道开始","Begin in Earth orbit"),U::NewStory,0,!has);
    link(i++,PP_WORD("冰原开局","Cold start"),PP_WORD("跳至坠毁后的主控自检","Go straight to the crash site"),U::Landing,0,false);
    link(i++,Q.Occupied[4]?PP_WORD("继续子午线","Resume Meridian"):PP_WORD("子午线","Meridian"),
        Q.Occupied[4]?Q.Files[4].LeftChop(27).TrimEnd():FString(PP_WORD("独立开局   /   前哨来电","New chapter   /   Incoming hail")),U::QuickMeridian,0,false);
    link(i++,PP_WORD("头盔记录","Helmet archive"),PP_WORD("0.0.6   /   船员第一人称体验","0.0.6   /   Crew perspective"),U::Archive,0,false);
    const float by=D-99;
    for(int j=0;j<4;++j){
        const int actions[]={U::Load,U::Settings,U::Help,U::Exit};
        auto caption=j==0?PP_WORD("读取记录","Load"):j==1?PP_WORD("设置","Settings"):j==2?PP_WORD("指引","Guide"):PP_WORD("退出","Exit");
        float xx=x-12+117*j;
        bool hot=hit(xx,by,105,48,U::PickPage,actions[j]);
        line(xx+4,by,xx+99,by,hot?Gold:A(Ivory,.38f),hot?1.81f:1);
        diamond(xx+51,by,hot?4.5f:2.5f,hot?Gold:Mute);
        mid(caption,xx+51,by+(hot?11:15),17,hot?Gold:Ivory,98,Strong);
    }
    const float fx=edge+imageWidth*.717f,fy=Y-imageWidth*(.093f*9.f/16.f);
    // Fine altitude compass over the actual hand-lit orbital render.
    if(W/D<2.24f&&W/D>1.54f){
        const float r=imageWidth*.215f;
        for(int j=0;j<2;++j)arc(fx,fy,r+4*j,72.f+1.03f*j,157.f-8.f*j,A(Ivory,j?.24f:.44f),1.1f,65);
        for(int j=0;j<40;++j){
            float a=FMath::DegreesToRadians(76.f+j*1.913f);
            V v(FMath::Sin(a),-FMath::Cos(a));
            float b=r+9.f,e=r+(j%5?14.f:21.f);
            line(fx+v.X*b,fy+v.Y*b,fx+v.X*e,fy+v.Y*e,A(Ivory,j%5?.42f:.72f));
        }
        // Drift back along the scale without a visible position reset.
        float theta=FMath::DegreesToRadians(114.5f-32.5f*FMath::Cos(Time*.066f));
        const V mark=V(fx,fy)+V(FMath::Sin(theta),-FMath::Cos(theta))*r;
        diamond(mark.X,mark.Y,5.6f,Gold,1.51f);
        circle(mark.X,mark.Y,10.2f,A(Gold,.73f));
        if(fy>r+13)arc(fx,fy,r,307,348,A(Ivory,.29f));
        for(int j=0;fy>r+13&&j<=12;j++){
            const float a=FMath::DegreesToRadians(308.f+j*3.1f);
            const V d(FMath::Sin(a),-FMath::Cos(a));
            Pen.Line(V(fx,fy)+d*(r+4),V(fx,fy)+d*(r+(j%3?9:14)),A(Gold,j%3?.44f:.83f),1.15f);
        }
    }
    logo(W-485,D-88,14,A(Gold,.83f));
    end(TEXT("SOL   /   III     ·     35 786 KM"),W-74,D-108,14,Mute,390,Mono);
    end(En?TEXT("EARTH    /    KEPLER YARD"):TEXT("地球同步轨道     /     开普勒船坞"),W-74,D-77,18,Ivory,361,Book);
    line(x-7,D-51,W-71,D-51,A(Gold,.36f));
    diamond(X,D-51,4.5f,A(Gold,.77f));
    label(TEXT("PP  /  0.1.1    MERIDIAN     HD"),x-4,D-38,13,A(White,.72f),322,Mono);
    end(PP_WORD("本地预览","Local preview"),W-72,D-41,14,Mute,411);
}
void Frame::loading(int reel)const{
    // A rotating planisphere signals activity, not a fabricated percentage.
    // Leave the top right free for the transport and captions controls.
    const float cy=Y-63.f;
    const float angle=FMath::Fmod(Time*51.f,360.f);
    rect(0,0,W,D,C(.0045f,.012f,.015f));
    img(TEXT("Home"),0,0,W,D,.083f,true);
    fade(0,0,W,D,A(C(.024f,.067f,.065f),.61f),true);
    fade(0,0,W,D*.42f,A(Black,.74f));
    fade(0,D*.68f,W,D*.32f,A(Black,.79f),false,true);
    grain(0,0,W,D,.042f);

    // The meridians continue off the edge of the leaf. The ellipse
    // coordinates and registration marks stay fixed as the hand turns.
    const V center(X,cy);
    for(int sign:{-1,1}){
        const C ink=A(sign<0?Jade:Gold,.132f);
        const V focus(X+sign*W*.614f,cy);
        for(int j=0;j<3;++j)
            Pen.Orbit(focus,W*(.279f+j*.056f),D*.713f,sign*18,0,360,ink,1.f);
        line(X+sign*184,cy,X+sign*(X-94),cy,A(Ivory,.23f));
        for(int j=0;j<10;++j){
            float at=X+sign*(218+j*31);
            float r=j%3?2.f:5.f;
            line(at,cy-r,at,cy+r,A(Ivory,.55f));
        }
        diamond(X+sign*172,cy,4.3f,Gold);
        diamond(X+sign*(X-89),cy,6.5f,Gold);
        line(X+sign*102,Y+157,X+sign*222,Y+157,A(Gold,.47f));
    }
    FRandomStream sky(1927);
    for(int i=0;i<96;++i){
        const float sx=sky.FRand()*W,sy=sky.FRand()*D;
        if((FMath::Abs(sx-X)<292&&FMath::Abs(sy-Y)<303)||sy<104||sy>D-46)continue;
        if(!(i%9))plus(sx,sy,3.4f,A(Ivory,.51f));
        else rect(sx,sy,1.58f,1.58f,A(Ivory,.19f+sky.FRand()*.39f));
    }
    rose(center.X,center.Y,104,Gold,Jade,angle);
    mid(TEXT("A S T E R I A     /     0 7"),X,cy-190,15.5f,Ivory,422,Title);
    mid(PP_WORD("读取航行记录","Reading flight log"),X,Y+88,28,Ivory,510,Title);
    mid(Digits(reel+1)+TEXT("    /    06"),X,Y+145,16,Jade,178,Mono);
    for(int j=0;j<6;++j){
        const float dx=X+(j-2.5f)*28.f;
        if(j==reel)logo(dx,Y+201,7.1f,Gold);
        else diamond(dx,Y+201,3.1f,A(Ivory,j<reel?.65f:.31f));
    }
}
void Frame::movie(){
    rect(0,0,W,D,C::Black);
    int n=P::ReelOf(J.PhaseId);
    if(n<0)return;
    if(Q.Reading){transcript(n);return;}
    float w=FMath::Min(W,D*3840.f/1608.f),h=w*1608.f/3840.f;
    const float y=Y-h*.5f;
    if(Q.Picture&&Q.FrameLive)H.DrawTexture(Q.Picture,K*(X-w*.5f),K*y,K*w,K*h,0,0,1,1,C::White,BLEND_Opaque);
    // Do not flash the loading emblem between the automated approach and
    // the supernova. Slow starts and decoder failures still get feedback.
    else if(!Q.MediaBad&&(n!=3||Q.Buffer>.68f||Tm>.78f))loading(n);
    if(Q.MediaBad){
        mid(PP_WORD("这段记录无法播放","This segment is unavailable"),X,Y-81,29,White,724,Title);
        mid(PP_WORD("可以改读这段文字记录，或重试高清版。","Read the transcript or retry the HD stream."),X,Y-21,17,Mute,788);
        button(X-366,Y+55,226,51,PP_WORD("重试高清版","Retry HD"),U::RetryClip);
        button(X-124,Y+55,258,51,PP_WORD("阅读记录","Read log"),U::ReadLog,0,Jade,true,0,true);
        button(X+150,Y+55,216,51,PP_WORD("跳过本段","Skip reel"),U::SkipClip,0,Mute,false,.62f);
        return;
    }
    const float m=Q.MediaTime;
    const bool captions=PPText::MovieCaptions();
    if(captions&&Q.FrameLive){
        FString tag;
        const TCHAR* text=N::Cue(n,m,tag);
        if(text[0]){
            subtitle(text,y+h);
            label(tag,X-w*.5f+44,FMath::Max(12.f,y-36),14.7f,Mute,492,Mono,0,true);
        }
    }
    if(!Q.Page){
        const bool handoff=n==3&&Q.ResumeAt==0.f;
        float t=handoff?0.f:Sat(1.f-(Tm-2.7f)/1.24f);
        if((!Q.Handheld&&(Q.Pointer.Y<89*K||Q.Pointer.Y>(D-93)*K))||Q.HoldTime>0||Time<Q.CaptionToolsUntil)t=1;
        if(t>0){
            end(Q.LowBitrate?TEXT("HD   /   60p"):TEXT("4K   /   60p"),W-319,18,14,A(Mute,t),144,Mono);
            if(t>.29f){
                button(W-300,9,134,39,captions?PP_WORD("字幕 · 开","CC On"):PP_WORD("字幕 · 关","CC Off"),U::ToggleCaptions,0,Jade,captions);
                button(W-154,9,132,39,PP_WORD("跳过","Skip"),U::SkipClip,0,White,false,.62f,true);
            }
        }else{
            hit(W-154,9,132,44,U::SkipClip,0,.62f,true);
            if(Q.HoldTime>.01f)arc(W-74,36,15,0,360*Sat(Q.HoldTime/.62f),Jade,2.f);
        }
        if(!handoff&&Tm<2.9f)end(Q.Handheld?PP_WORD("轻触显示控制栏  ·  长按跳过","Tap for controls  ·  Hold to skip"):PP_WORD("C 字幕  ·  空格跳过","C captions  ·  Space to skip"),W-22,57,14,A(Mute,Sat(2.9f-Tm)),302);
    }
    if(Q.FrameLive){
        float v=FMath::Max(Sat(1-m*2.7f),Sat((m-P::ClipDuration[n]+.39f)*2.7f));
        rect(X-w*.5f,y,w,h,A(C::Black,v));
    }
}
void Frame::sheets(){
    if(Q.Page!=U::Editorial&&Q.Page!=U::SwitchRoom&&Q.Page!=U::Crew){
        rect(0,0,W,D,A(Black,In*(Q.Page==U::Router?.34f:(Q.Page==U::Pause||Q.Page==U::Directory)?.39f:.617f)));
        fade(0,0,W,134,A(Black,.59f*In));
    }
    Modal=true;
    switch(Q.Page){
        case U::DeckRegister:registry();break;
        case U::Credits:credits();break;
        case U::Pause:pause();break;
        case U::Directory:directory();break;
        case U::Options:districts();break;
        case U::Settings:settings();break;
        case U::Save:case U::Load:files();break;
        case U::Help:if(J.Planet.Active())mHelp();else guide();break;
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
void Frame::directory(){
    const float x=W-399+43*(1-In),y=Y-293;
    rect(W-427,0,427,D,A(Navy,.931f));
    fade(W-644,0,218,D,A(Navy,.93f),true,true);
    fade(W-555,0,555,D,A(Navy,.84f),true,true);
    heading(x,y,346,PP_WORD("值班手册","Watch desk"),TEXT("07    /    INDEX"),Gold);
    const int pages[]={U::Inventory,U::Entries,U::Bill,U::Ending,U::Help};
    const TCHAR* labels[]={PP_WORD("供热与收支","Heat and supply"),PP_WORD("航行日志","Watch log"),
        PP_WORD("船员议事","Charter"),PP_WORD("去留决议","Fate"),PP_WORD("操作指引","Controls")};
    for(int j=0;j<5;++j){
        float pos=y+114+j*73;
        const C tone=j==3?Gold:Jade;
        const bool over=hit(x,pos,346,62,U::PickPage,pages[j]);
        float u=over?Ease(Q.HoverAge/.18f):0.f;
        if(over)fade(x,pos,346,62,A(tone,.096f),true);
        label(Digits(j+1),x+6,pos+19,15,A(tone,.83f),40,Mono);
        label(labels[j],x+62+u*8,pos+15,20,over?Ivory:White,272,over?Strong:Book);
        line(x,pos+61,x+346,pos+61,A(tone,.22f));
    }
    label(PP_WORD("模拟时钟已暂停","Simulation paused"),x,y+516,15,Mute,338);
}
void Frame::pause(){
    const float x=82-23*(1-In),y=Y-343;
    fade(0,0,789,D,A(Black,.99f),true);
    fade(0,0,664,D,A(C(.005f,.013f,.022f),.93f),true);
    heading(x,y+9,374,PP_WORD("暂停指挥","Paused"),TEXT("07    /    HOLD"),Gold);
    const int ops[]={U::Resume,U::PickPage,U::PickPage,U::PickPage,U::PickPage,U::PickPage,U::Home,U::Quit};
    const int args[]={0,U::Save,U::Load,U::Settings,U::Help,U::DeckRegister,0,0};
    const TCHAR* texts[]={PP_WORD("继续","Resume"),PP_WORD("保存记录","Save"),PP_WORD("读取记录","Load"),
        PP_WORD("设置","Settings"),PP_WORD("操作指引","Controls"),PP_WORD("舰体图册","Deck plans"),
        PP_WORD("返回主菜单","Main menu"),Q.Handheld?PP_WORD("退出游戏","Quit game"):PP_WORD("退出游戏","Quit to desktop")};
    for(int i=0;i<8;++i){
        const float step=y+115+58*i+(i>=6?29:0);
        const C tone=i==7?Amber:i==0?Gold:Jade;
        button(x,step,374,50,texts[i],i==1&&S.Finish?0:ops[i],args[i],tone,i==0,0,i==0);
    }
    label(PP_WORD("模拟时钟与航行记录均已暂停","Simulation and media paused"),x,y+649,15,Mute,392);
}
void Frame::settings(){
    float x=X-432,y=Y-317+17*(1-In);
    panel(x,y,864,634);
    x+=38;
    heading(x,y+29,788,PP_WORD("系统设置","System settings"),TEXT("07    /    PREFERENCES"),Gold);
    const TCHAR* sections[]={PP_WORD("显示与语言","Display & language"),PP_WORD("声音","Audio"),PP_WORD("操控","Controls")};
    for(int i=0;i<3;i++)
        button(x+i*198,y+123,182,46,sections[i],U::SettingsTab,i,Gold,Q.SettingsGroup==i);
    int lineIndex=0;
    for(int i=0;i<10;i++){
        const int group=i==3||i==4?1:i>=5&&i<=7?2:0;
        if(group!=Q.SettingsGroup)continue;
        float row=y+210+64.f*lineIndex++;
        const TCHAR* texts[]={PP_WORD("语言与影片字幕","Language & captions"),PP_WORD("画质预设","Quality preset"),PP_WORD("帧率上限","Frame limit"),
            PP_WORD("总音量","Master level"),PP_WORD("游戏配乐","Score level"),PP_WORD("危险时暂停","Pause on hazards"),
            PP_WORD("辅助驾驶","Flight assist"),PP_WORD("开局指引","First-run guide"),PP_WORD("航行记录","Flight log"),PP_WORD("界面字号","Interface text")};
        label(texts[i],x,row+8,17,White,235,Strong);
        if(i==0){
            button(x+266,row,258,42,En?TEXT("English   /   中文"):TEXT("简体中文   /   English"),U::ToggleLocale);
            const bool on=PPText::MovieCaptions();
            button(x+530,row,258,42,on?PP_WORD("影片字幕 · 开","Captions on"):PP_WORD("影片字幕 · 关","Captions off"),U::ToggleCaptions,0,Jade,on);
        }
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
        }else if(i==9){
            const TCHAR* tiers[]={PP_WORD("自动","Auto"),PP_WORD("标准","Standard"),PP_WORD("大字","Large")};
            for(int j=0;j<3;++j)button(x+266+j*176,row,170,42,tiers[j],U::TextPreset,j,Jade,Q.InkSize==j);
        }else if(i>4){
            bool checked=i==5?Q.bPauseOnNotice:i==6?Q.TapAssist:Q.HelpOnStart;
            const TCHAR* desc=i==5?PP_WORD("寒潮与新故障","Fronts and outages"):i==6?PP_WORD("自动对准并点火","Auto-trim and burn"):PP_WORD("复苏后显示","Show after revival");
            label(desc,x+274,row+9,16,Mute,321);
            button(x+603,row,185,42,checked?PP_WORD("开启","Enabled"):PP_WORD("关闭","Disabled"),i==5?U::ToggleAuto:i==6?U::FlightAid:U::Briefing,0,Jade,checked);
        }
    }
    const TCHAR* hints[]={
        PP_WORD("影片含闪光和撞击声。选择文字记录仍可参与驾驶。","Footage includes flashes and impacts. Text mode keeps manual flight."),
        PP_WORD("总音量控制全部声音，配乐可单独调整。","Master level adjusts all audio. Score level trims the music separately."),
        PP_WORD("辅助驾驶只接管对准和点火。手动输入可随时接管。","Assist controls aiming and ignition. Steer to take over.")};
    label(hints[Q.SettingsGroup],x,y+552,16,White,785);
    if(Q.SettingsGroup==0)label(Q.Handheld?PP_WORD("播放方式从下一次读取记录起生效。","Mode applies when a reel opens."):PP_WORD("播放方式从下一段记录起生效。按 L 切换语言。","Mode applies to the next reel. L changes language."),x,y+587,14,Mute,785);
}
void Frame::files(){
    bool save=Q.Page==U::Save;
    float x=X-408,y=Y-311+21*(1-In);
    panel(x,y,816,622);x+=38;
    heading(x,y+26,740,save?PP_WORD("写入记录","Save voyage"):PP_WORD("读取记录","Load voyage"),TEXT("MERIDIAN    /    011"));
    const int order[]={0,4,1,2,3};
    for(int j=0;j<5;++j){
        const int i=order[j];
        const bool manual=i>0&&i<4;
        float row=y+124+84.f*j;
        rect(x,row,740,75,A(White,.047f));
        label(manual?Digits(i):i==4?TEXT(" M"):TEXT(" A"),x+17,row+17,27,manual?White:i==4?Gold:Jade,66,Title);
        label(manual?PP_WORD("手动存档","Manual record"):i==4?PP_WORD("子午线自动存档","Meridian autosave"):PP_WORD("远航自动存档","Voyage autosave"),x+92,row+8,17,White,363,Strong);
        label(Q.Files[i],x+92,row+41,15,Mute,430);
        if(manual||!save)button(x+536,row+14,185,46,save?PP_WORD("写入","Save"):PP_WORD("进入","Load"),
            save?U::PickSave:Q.Occupied[i]?U::PickLoad:0,i,Jade,save&&i==1,!save&&Q.Campaign()?.59f:0);
    }
    label(PP_WORD("两条航程分别自动保存。手动档可以在航程间共用。","Voyage and Meridian autosave separately. Manual slots are shared."),x,y+566,15,Mute,739);
}
void Frame::confirm(){
    float x=X-343,y=Y-164+19*(1-In);
    panel(x,y,686,328,Amber);x+=35;
    const bool fresh=Q.Page==U::Fresh,home=Q.Page==U::Retire,save=Q.Page==U::Overwrite;
    heading(x,y+26,616,save?PP_WORD("覆盖这条记录？","Replace this record?"):fresh&&Q.NextSignal?PP_WORD("重新接收前哨来电？","Restart Meridian?"):fresh?PP_WORD("开始新的航次？","Start a new voyage?"):
        home?PP_WORD("返回主菜单？","Return to the menu?"):PP_WORD("退出游戏？","Close the game?"),TEXT("CONFIRM    /    07"),Amber);
    FString explain=save?Q.Files[Q.Slot]:fresh&&Q.NextSignal?PP_WORD("只替换子午线的自动记录。冰原进度和手动档会保留。","Only the Meridian autosave will be replaced. Voyage and manual records stay intact."):
        fresh?PP_WORD("仅替换远航自动档。子午线进度和手动档会保留。","Only the voyage autosave changes. Meridian and manual records stay intact."):
        Q.Campaign()&&!S.Finish?PP_WORD("当前进度会写入自动存档。","Your current progress will be saved."):PP_WORD("已有记录将保留。","Your saved records are preserved.");
    wrap(explain,x,y+132,611,19,White);
    button(x,y+241,195,51,PP_WORD("取消","Cancel"),U::Close);
    button(x+211,y+241,405,51,PP_WORD("按住确认","Hold to confirm"),save?U::ConfirmSave:fresh?U::AcceptFresh:home?U::AcceptRetire:U::ConfirmExit,0,Amber,true,.731f,true);
}
} // namespace P7Draw
