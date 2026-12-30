// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
namespace PortLog=MeridianText;
namespace Almanac {
inline bool On(int mask,int k){return (mask&M11::Bit(k))!=0;}
inline C Hue(const M11::Network& n,int site){
    return On(n.Storm,site)?Red:On(n.Online(),site)?Jade:n.Requested(site)?Gold:Mute;
}
inline const TCHAR* Badge(const M11::Network& n,int site){
    if(n.Convoy==site)return PP_WORD("派工中","In transit");
    if(On(n.Storm,site))return PP_WORD("失电","Blackout");
    if(On(n.Online(),site))return n.Lines(site)?PP_WORD("复航","Routing"):On(n.Boost,site)?PP_WORD("专线","Priority"):PP_WORD("在线","Online");
    if(n.Requested(site))return PP_WORD("可接入","In range");
    return On(n.Joined,site)?PP_WORD("孤立","Isolated"):PP_WORD("静默","Dark");
}
}
void Frame::mRibbon(){
    const auto& n=J.Planet;
    const auto flow=n.Flow();
    fade(0,0,W,137,A(Black,.93f));
    const float x=47,by=43;
    logo(x+13,by+5,21,Gold);
    label(PP_WORD("行星调度","Planet desk"),x+52,21,21,Ivory,241,Title,0,true);
    label(PP_FORMAT("第 %03d 日    /   %d 人在线","Day %03d    /   %d residents",n.Day+1,n.Population()),x+52,57,15,Jade,247,Book,0,true);
    const float w=FMath::Min(210.f,(W-646)/4.f);
    float p=X-2*w-12;
    for(int i=0;i<4;++i){
        const C ink=i==0?Gold:i==1?White:i==2?Jade:Blue;
        const float px=p+i*w;
        line(px-13,32,px-13,66,A(Mute,.36f));
        label(PortLog::Goods(i),px+9,15,14,ink,w-21,Book,0,true);
        label(Int(n.Bank[i]),px+9,41,24,Ivory,80,Mono,0,true);
        const FString rate=PP_FORMAT("%+d / 日","%+d / day",flow[i]);
        label(rate,px+73,50,14,flow[i]<0?Amber:Mute,w-84,Book,0,true);
    }
    const float last=W-296;
    label(PP_FORMAT("信任  %d", "Trust  %d",n.Trust),last,19,16,White,177,Strong,0,true);
    label(PP_FORMAT("专线  %d / %d","Priority  %d / %d",n.Engaged(),n.Bandwidth()),last,53,15,Jade,190,Book,0,true);
    line(42,98,W-43,98,A(Mute,.33f));
    line(43,98,177,98,Gold,1.5f);diamond(182,98,3.2f,Gold);
}
void Frame::mFooter(){
    auto& n=J.Planet;
    fade(0,D-172,W,172,A(Black,.958f),false,true,16);
    line(43,D-117,W-43,D-117,A(White,.24f));
    const bool hazard=n.Forecast!=-1;
    const C tone=hazard&&!n.Reserve?Amber:Gold;
    label(hazard?PP_WORD("下一班风暴","Storm next day"):PP_WORD("当前议程","Mandate"),48,D-98,15,tone,220,Strong,0,true);
    const TCHAR* task=PortLog::Goal(n);
    FString goal=task;
    if(hazard){
        goal=FString(PortLog::Port(n.Forecast))+TEXT("    /    ")+
            (n.Reserve||n.Answer(M11::Orbit)==1?PP_WORD("备用电源已就位","Standby circuit secured"):
            PP_WORD("供电将中断。下游前哨可能离线。","Power at risk. Downstream stations may go dark."));
    }else if(Q.MeridianCue>0&&Q.FeedbackCode==1){
        if(n.Short)goal=PP_WORD("收支不足。专线已降载，居民信任下降。","Daily shortfall. Priority links stood down. Trust fell.");
        else if(n.Flag&128)goal=PP_WORD("风暴切断了中继。修复上游，恢复下游通信。","Outage. Repair the upstream link to restore service.");
        else if(n.Flag&64)goal=PP_WORD("备用回路经受住了风暴。","The reserve kept the link open.");
        else if(n.Flag)for(int j=0;j<6;++j)if(Almanac::On(n.Flag,j))goal=FString(PortLog::Port(j))+PP_WORD(" 已接入，工程队安全返回。"," joined. Crew back safely.");
    }
    label(goal,48,D-64,18,Ivory,W-931,Book,0,true);
    if(hazard&&!n.Reserve&&n.Answer(M11::Orbit)!=1){
        mAction(W-841,D-89,242,51,PP_WORD("保护中继   −2 电力","Guard relay   −2 power"),M11::Protect,0,Amber,false,true);
    }else if(n.Convoy>=0){
        label(PP_FORMAT("工程队前往 %s","Team to %s",PortLog::Port(n.Convoy)),W-813,D-78,16,Jade,249,Strong,0,true);
    }else{
        const bool hot=hit(W-805,D-94,222,51,U::PickPage,U::Help);
        label(PP_WORD("F1    操作指引","F1    Controls"),W-763,D-77,16,hot?Gold:Mute,171,Book,0,true);
    }
    button(W-544,D-89,212,52,PP_WORD("下一个信号","Next signal"),U::MeridianControl,PortLog::NextEvent,Mute);
    mAction(W-312,D-92,262,56,PP_WORD("N    推进一天","N    Next day"),M11::Shift,0,Jade,false,true);
}
void Frame::mPin(float x,float y,float opacity,int i,bool selected){
    auto& n=J.Planet;
    const bool hover=hit(x-25,y-25,50,50,U::MeridianAct,M11::Focus,0,false,i);
    C tone=A(hover?Ivory:Almanac::Hue(n,i),opacity);
    circle(x,y,10.7f,A(Navy,.85f),10.4f,40);
    if(selected||hover){
        float s=FMath::Frac(Time*.61f);
        circle(x,y,17+16*s,A(tone,.76f*(1.f-s)),1.3f,48);
        for(int j=0;j<4;++j)arc(x,y,19,j*90-17,j*90+17,tone,1.68f,12);
    }
    if(i==0)diamond(x,y,12,tone,1.83f);else circle(x,y,11.4f,tone,1.7f,32);
    mid(Int(i+1),x,y-9,13,White,20,Strong,true);
    if(!selected&&!hover)return;
    bool west=x<X-130;
    float a=x+(west?1.f:-1.f)*31;
    float b=y+(y>Y?-1.f:1.f)*38;
    line(x,y+(b>y?15:-15),a,b,tone,1.42f);
    line(a,b,a+(west?1.f:-1.f)*101,b,tone,1.25f);
    if(west)label(PortLog::Port(i),a+3,b-26,15,White,144,Strong,0,true);
    else end(PortLog::Port(i),a-3,b-26,15,White,144,Strong,true);
}
void Frame::mGlobe(){
    auto& n=J.Planet;
    const float side=W-484.f,y=Y-331.f,w=435.f;
    fade(0,66,316,D-124,A(Navy,.921f),true,false,14);
    fade(side-163,66,W-side+162,D-123,A(Black,.974f),true,true,12);
    fade(side-46,92,w+104,D-221,A(Navy,.889f),true,true,12);
    grain(side,111,w+40,D-257,.023f);
    mTraces();
    auto unit=[](int k){
        const auto& s=M11::Atlas[k];
        double a=FMath::DegreesToRadians(s.Latitude),b=FMath::DegreesToRadians(-s.Longitude);
        return FVector(FMath::Cos(a)*FMath::Cos(b),FMath::Cos(a)*FMath::Sin(b),FMath::Sin(a));
    };
    FVector eye=Q.LastEye/10000.;
    const double focus=X/FMath::Tan(FMath::DegreesToRadians(.5f*Q.Lens->FieldOfView));
    for(int i=0;i<6;++i){
        if(!Almanac::On(n.Online(),i))continue;
        for(int j=0;j<6;++j){
            if(!Almanac::On(n.Peers(i),j))continue;
            const bool trench=!Almanac::On(M11::Atlas[i].Peers,j);
            bool live=Almanac::On(n.Online(),j);
            if(live&&j<=i)continue;
            const C tint=live?(trench?Gold:Jade):(n.Convoy==j?Gold:A(White,.68f));
            V old(0,0);bool have=false;
            constexpr int samples=68;
            for(int k=0;k<=samples;++k){
                const double t=k/double(samples);
                const FVector normal=FMath::Lerp(unit(i),unit(j),t).GetSafeNormal();
                const FVector p=normal*(1+.074*FMath::Sin(UE_DOUBLE_PI*t));
                const FVector coord=Q.Lens->GetComponentRotation().UnrotateVector(p-eye);
                const bool front=((eye-p)|normal)>.007&&coord.X>0;
                if(!front){have=false;continue;}
                V loc(X+coord.Y*focus/coord.X,Y-coord.Z*focus/coord.X);
                if(loc.Y<117||loc.Y>D-153||loc.X>side-6||loc.X<205){have=false;continue;}
                if(have&&(live||k%7<4)){
                    Pen.Line(old,loc,A(Black,.782f),3.13f);
                    Pen.Line(old,loc,A(tint,live?.743f:.689f),live?1.74f:1.15f);
                }
                if((live||j==n.Convoy)&&FMath::Abs(t-FMath::Frac(Q.PlanetAge*.263f+.17f*i))<.0074f)diamond(loc.X,loc.Y,2.93f,Ivory,1.77f);
                old=loc;have=true;
            }
        }
    }
    for(int i=0;i<6;++i){
        if(Q.PinDepth[i]<.025f)continue;
        const V loc=V(X,Y)+Q.ScreenPins[i]*double(focus/1280.);
        if(loc.X>222&&loc.X<side-17&&loc.Y>135&&loc.Y<D-155)mPin(loc.X,loc.Y,Sat(Q.PinDepth[i]*8),i,i==n.Site);
    }
    label(PP_WORD("先遣前哨","Outposts"),44,y+33,26,Ivory,192,Title,0,true);
    label(PP_FORMAT("在线  %d / 6","Online   %d / 6",n.Audience()),45,y+84,16,Jade,182,Book,0,true);
    for(int i=0;i<6;++i){
        const float py=y+136+i*73;
        bool mark=n.Site==i;
        bool hover=hit(40,py-7,185,66,U::MeridianAct,M11::Focus,0,false,i);
        const C ink=Almanac::Hue(n,i);
        if(mark||hover){
            fade(35,py-6,206,63,A(ink,mark?.193f:.097f),true,false,7);
            line(36,py-6,36,py+56,ink,2);
        }
        label(Digits(i+1),48,py+4,14,ink,43,Mono,0,true);
        label(PortLog::Port(i),92,py,19,mark?Ivory:White,151,mark?Strong:Book,0,true);
        label(Almanac::Badge(n,i),93,py+31,14,ink,149,Book,0,true);
    }
    float base=Y+272;
    for(int j=0;j<3;++j){
        float px=41+61*j;
        const bool hot=hit(px,base,51,44,U::MeridianControl,j==1?PortLog::ResetPlot:PortLog::Lean,0,false,j-1);
        const C ink=hot?Gold:Ivory;
        if(j==1){circle(px+25,base+22,10,ink,1.24f);diamond(px+25,base+22,4,ink);}
        else mid(j?TEXT("−"):TEXT("+"),px+25,base+1,24,ink,40,Book);
        line(px+7,base+42,px+43,base+42,A(ink,.47f));
    }
    const TCHAR* tabs[]={PP_WORD("前哨","Station"),PP_WORD("载具","Fleet"),PP_WORD("研究","Lab"),PP_WORD("议程","Council"),PP_WORD("航路","Routes")};
    constexpr int order[]={0,1,4,2,3};
    for(int k=0;k<5;++k){
        int i=order[k];
        bool active=Q.FocusTab==i||(!i&&Q.FocusTab==5);
        float x=side+k*w*.20f;
        bool hover=hit(x,y+2,w*.20f,44,U::MeridianControl,PortLog::Desk,0,false,i);
        C color=active?Gold:hover?Ivory:Mute;
        mid(tabs[i],x+w*.1f,y+9,15,color,w*.20f-8,active?Strong:Book,true);
        line(x+5,y+47,x+w*.20f-6,y+47,A(color,active?.96f:.421f),active?2.23f:1.f);
        if(i==3&&((n.IsReady()&&!n.Completed())||(n.Completed()&&!n.Answered()&&n.Running==-1)))diamond(x+w*.20f-8,y+6,3,Jade);
    }
    const float top=y+78+(1-Ease(Q.SwitchAge*3.13f))*9;
    switch(Q.FocusTab){
        case 5:mCharter(side,top,w);break;
        case 1:mFleet(side,top,w);break;
        case 2:mResearch(side,top,w);break;
        case 4:mRoutes(side,top,w);break;
        case 3:mAtlas(side,top,w);break;
        default:mStation(side,top,w);break;
    }
    mRibbon();
    mFooter();
}
void Frame::mStation(float x,float y,float w){
    const auto& n=J.Planet;
    const int id=n.Site;
    auto& site=M11::Atlas[id];
    const bool online=Almanac::On(n.Online(),id);
    const bool expand=Almanac::On(n.Works,id);
    const bool up=Almanac::On(n.Boost,id);
    const bool failed=Almanac::On(n.Storm,id);
    const C color=Almanac::Hue(n,id);
    label(PortLog::Port(id),x,y,32,Ivory,w-101,Title,0,true);
    end(Almanac::Badge(n,id),x+w,y+13,17,color,125,Strong,true);
    label(PortLog::Region(id),x,y+64,17,color,w,Strong,0,true);
    label(FString::Printf(TEXT("%05.2f° %s   %06.2f° %s"),FMath::Abs(site.Latitude),site.Latitude>=0?TEXT("N"):TEXT("S"),
        FMath::Abs(site.Longitude),site.Longitude>=0?TEXT("E"):TEXT("W")),x,y+98,14,Mute,w,Mono,0,true);
    line(x,y+142,x+w,y+142,A(White,.224f));
    label(PP_FORMAT("登记居民  %d","Roster   %d",site.People),x,y+167,17,White,w*.53f,Strong);
    end(PP_FORMAT("输出   %s","Export   %s",PortLog::Goods(site.Makes)),x+w,y+167,16,Ivory,w*.45f,Book);
    const bool linked=n.Nearby(id);
    if(online){
        const int job=M11::Alliance(id);
        const auto& pact=M11::Coasts[job];
        const int logs=M11::Count(n.Finds&pact.Logs());
        const bool complete=n.JoinedWork(job);
        const bool ready=(pact.Mask()&n.Online())==pact.Mask();
        const auto heading=complete?PP_WORD("联合工程   /   直连","Partnership   /   Direct line"):
            PP_WORD("联合工程","Joint works");
        label(FString(heading)+TEXT("    ")+PortLog::Charter(job),x,y+213,16.7f,Ivory,w,Book,0,true);
        const C tone=complete?Jade:logs==2?Gold:White;
        const bool over=hit(x,y+260,w,48,U::MeridianControl,PortLog::Desk,0,false,5);
        fade(x,y+260,w,48,A(tone,over?.177f:.073f),true);
        line(x,y+260,x,y+308,tone,1.46f);
        const FString other=PortLog::Port(pact.Partner(id));
        label(other,x+16,y+271,16,over?Gold:tone,167,Strong);
        const auto state=complete?FString(ready?PP_WORD("直连已启用","Direct link live"):PP_WORD("等待通电","Paused")):
            PP_FORMAT("野外记录   %d / 2","Field notes   %d / 2",logs);
        end(state,x+w-41,y+273,15,tone,206,Book);
        diamond(x+w-17,y+283,over?5.f:3.f,tone,1.59f);
    }else{
        const TCHAR* story=!linked?PP_WORD("暂时收不到短波。舰钟必须沿已恢复的中继逐站授时。","Outside shortwave range. Pass the ship time along the relay chain to reach this coast."):
            failed?PP_WORD("中继失电。派工程队恢复供电，或亲自驾驶当地载具重启。","The relay is dark. Dispatch a crew or drive out to restart it."):
            PP_WORD("收到短波应答。可以借用当地相机校准中继，也可以让工程队明天到站。","A neighbour answers on shortwave. Align the relay using their camera or send a crew for tomorrow.");
        wrap(story,x,y+218,w,17.5f,White,1.52f);
    }
    FString peers=PP_WORD("相邻","Peers");
    for(int i=0;i<6;++i)if(Almanac::On(n.Peers(id),i))peers+=TEXT("    ")+FString(PortLog::Port(i));
    if(id==1&&linked){
        const bool dark=n.EclipsePhase()>=4&&!n.SecondLight();
        const FString status=!online?PP_WORD("等待授时   /   阵列未并网","Awaiting time sync  /  offline"):
            n.SecondLight()?PP_WORD("双星互补","Twin beams"):dark?PP_WORD("食季降载","In eclipse"):PP_WORD("轨道下行","Orbit link");
        label(status,x,y+326,15,dark?Gold:Mute,w*.51f,Book,0,true);
        if(online)end(PP_FORMAT("今日 %d  →  明日 %d","Today %d   /   next %d",n.Beam(),n.Beam(1)),x+w,y+326,15,Ivory,w*.55f,Book,true);
    }else label(peers,x,y+326,15,Mute,w,Book,0,true);
    if(!linked){
        const int hop=n.FirstHop(id);
        if(hop>=0){
            const auto& relay=M11::Atlas[hop];
            label(PP_WORD("可接入的下一站","Next reachable relay"),x,y+388,16,Mute,w,Book,0,true);
            label(PortLog::Port(hop),x,y+425,25,Ivory,w*.523f,Strong,0,true);
            end(PortLog::Craft(relay.Pilot),x+w,y+433,15,Gold,w*.48f,Book,true);
            button(x,y+510,w,57,PP_FORMAT("定位   /   %s","Locate   /   %s",PortLog::Port(hop)),
                U::MeridianControl,PortLog::PlotLink,Jade,true);
        }
        return;
    }
    if(online){
        mAction(x,y+381,w,45,up?PP_WORD("撤回优先专线","Release priority"):n.Lines(id)?PP_WORD("停止复航，改为优先生产","Replace route with priority"):PP_WORD("优先调度该站","Prioritise exports"),M11::Lead,0,Jade,false,up);
        FString title=expand?FString(PP_WORD("已扩建","Expanded")):PP_FORMAT("扩建    %s","Expand    %s",*PortLog::Cost(n.Price(M11::Develop)));
        mAction(x,y+442,w,45,title,M11::Develop,0,Gold);
    }else{
        label(PP_FORMAT("工程队    /    %s","Crew   /   %s",*PortLog::Cost(n.Price(M11::Dispatch))),x,y+383,15,Ivory,w);
        mAction(x,y+427,w,53,n.Convoy==id?PP_WORD("明日到达","Due next day"):PP_WORD("派出工程队    /    一天","Dispatch crew   /   1 day"),M11::Dispatch,0,Gold);
    }
    const int craft=online&&n.Took==id?n.Car.Frame:site.Pilot;
    FString field=PP_FORMAT("驾驶    %s","Pilot    %s",PortLog::Craft(craft));
    mAction(x,y+510,w,57,field,M11::Field,craft,Jade,true,true);
}
}
