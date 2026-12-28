// SPDX-License-Identifier: MIT
#include "PrismPaint.h"

namespace P7Draw {
void Frame::perception()const{
    const float clock=Tm;
    const float vanish=1.f-Sat((clock-7.88f)*1.11f);
    const float first=Sat(clock*3.84f)*vanish;
    const C ink=A(Jade,first),ink2=A(Ivory,first);
    const float r=D*.331f;
    // A range display around the luminous scatter. Solid arcs are acquired
    // distances. Ticks are angular graduations, not a loading percentage.
    fade(0,0,W,194,A(Black,.713f*first));
    fade(0,D-232,W,232,A(Black,.89f*first),false,true);
    for(int i=0;i<4;++i){
        const float radius=r*(i+1)*.331f;
        for(int j=0;j<4;++j){
            float theta=j*90.f+12.f;
            arc(X,Y,radius,theta,theta+66,A(ink,i==2?.362f:.123f),1.07f,53);
        }
    }
    for(int j=0;j<120;++j){
        const float a=j*PI/60.f;
        float f=FMath::Cos(a),g=FMath::Sin(a),k=j%10?(j%5?4.f:11.f):21.f;
        line(X+f*(r+23),Y+g*(r+23),X+f*(r+23+k),Y+g*(r+23+k),A(ink,j%5?.369f:.87f),1.17f);
    }
    for(int j=0;j<3;++j){
        const float a=FMath::Frac(clock*.448f+j*.33f);
        float radius=11+a*r*1.48f;
        if(radius>26)circle(X,Y,radius,A(ink,.64f*FMath::Square(1-a)),1.49f,147);
    }
    float angle=-144.f+clock*92.f;
    for(int j=0;j<28;++j){
        float a=FMath::DegreesToRadians(angle-.71f*j);
        const float f=FMath::Cos(a),g=FMath::Sin(a);
        line(X+f*36,Y+g*36,X+f*r,Y+g*r,A(ink,(1.f-j/28.f)*(j?.061f:.749f)),j?2.94f:1.54f);
    }
    for(int i:{-1,1})for(int j:{-1,1}){
        float u=X+i*W*.402f,v=Y+j*D*.263f;
        line(u,v,u-28*i,v,A(ink,.78f),1.46f);line(u,v,u,v-17*j,A(ink,.78f),1.46f);
    }
    logo(73,68,27,ink);
    track(TEXT("A S T E R I A"),121,46,18,2.3f,ink2,Strong);
    label(TEXT("PRIMARY    /    07"),123,77,14,ink,281,Mono);
    end(TEXT("RX     01     /     GEO"),W-65,51,16,ink,351,Mono);
    end(FString::Printf(TEXT("T + %06.3f"),double(clock)),W-65,79,14,ink2,351,Mono);
    const TCHAR* states[]={PP_WORD("感知系统正在启动","Initializing perception systems"),
        PP_WORD("舰体结构已载入","Hull geometry loaded"),
        PP_WORD("光学信号已接通","Optical feeds online")};
    const int stage=clock<3.37f?0:clock<6.41f?1:2;
    mid(states[stage],X,D-138,30,ink2,802,Title,true);
    for(int k=0;k<3;++k){
        float pos=X-277+191*k;
        float progress=Sat((clock-(k==0?0:k==1?3.37f:6.41f))/(k==0?3.37f:k==1?3.04f:2.01f));
        line(pos,D-82,pos+173,D-82,A(ink,.22f));
        line(pos,D-82,pos+173*progress,D-82,k==2?ink2:ink,2.17f);
        mid(k==0?TEXT("RANGING"):k==1?TEXT("SURFACE"):TEXT("OPTICS"),pos+86,D-63,13,
            A(ink2,k>stage?.43f:.931f),166,Mono);
    }
    if(clock>.47f)button(W-245,D-91,188,44,Q.Handheld?PP_WORD("跳过接入","Skip"):PP_WORD("空格   跳过","Space   Skip"),U::SkipEcho,0,Mute);
}

void Frame::failures()const{
    // Untrusted telemetry is confined to the received image. Switches,
    // countdown and backup guidance are on the independent hardware layer.
    float fault=Q.SensorLoss;
    if(fault<.05f||J.Attempt)return;
    const float ux=W-320.f,uy=139.f;
    const int online=J.OnlineEngines();
    fade(ux-36,uy-38,356,263,A(Black,.718f),true,true);
    label(PP_WORD("推进通道","MAIN FEEDS"),ux,uy,15,White,159,Strong,0,true);
    end(FString::Printf(TEXT("0%d / 06"),online),W-54,uy,16,online>2?Gold:Red,106,Mono,true);
    for(int j=0;j<6;++j){
        float y=uy+36+24.2f*j;
        const float ratio=J.Engine(j);
        const C color=ratio>.01f?Jade:Red;
        label(TEXT("M")+Int(j+1),ux,y,14,color,40,Mono,0,true);
        for(int k=0;k<13;++k){
            float height=ratio>.01f?4.73f+FMath::Sin(k*.57f+Q.PlaneAge*3+j)*2.51f+
                 J.Throttle*4.1f:2.f;
            rect(ux+49.f+k*10.5f,y+8.f-height*.5f,8.25f,height,A(color,ratio>.01f?.794f:.435f));
        }
        end(ratio>.01f?PP_WORD("可用","READY"):PP_WORD("失联","LOST"),W-53,y,14,color,71,Strong,true);
    }
    if(Q.ImpactAge<1.62f){
        C c=A(Amber,Sat((1.62f-Q.ImpactAge)*2.8f));
        mid(PP_FORMAT("上甲板撞击   /   %02d","DORSAL IMPACT   /   %02d",Q.LastCollision+1),
            X,D-207,17,c,470,Strong,true);
    }
    if(fault>.28f){
        int tick=FMath::FloorToInt(Q.PlaneAge*6.f);
        for(int j=0;j<4;++j){
            float x=ux+9,y=uy+203.f+18.f*j;
            FString packet=FString::Printf(TEXT("%03X   %s   %04X  __  %s"),
                ((tick*41+137*j)&4095),j<2?TEXT("CRC"):TEXT("RX "),((tick*17+966*j)&65535),
                j%2?TEXT("?8 / .."):TEXT("1F / --"));
            label(packet,x,y,12.5f,A(Amber,fault*.81f),259,Mono,0,true);
        }
    }
}
void Frame::firstLight()const{
    // Teach the real resource strip in its normal left-to-right order.
    const TCHAR* names[]={PP_WORD("储电","Charge"),PP_WORD("舱温","Cabin"),PP_WORD("饮水","Water"),
        PP_WORD("口粮","Meals"),PP_WORD("合金","Alloy"),PP_WORD("信任","Trust"),PP_WORD("线程","Threads")};
    const FString values[]={Int(int(S.Charge))+TEXT(" kWh"),F(S.Temp)+TEXT("°C"),F(S.Water)+TEXT(" L"),F(S.Meals),Int(int(S.Metal)),Int(int(S.Trust))+TEXT("%"),Int(S.Threads())+TEXT(" / ")+Int(S.Capacity())};
    const int symbol[]={0,2,1,3,4,8,5};
    const float cell=(W-305)/7;
    const int chosen=FMath::Clamp(int((Tm-.33f)*1.07f),0,6);
    fade(0,0,W,183,A(Black,.83f));
    for(int i=0;i<7;++i){
        const float x=198+cell*i;
        float a=Sat((Tm-.33f-i*.9345f)*4.1f);
        C c=i==chosen?Gold:A(Jade,.92f);
        icon(symbol[i],x+24,44,12,A(c,.4f+.6f*a));
        label(names[i],x+48,12,14,A(White,.36f+.64f*a),cell-54);
        label(a>.51f?values[i]:FString(TEXT("-- / --")),x+46,36,19,a>.51f?c:Mute,cell-50,Strong);
        line(x+6,78,x+cell-5,78,A(c,i==chosen?.85f:.28f),i==chosen?2.36f:1.05f);
    }
    const TCHAR* tip[]={PP_WORD("备用电池接管主机","Reserve cell connected"),
        PP_WORD("维生系统正在恢复供暖","Life support is restoring heat"),
        PP_WORD("净水回路已隔离","Water circuit isolated"),
        PP_WORD("已读取应急口粮余量","Emergency stores counted"),
        PP_WORD("合金用于修复断裂的管线","Alloy repairs broken connections"),
        PP_WORD("船员是否愿意值班取决于信任","Trust keeps the crew on watch"),
        PP_WORD("一个线程只能接管一台维修机","One free thread can take one repair unit")};
    mid(tip[chosen],X,106,17.4f,Gold,W*.72f,Strong,true);
}

FString Frame::contactName(int id)const{
    return N::Contact(J,id);
}
void Frame::sensors()const{
    if(Q.Remote>=0||Q.Page||S.Command)return;
    if(Q.Follow>=0||Q.FlightCamera){
        if(!Q.DirectSource)return;
        const int source=Q.FlightCamera?P::Units:Q.Follow;
        const P::OpticalSource* current=nullptr;
        for(int i=0;i<Q.Feeds;++i)if(Q.FeedsNow[i].Actor==source){current=&Q.FeedsNow[i];break;}
        if(!current)return;
        // Registration on the actual acquired feed, including the pilot's
        // drone. Its range is the weather- and power-limited survey radius.
        const float r=FMath::Min(D*.196f,W*.171f);
        const C ink=Q.FlightCamera?Ivory:Jade;
        const float light=.81f-.28f*Q.SensorLoss;
        for(float dx:{-1.f,1.f})for(float dy:{-1.f,1.f}){
            float u=X+dx*r*1.42f,v=Y+dy*r;
            line(u,v,u-dx*19,v,A(ink,light),1.38f);
            line(u,v,u,v-dy*13,A(ink,light),1.38f);
            line(u+dx*4,v-dy*5,u+dx*4,v-dy*9,A(Ivory,light),1.2f);
        }
        for(int j=0;j<4;++j)arc(X,Y,12.f,j*90+16,j*90+74,A(ink,.62f),1.31f,14);
        plus(X,Y,3.f,A(Ivory,.89f),1.31f);
        const FString device=Q.FlightCamera?FString(PP_WORD("无人机","DRONE")):
            (source>=P::Rook?FString(PP_WORD("车载","ROVER"))+TEXT(" ")+Digits(source-P::Rook+1):
                FString(PP_WORD("头盔","HELMET"))+TEXT(" ")+Digits(source+1));
        const float top=Y-r-5;
        mid(device+PP_FORMAT("    /    勘察半径  %d m","    /    SCAN  %d m",FMath::RoundToInt(current->Radius)),
            X,top-18,15,ink,334,Strong,true);
        const float quality=J.Optics.Strength(S);
        for(int j=0;j<9;++j){
            float left=X+(j-4)*12.f;
            line(left-4,top+5,left+4,top+5,A(ink,quality*9.f>j?.91f:.21f),1.93f);
        }
        return;
    }
    const float x=X,y=D-155;
    if(S.AirTime>0||Q.Selected>=0||Q.ToastTime>0)return;
    C c=J.Optics.Stable(S)?Jade:Gold;
    FString text=Q.RelayPending()?PP_WORD("派船员前往配电区，手动合闸。","Send a crew member to close the breaker at the switchyard."):
        J.Optics.Current(S)&&!J.Optics.Stable(S)?PP_WORD("电压波动   /   接通棱镜中的电力母线","Voltage unstable   /   Link Power in the Prism"):
        !J.Optics.Stable(S)?PP_WORD("应急供电   /   派船员恢复发电机","Reserve power   /   Send crew to restart the generator"):
        PP_FORMAT("在线镜头 %02d     /     细节来自实时画面，网格为测绘记录","%02d live feeds     /     Colour is live. Grid shows surveyed terrain.",Q.Feeds);
    mid(text,x,y,16.1f,c,W-800,Strong,true);
}

void Frame::surveyOrder(float x,float y,bool breaker){
    const int id=Q.Selected,crew=Q.Unit;
    const auto& unit=S.A[crew];
    const C c=breaker?Amber:Jade;
    const float v=y+239;
    wrap(breaker?PP_WORD("发电机已经装好。派一名船员到现场检查绝缘并手动合闸。机器人无法解除机械闭锁。",
        "The generator is in place. A crew member must check the insulation and close its mechanical breaker in person."):
        PP_WORD("轨道测高仪只记录了这片区域的轮廓。派人或维修机传回画面，确认现场能用的设备。勘察不消耗合金。",
        "Only a contour is on file. Send a helmet or a repair camera to identify the site. A survey uses no alloy."),
        x,y+101,360,16.4f,White,1.48f);
    label(breaker?PP_WORD("合闸人员","Breaker crew"):PP_WORD("选择勘察单位","Choose surveyor"),x,y+194,17,c,214,Strong);
    for(int i=0;i<P::Units;++i){
        float left=x+62*i;
        bool mobile=S.Running(i)&&!(i<3&&i!=S.First&&!S.Intact(P::Passage))&&(!breaker||i<3);
        bool hot=hit(left,v,54,56,U::PickUnit,i);
        portrait(i,left+1,v+1,52,mobile?1.f:.19f);
        if(hot||i==crew)rim(left,v,54,54,i==crew?Gold:Jade,2.06f);
        if(S.A[i].Duty||(i==P::Pilot&&S.AirTime))rect(left+38,v+38,9,9,Amber);
    }
    label(FString(N::Name(crew))+TEXT("   ·   ")+N::Job(crew),x,y+315,17,White,246,Strong);
    end(S.Running(crew)?N::Process(unit.Duty):PP_WORD("离线","Offline"),x+359,y+315,16,Mute,103);
    auto can=breaker&&!P::ValidHuman(crew)?P::NoCrew:P::CanScout(S,crew,id);
    if(unit.Duty!=P::Idle){
        const float hours=(unit.Duty==P::Return?unit.Home:unit.Out)/6.f;
        label(PP_FORMAT("预计 %.1f h    /    %s","ETA %.1f h    /    %s",hours,*contactName(unit.Target)),x,y+359,16,c,354);
        button(x,y+416,172,56,PP_WORD("切入镜头","Open feed"),U::FocusAgent,crew,Jade,true,0,true);
        button(x+189,y+416,172,56,PP_WORD("召回","Recall"),U::Recall,crew,Amber);
    }else{
        if(can==P::Accepted){
            label(PP_FORMAT("单程 %.1f h    /    现场停留 10 min","One way %.1f h    /    Inspect for 10 min",S.Travel(crew,id)/6.f),x,y+358,15,White,355);
        }else label(breaker&&!P::ValidHuman(crew)?FString(PP_WORD("请选一名已苏醒的船员","Select an awake crew member")):
            N::Denied(can),x,y+358,15,Amber,358);
        button(x,y+407,360,58,breaker?PP_WORD("派员合闸","Send breaker crew"):PP_WORD("勘察并返航","Survey and return"),
            can==P::Accepted?U::ScanSector:U::Nothing,0,can==P::Accepted?Jade:Mute,can==P::Accepted,0,true);
    }
    if(!breaker&&S.A[P::Pilot].Awake){
        button(x,y+492,360,47,PP_WORD("驾驶员放飞无人机","Send the pilot's drone"),U::Drone,id,Blue);
    }
    label(PP_WORD("接收范围随供电和天气变化","Range depends on power and weather"),x,y+565,14.3f,Mute,360);
}
}
