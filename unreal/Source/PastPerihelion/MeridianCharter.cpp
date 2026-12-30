// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
void Frame::mCharter(float x,float y,float w){
    const auto& n=J.Planet;
    const int job=M11::Alliance(n.Site);
    const auto& pact=M11::Coasts[job];
    const int live=n.Online();
    const bool both=(pact.Mask()&live)==pact.Mask();
    const bool built=n.JoinedWork(job);
    const TCHAR* request[]={
        PP_WORD("“别再把两头的钟都挂在天上了。港外还有一段旧海缆。等长夜台下一次仰起头来，替我对一对秒针。”",
            "“Let’s keep one clock on the seabed. There’s an old cable outside the port. Match its pulse to the next time Vigil looks up.”"),
        PP_WORD("“供能星进了食季。岬角旧阵列的相位表埋在沙下，盐湾在夜里听见了第二束导频。”",
            "“Our power satellite is entering eclipse. Its phase table lies under the Cape. The bay heard a second pilot tone last night.”"),
        PP_WORD("“春潮淹了半个苗圃。西河口的种子能漂一个月。熔线那边有没有能织成网、又不怕水的东西？”",
            "“Spring tide took half the nursery. Seeds from the delta float for weeks. Does Cinder have anything we can weave that won’t rot?”")
    };
    const TCHAR* outcome[]={
        PP_WORD("短波里一片寂静。值班员拔掉收音机，墙上那三只钟仍在一起跳动。海底的线路接通了。",
            "The operator unplugs the radio. Three clocks on the wall keep ticking together. The old cable is carrying time again."),
        PP_WORD("岬角的接收阵列转过七度。主星落入阴影那一刻，盐湾的信号接上了。育苗室的灯第一次亮了一整夜。",
            "The Cape turns its array seven degrees. As the satellite enters shadow, the bay picks up the second beam. The nursery stays lit all night."),
        PP_WORD("潮水把田抬高了一米。熔线的工人沿着玄武岩纤维铺好光缆，垂园发来了第一张发芽的照片。",
            "The tide lifts the fields a metre. Fibre runs through the basalt weave. The Terraces send a picture of the first shoot.")
    };
    const TCHAR* benefits[]={
        PP_WORD("跨洋授时   /   每日测绘 +3","Ocean clock   /   +3 data daily"),
        PP_WORD("双星供能  /  每日 +4，补齐食季缺口","Twin beams   /   +4 daily, cover eclipses"),
        PP_WORD("浮田工坊   /   每日补给 +3   合金 +1","Raft works   /   +3 stores, +1 alloy daily")
    };
    label(MeridianText::Charter(job),x,y,28,Ivory,w-111,Title,0,true);
    const bool over=hit(x+w-103,y,101,48,U::MeridianControl,MeridianText::Desk,0,false,0);
    end(PP_WORD("返回前哨","Station"),x+w-9,y+13,15,over?Ivory:Jade,95,Strong);
    line(x+w-89,y+40,x+w-5,y+40,over?Gold:Mute,1.29f);
    wrap(built?outcome[job]:request[job],x,y+65,w,16.8f,White,1.42f);
    for(int i=0;i<2;++i){
        const int station=i?pact.Second:pact.First;
        const int vehicle=i?pact.CraftB:pact.CraftA;
        const int link=M11::Bit(station*M11::Fleet+vehicle);
        const bool complete=(n.Finds&link)!=0,known=(n.Surveyed&link)!=0;
        const bool avail=(live&M11::Bit(station))!=0;
        const float py=y+185+92*i;
        const bool hot=hit(x,py,w,81,U::MeridianControl,MeridianText::TraceSample,0,false,i);
        const C tone=complete?Jade:avail?Gold:Mute;
        fade(x,py,w,81,A(tone,hot?.19f:.068f),true);
        diamond(x+14,py+22,complete?4.52f:3.f,tone,1.64f);
        label(MeridianText::Port(station),x+31,py+7,18,Ivory,172,Strong);
        const TCHAR* state=complete?PP_WORD("已归档","Filed"):!avail?PP_WORD("定位前哨","Locate"):
            known?PP_WORD("取回记录","Recover note"):PP_WORD("开始测绘","Survey");
        end(state,x+w-10,py+11,15,tone,163,Strong);
        if(!complete){
            label(MeridianText::Craft(vehicle),x+31,py+44,15,White,w-52,Book);
            line(x+30,py+73,x+51+(hot?72:4),py+73,tone,1.24f);
        }else label(MeridianText::Finding(station,vehicle),x+12,py+46,15,White,w-19,Book,0,true);
    }
    label(benefits[job],x,y+389,17,built?Jade:Gold,w,Strong,0,true);
    wrap(!built?PP_WORD("建成后两站直连。两端有电时，线路可以绕过失效的中继。","Connect these sites directly. The powered endpoints can bypass failed relays."):
        both?PP_WORD("居民信任 +6。星图上的金线标出了备用通道。","Trust +6. The gold arc marks the new link."):
        PP_WORD("一端失电。恢复通信后产线将自动重启。","One end is dark. Reconnect to resume production."),x,y+433,w,15.85f,White,1.39f);
    const auto status=n.Check(M11::Pair,job);
    const auto caption=built?FString(PP_WORD("工程已完成","Built")):status==M11::Ok?
        PP_FORMAT("开工   %s","Build   %s",*MeridianText::Cost(n.Price(M11::Pair,job))):FString(MeridianText::Deny(status));
    mAction(x,y+509,w,55,caption,M11::Pair,job,Gold,!built,true);
}
}
