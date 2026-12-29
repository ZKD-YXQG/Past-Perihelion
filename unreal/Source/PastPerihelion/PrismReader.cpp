// SPDX-License-Identifier: MIT
#include "PrismPaint.h"

namespace P7Draw {
void Frame::transcript(int reel){
    // One set of translated lines drives both the projected captions and
    // this reader. The bookmark is the timecode of the first line on a page.
    const auto x=X-478,y=Y-314;
    const TCHAR* title[]={PP_WORD("开普勒船坞","Kepler Yard"),PP_WORD("最后一班岗","The last watch"),
        PP_WORD("埃吉尔碎石环","The ring of Aegir"),PP_WORD("辐射前沿","Radiation front"),
        PP_WORD("最后航向","Last heading"),PP_WORD("曙光","Eos")};
    int total=0;
    while(N::LogCue(reel,total))++total;
    const bool more=Q.LogStart+3<total;
    const C tone=reel==3||reel==4?Amber:Jade;
    rect(0,0,W,D,Navy);
    fade(0,0,W*.53f,D,A(tone,.041f),true);
    for(int j=0;j<5;++j)circle(W+83,D*.38f,247+39*j,A(tone,.082f),1.05f,180);
    logo(x+28,y+46,25,tone);
    label(TEXT("ASTERIA    /    ")+Digits(reel+1)+TEXT("    +    06"),x+83,y,15,tone,453,Mono);
    label(title[reel],x+82,y+24,36,Ivory,498,Title);
    button(x+594,y+13,81,48,En?TEXT("中文"):TEXT("EN"),U::ToggleLocale,0,Mute);
    button(x+686,y+13,172,48,PP_WORD("跳过本段","Skip reel"),U::SkipClip,0,White,false,.52f);
    button(x+870,y+13,85,48,Q.Handheld?PP_WORD("菜单","Menu"):TEXT("ESC"),U::PickPage,U::Pause,White);
    for(int j=0;j<6;j++)rect(x+160.f*j,y+96,154,2.5,j==reel?tone:j<reel?A(tone,.39f):Border);
    for(int j=0;j<3;++j){
        auto* c=N::LogCue(reel,Q.LogStart+j);
        if(!c)break;
        float top=y+132+132*j;
        const int sec=int(c->A);
        label(Digits(sec/60)+TEXT(" : ")+Digits(sec%60),x+4,top+1,14,Mute,100,Mono);
        if(j<2&&N::LogCue(reel,Q.LogStart+j+1))line(x+112,top+22,x+112,top+128,Border,1.51f);
        diamond(x+112,top+12,5,tone,1.5f);
        label(c->Track,x+147,top-1,15,tone,798,Mono);
        wrap(En?c->En:c->Zh,x+146,top+31,791,21,Ivory,1.46f);
    }
    line(x,y+534,x+954,y+534,Border);
    label(PP_WORD("文字记录","Transcript"),x,y+575,18,White,158,Strong);
    label(Digits(1+Q.LogStart/3)+TEXT("   /   ")+Digits((total+2)/3),x+155,y+578,16,Mute,135,Mono);
    if(Q.LogStart>0)button(x+396,y+558,221,59,PP_WORD("上一页","Previous"),U::LogAdvance,-1,White);
    button(x+632,y+558,323,59,more?PP_WORD("下一页","Next page"):PP_WORD("接管系统","Take control"),
        U::LogAdvance,1,tone,true,0,true);
}
void Frame::credits(){
    float x=X-493,y=Y-356+14*(1-In);
    panel(x,y,986,712,Jade,.973f);x+=39;
    heading(x,y+26,908,PP_WORD("制作人员与素材","Credits and sources"),TEXT("RELAY    /    0.1.0"));
    auto row=[&](int j,FString item,FString body,C color){
        const float top=y+122+52*j;
        label(item,x,top,16,color,235,Strong);
        label(body,x+252,top,16,White,657);
        line(x,top+35,x+908,top+35,A(Border,.51f));
    };
    row(0,PP_WORD("游戏制作","Project"),TEXT("ZKD-YXQG   /   github.com/ZKD-YXQG/Past-Perihelion"),Jade);
    row(1,PP_WORD("开发辅助","Development assistance"),TEXT("OpenAI GPT    /    Codex"),Jade);
    row(2,PP_WORD("游戏引擎","Engine"),TEXT("Unreal Engine 5.8    /    Epic Games"),Mute);
    row(3,PP_WORD("鸿蒙适配参考","HarmonyOS reference"),TEXT("OHUnrealEngine    /    panedioic"),Mute);
    row(4,PP_WORD("地球贴图改编","Earth texture edits"),TEXT("Solar System Scope    /    CC BY 4.0"),Mute);
    row(5,PP_WORD("头部基模改编","Adapted head mesh"),TEXT("Julien Kaspar    /    Blender Studio    /    CC BY 4.0"),Mute);
    row(6,PP_WORD("音频生成","Audio generation"),TEXT("OpenAI Sound"),Mute);
    row(7,PP_WORD("材质与字体","Surfaces and type"),TEXT("Poly Haven   CC0    /    Noto Sans SC + Noto Serif SC   OFL"),Mute);
    row(8,PP_WORD("配乐","Music"),PP_WORD("《光的龙骨》《棱镜》与《蓝色晨昏线》","Keel of Light, Prism Suite and Blue Terminator"),Mute);
    label(PP_WORD("项目代码 MIT    /    原创美术、配乐与公开的脱敏对话 CC BY 4.0","Project code MIT    /    Original art, music and published redacted dialogue CC BY 4.0"),x,y+608,16,White,900);
    label(TEXT("creativecommons.org/licenses/by/4.0/"),x,y+649,16,Mute,555,Mono);
    button(x+658,y+636,251,49,PP_WORD("返回","Back"),U::Close,0,Jade,true,0,true);
}
} // namespace P7Draw
