// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
namespace Exchange=MeridianText;
void Frame::mFleet(float x,float y,float w){
    const auto& n=J.Planet;
    const bool linked=(n.Online()&M11::Bit(n.Site))!=0;
    label(Exchange::Port(n.Site),x,y,30,Ivory,w-92,Title,0,true);
    end(FString::Printf(TEXT("%02d / 18"),M11::Count(n.Finds)),x+w,y+18,15,Gold,115,Mono,true);
    wrap(linked?PP_WORD("借用前哨的传感器。三个平台各自保留一份观测和一份野外记录。","Borrow local sensors. Each platform has a reading and a recoverable field note."):
        n.Nearby(n.Site)?PP_WORD("短波只能接入校准车组。建立链路后，其余载具才能调用。","Shortwave supports the service vehicle. Connect the station to use the rest."):
        PP_WORD("未收到载波。先从相邻前哨恢复短波。","No carrier. Establish a neighbouring link."),x,y+63,w,17,White,1.52f);
    for(int i=0;i<3;++i){
        float py=y+186+i*118;
        const bool open=linked||i==M11::Atlas[n.Site].Pilot;
        const bool log=(n.Finds&n.Channel(i))!=0;
        const bool track=(n.Surveyed&n.Channel(i))!=0;
        const bool picked=linked&&n.Took==n.Site&&n.Car.Frame==i;
        const C ink=log?Jade:open?Gold:Mute;
        if(open)mAction(x,py,w,44,Exchange::Craft(i),M11::Field,i,ink,picked,picked);
        else label(Exchange::Craft(i),x+11,py+13,16,Mute,w-11,Strong);
        if(log)wrap(Exchange::Finding(n.Site,i),x+8,py+57,w-21,14.85f,Jade,1.32f);
        else label(!open?PP_WORD("等待链路","Offline"):!linked?PP_WORD("可用于现场接驳","Relay service"):
            track?PP_WORD("已观测   /   还有一份记录","Surveyed   /   One field note left"):
            i==0?PP_WORD("合金   /   地质采样","Alloy   /   Core sample"):i==1?PP_WORD("电力   /   风场采样","Power   /   Wind profile"):PP_WORD("补给   /   潮汐采样","Stores   /   Tide log"),x+9,py+58,15,open?White:Mute,w-19,Book,0,true);
    }
    label(PP_WORD("更换载具会回到该站的出发点。","Switching craft returns you to the local depot."),x,y+548,15,Mute,w);
}
void Frame::mResearch(float x,float y,float w){
    auto& n=J.Planet;
    label(PP_WORD("轨道实验室","Orbital lab"),x,y,31,Ivory,w-87,Title,0,true);
    end(FString::Printf(TEXT("0%d / 03"),M11::Count(n.Science)),x+w,y+17,14,Jade,94,Mono,true);
    label(PP_WORD("现场勘测和前哨日报都会提供数据。","Fieldwork and daily reports both yield data."),x,y+65,16,Mute,w,Book,0,true);
    const TCHAR* name[]={
        PP_WORD("派工与扩建各节省 2 合金。现场采样额外获得 2 份当地资源。","Save 2 alloy on expansion and new links. Each sample yields 2 extra local goods."),
        PP_WORD("每日多产 3 电力。行星网络可再给一座前哨分配优先专线。","Generate 3 more power per day. Open one additional priority channel."),
        PP_WORD("用六站的存档补足海陆空观测。现场校准时间缩短至 0.73 秒。","Reconstruct missing survey types. Field calibration takes only 0.73 seconds.")};
    for(int i=0;i<3;++i){
        float py=y+115+i*152;
        const bool done=n.Has(i);
        const C tone=done?Jade:Gold;
        label(Exchange::Study(i),x,py,19.5f,tone,w,Strong,0,true);
        wrap(name[i],x,py+39,w,15.6f,White,1.36f);
        auto cost=n.Price(M11::Research,i);
        mAction(x,py+87,w,41,done?FString(PP_WORD("研究完成","Online")):PP_FORMAT("研究   %s","Study   %s",*Exchange::Cost(cost)),M11::Research,i,tone);
    }
}
void Frame::mAtlas(float x,float y,float w){
    auto& n=J.Planet;
    if(n.Completed()){mMission(x,y,w);return;}
    label(PP_WORD("下一步","The next orbit"),x,y,30,Ivory,w,Title,0,true);
    const auto text=PP_WORD("长夜台每九十六分钟收到一次窄带信号。六座站的钟必须先对齐，才能解出它从哪来。","Every 96 minutes Vigil hears a narrowband pulse. Synchronise the six stations to locate it.");
    wrap(text,x,y+66,w,17.27f,White,1.46f);
    const TCHAR* names[]={PP_WORD("在线前哨","Stations"),PP_WORD("完成扩建","Expansions"),PP_WORD("研究技术","Technologies"),
        PP_WORD("观测类型","Survey types"),PP_WORD("居民信任","Trust")};
    const int values[]={n.Audience(),M11::Count(n.Works),M11::Count(n.Science),n.Resolve(),n.Trust};
    const int limits[]={6,2,1,3,40};
    for(int i=0;i<5;++i){
        float py=y+207+i*44;
        bool ok=values[i]>=limits[i];
        C tone=ok?Jade:Gold;
        diamond(x+5,py+11,ok?4:2.67f,tone);
        label(names[i],x+24,py,16,White,w*.6f,Book,0,true);
        end(FString::Printf(TEXT("%02d  /  %02d"),values[i],limits[i]),x+w,py+1,14,tone,124,Mono,true);
        bar(x+23,py+29,w-26,1.61f,Sat(float(values[i])/limits[i]),tone);
    }
    {
        wrap(Exchange::Goal(n),x,y+456,w,15.55f,Jade,1.36f);
        mAction(x,y+518,w,54,PP_WORD("接收轨道信号","Receive the orbital signal"),M11::Rejoin,0,Gold,true,true);
    }
}
void Frame::mDocket(){
    const auto& n=J.Planet;
    const int a=n.Agenda-1;
    const float w=560,x=W-w-98,y=Y-331+(1-Ease(Q.PlanetAge*2.f))*14;
    fade(0,0,W,D,A(Black,.47f),true,true,23);
    fade(W-876,0,876,D,A(Navy,.992f),true,true,23);
    fade(W-793,0,793,D,A(Black,.77f),true,true,14);
    const TCHAR* titles[]={PP_WORD("谁先说话","Who speaks first"),PP_WORD("把潮水留下","Hold the tide"),PP_WORD("空船台的呼号","A call from the yard"),PP_WORD("第七个清晨","A seventh morning")};
    const TCHAR* tale[]={
        PP_WORD("三个地方，三只钟。初阳港想让我排一张统一的值班表，南风岬却坚持为每座站保留一条本地频道。“如果下次又听不见你，”他们问，“谁来告诉我们该撤离了？”","Three clocks now agree. Morrow asks me to run one watch schedule. The Cape wants each station to retain its local channel. “If you go silent again,” they ask, “who tells us when to evacuate?”"),
        PP_WORD("盐湾发来一张旧照片。孩子在退潮后的池子里捞藻。新闸门可以让潮水留在池里，也可以让它穿过发电机。两套叶轮只够装一套。","Brinewater sends a picture of children fishing for kelp after low tide. A new gate can hold the nursery pools full, or run the tide through a generator. We have one set of blades."),
        PP_WORD("我把六站的时间戳叠在一起。信号来自一座在风暴中失踪的轨道船厂。它仍在替我们保管第七号泊位。现在，它在等我的第一条指令。","Six timestamps resolve into a position. The orbital yard we lost in the storm is still keeping berth Seven open for us. Its receiver is waiting for my first command."),
        PP_WORD("返航灯亮起的第四秒，一段延迟了十一年的留言开始播放。\n“七号舰，我是初阳港。你们抵达时，能把地球的清晨放给我们听吗？”\n值班员在话筒前等着。发信的那个孩子，如今已经是他的领航员。","Four seconds after the lamp comes on, an eleven-year-old message plays. “Seven, Morrow here. When you arrive, could you play us a morning from Earth?” The operator waits. The child who sent it is now his navigator.")};
    const TCHAR* options[]={
        PP_WORD("保留本地频道","Leave each station a voice"),PP_WORD("统一调度","Set one planetary watch"),
        PP_WORD("保全育苗池","Maintain the nurseries"),PP_WORD("启用潮汐轮机","Harness the tide"),
        PP_WORD("让船厂守望下一场风暴","Set the yard to storm watch"),PP_WORD("重启轨道船厂","Restart the shipyard"),
        PP_WORD("向六座前哨广播地球的雨声","Play rain from Earth for every station"),
        PP_WORD("邀请领航员把曙光的清晨送上轨道","Invite the navigator to record dawn on Eos")};
    const TCHAR* results[]={
        PP_WORD("信任 +8   /   每个供给稳定日额外 +1 信任","8 trust now. One extra on every supplied day."),
        PP_WORD("专线 +1   /   每日合金 +1   /   信任 −5","One priority link and 1 alloy daily. Lose 5 trust."),
        PP_WORD("补给 +8   /   每日补给 +2","8 stores now. Two more every day."),
        PP_WORD("电力 +8   /   每日电力 +3","8 power now. Three more every day."),
        PP_WORD("自动保护通信中继   /   每日测绘 +1","Automatic relay protection. One extra data per day."),
        PP_WORD("每日电力 +3   /   重新开放轨道泊位","Three power daily. Restore the orbital berth."),
        PP_WORD("信任恢复至 100，先遣队调拨 18 份补给。","Trust returns to 100. The outposts send 18 stores."),
        PP_WORD("回收 16 合金。船坞每天额外回收 2 合金。","Recover 16 alloy. The yard recycles 2 more per day.")};
    mNameplate(x,y,w,titles[a],FString::Printf(TEXT("COUNCIL    /    0%d"),n.Agenda),Gold);
    wrap(tale[a],x,y+133,w,19.7f,White,1.61f);
    for(int i=0;i<2;++i){
        const float anchor=y+369+i*124;
        mAction(x,anchor,w,57,Int(i+1)+TEXT("      ")+options[a*2+i],M11::Vote,i,i?Jade:Gold,false,false);
        label(results[a*2+i],x+12,anchor+70,16,i?Jade:Gold,w-24,Book,0,true);
    }
    label(PP_WORD("投票时前哨的生产时钟暂停。","The planet waits while the council votes."),x,y+641,15,Mute,w,Book,0,true);
    for(int i=0;i<6;++i){
        float px=68+i*91;
        diamond(px,D-87,4,(n.Online()&M11::Bit(i))?Jade:Mute);
        label(Digits(i+1),px-8,D-65,12,Mute,56,Mono,0,true);
    }
}
}
