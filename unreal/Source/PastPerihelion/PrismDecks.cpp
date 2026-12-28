// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PrismDecks.inc"

namespace P7Draw {
void Frame::registry(){
    using namespace KeplerAtlas;
    static_assert(UE_ARRAY_COUNT(Ledger)==180);
    const int32 selected=FMath::Clamp(Q.DeckIndex,0,179);
    const int32 deck=5+selected/30,station=(selected%30)/2,broadside=selected%2;
    const auto& record=Ledger[selected];
    const float x=X-664,y=Y-379+16*(1-In);
    panel(x,y,1328,758,Gold,.988f);
    heading(x+44,y+28,1240,PP_WORD("星舰总布置图","General arrangement"),TEXT("ASTERIA   /   07            KEPLER YARD     ·     GA – 01"),Gold);
    button(x+789,y+38,169,45,PP_WORD("三维剖视","Inspect in 3D"),U::PickPage,U::Works,Jade);
    end(PP_WORD("179 个独立舱室","179 compartments"),x+1191,y+51,16,Mute,221,Book);
    // Plate I. The scale follows the pressure frames in the Blender model.
    // Cell widths here are in metres. The larger index below has equal touch targets.
    auto abscissa=[x](int32 at){return x+188.f+(Stations[at]+182.f)*(941.f/394.f);};
    auto colour=[](TCHAR code){
        switch(code){
        case 'P':case 'H':case 'S':case 'R':return Gold;
        case 'W':case 'F':case 'K':case 'J':return C(.86f,.51f,.31f);
        case 'E':case 'T':case 'C':case 'N':return C(.32f,.55f,.699f);
        default:return Jade;
        }
    };
    const float l=abscissa(0),r=abscissa(15),top=y+164.f;
    for(int32 j=0;j<15;++j){
        float a=abscissa(j),b=abscissa(j+1);
        mid(Digits(j+1),(a+b)*.5f,top-33,13,j==station?Gold:Mute,b-a-2,Mono);
        line(a,top-8,a,top+104,A(Ivory,.2f));
        for(int32 d=0;d<6;++d){
            const int index=d*30+2*j+broadside;
            const C tone=colour(Ledger[index].Code);
            const float sy=top+d*16;
            rect(a+1,sy,b-a-2,14,A(tone,index==selected?.92f:d==deck-5?.54f:.158f));
        }
    }
    const float sx=(abscissa(station)+abscissa(station+1))*.5f;
    line(sx,top+103,sx,top+118,Gold);diamond(sx,top+122,4,Gold);
    const C stroke=A(Ivory,.68f);
    for(int sign:{-1,1}){
        const float sy=top+47,dy=sign*56.f;
        line(l,sy+dy,r,sy+dy,stroke);
        line(r,sy+dy,r+41,sy+.86f*dy,stroke);
        line(r+41,sy+.86f*dy,r+85,sy+.54f*dy,stroke);
        line(r+85,sy+.54f*dy,r+108,sy+.21f*dy,stroke);
        line(r+108,sy+.21f*dy,r+113,sy,stroke);
        line(l,sy+dy,l-49,sy+dy*.82f,stroke);
        line(l-49,sy+dy*.82f,l-70,sy+dy*.82f,stroke);
        for(int j=0;j<3;++j){
            float ty=sy+dy*(.08f+.28f*j);
            line(l,ty,l-56,ty,A(stroke,.56f));
            line(l-56,ty,l-90,ty+sign*4,stroke);
            line(l-90,ty+sign*4,l-90,ty+sign*12,stroke);
            line(l-90,ty+sign*12,l-56,ty+sign*8,stroke);
            line(l-56,ty+sign*8,l,ty+sign*8,A(stroke,.58f));
        }
    }
    // Engine collars and the paired thermal roots sit outside the pressure hull.
    for(int sign:{-1,1}){
        const float edge=top+47.f+sign*56.f;
        for(int j=0;j<7;++j){
            const float dx=l-30.f-j*3.72f;
            line(dx,edge-sign*10,dx,edge-sign*25,A(Gold,.42f));
        }
        for(int j=0;j<3;++j){
            const float dx=l-42+j*17;
            line(dx,edge+FMath::Clamp(-dx+l,0.f,49.f)*.204f*(-sign),dx-11,edge+sign*16,A(Ivory,.74f));
            line(dx+8,edge+FMath::Clamp(-dx+l-8.f,0.f,49.f)*.204f*(-sign),dx-5,edge+sign*16,A(Ivory,.74f));
            line(dx-11,edge+sign*16,dx-5,edge+sign*16,Gold);
        }
        line(r+11,edge-sign*6,r+28,edge-sign*6,A(Gold,.65f),1.8f);
        line(r+28,edge-sign*6,r+66,edge-sign*21,A(Gold,.65f),1.8f);
        for(int j=0;j<3;++j)line(l+(42+j)*14,edge,l+(42+j)*14+9,edge,Gold,1.8f);
    }
    for(int j:Lifts){
        float dx=abscissa(j)+7;
        line(dx,top+2,dx,top+92,A(Ivory,.71f),1.41f);
        for(int d=0;d<6;++d)line(dx-2,top+d*16+7,dx+2,top+d*16+7,Ivory);
    }
    // Plate II. A single key picks a pressure frame on either side.
    mid(PP_WORD("舰艉","AFT"),x+121,y+291,14,Mute,139,En?Mono:Book);
    mid(PP_WORD("舰艏","BOW"),x+1204,y+291,14,Mute,139,En?Mono:Book);
    mid(PP_WORD("选择甲板与舱格查看设备档案","Select a deck and compartment to inspect its equipment"),X,y+294,16,Ivory,918,Book);
    for(int j=0;j<6;++j)
        button(x+162+j*166,y+335,154,44,TEXT("D ")+Digits(j+5),U::PickDeck,j*30+2*station+broadside,Gold,deck==5+j);
    for(int side=0;side<2;++side){
        const float ty=y+401+side*67;
        label(side?PP_WORD("右舷  S","STBD  S"):PP_WORD("左舷  P","PORT  P"),x+49,ty+12,16,side==broadside?Gold:Mute,104,Strong);
        for(int j=0;j<15;++j){
            const int index=(deck-5)*30+2*j+side;
            const auto& bay=Ledger[index];
            const C hue=colour(bay.Code);
            const float bx=x+160+67.f*j;
            const bool hover=hit(bx,ty,63,51,U::PickDeck,index);
            const bool chosen=index==selected;
            fade(bx,ty,63,51,A(hue,chosen?.51f:hover?.31f:.108f));
            line(bx,ty,bx+63,ty,A(hue,chosen?1.f:.53f),chosen?2.4f:1.f);
            mid(Digits(j+1),bx+31,ty+10,18,chosen||hover?Ivory:White,55,Mono);
            if(chosen)diamond(bx+31,ty+49,4.2f,Gold);
            if(bay.Site>=0&&S.Started&&J.IsSurface())circle(bx+53,ty+10,3.3f,S.On(bay.Site)?Jade:Amber,1.8f);
        }
    }
    line(x+44,y+549,x+1284,y+549,Border);
    const C hue=colour(record.Code);
    const bool bayDoor=record.Code=='J';
    label(FString(record.Key)+(bayDoor?TEXT("    /    D08 + D09"):TEXT("")),x+53,y+573,17,hue,431,Mono);
    label(En?record.En:record.Zh,x+50,y+609,31,Ivory,505,Title);
    label(PP_FORMAT("肋位范围   %+.2f 至 %+.2f m","Frames   %+.2f to %+.2f m",Stations[station],Stations[station+1]),x+54,y+682,15,Mute,477,Book);
    line(x+574,y+579,x+574,y+704,A(Gold,.38f));
    label(PP_WORD("舱内通行","Access"),x+616,y+573,16,Gold,308,Strong);
    const TCHAR* access=bayDoor?PP_WORD("双层回收坞 · 外闸 BAY-P · 上层检修廊","Recovery dock · BAY-P shutter · upper gallery"):
        (station==6&&deck==7&&broadside==0)?PP_WORD("休眠舱群 · 救援旁通道 · 左舷气闸 LOCK-P","Berths · rescue passage · LOCK-P"):
        PP_WORD("中央加压走廊 · 分区隔离门","Central pressure passage · isolation doors");
    label(access,x+616,y+610,18,White,636,Book);
    int lift=Lifts[0];
    for(int j:Lifts)if(FMath::Abs(Stations[j]-Stations[station])<FMath::Abs(Stations[lift]-Stations[station]))lift=j;
    const bool telemetry=record.Site>=0&&S.Started&&J.IsSurface()&&J.Identified(record.Site);
    label(PP_WORD("邻近梯井   /   ","Ladder trunk   /   ")+Digits(lift+1),x+616,y+674,16,Mute,267,Book);
    const FString condition=telemetry?FString(N::Region(record.Site))+(S.On(record.Site)?PP_WORD("  ·  运行中","  ·  Online"):PP_WORD("  ·  离线","  ·  Offline")):
        PP_WORD("建造档案","As built");
    end(condition,x+1269,y+674,16,telemetry?hue:Mute,344,Strong);
}
}
