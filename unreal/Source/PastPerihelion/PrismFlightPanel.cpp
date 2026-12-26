// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
namespace P7Draw {
void Frame::orbit(){
    corner();
    if(J.IsFlight()){
        const bool burn=J.Emergency();
        const C hue=burn?Amber:Jade;
        float scale=10.6f;
        float dx=FMath::Clamp((J.AimYaw()-J.Yaw)*scale,-334.f,334.f);
        float dy=FMath::Clamp((J.Pitch-J.AimPitch())*scale,-205.f,205.f);
        float aimY=Y-53;
        float gx=X+dx,gy=aimY+dy;
        C lock=J.Inside()?Green:hue;
        fade(0,D-182,W,182,A(Black,.91f),false,true);
        mid(burn?PP_WORD("发动机受损   /   写入最后航向","Drive failure   /   Burn to Eos"):
            PP_FORMAT("离坞试航     %02d   /   03","Departure trials     %02d   /   03",J.Track+1),
            X,39,25,Ivory,671,Title,true);
        if(burn){
            float left=FMath::Max(0.f,J.Deadline()-J.Seconds);
            mid(PP_FORMAT("余推力   %04.1f 秒","Thrust left   %04.1f s",left),X,86,18,Amber,450,Strong,true);
            bar(X-164,124,328,3,left/J.Deadline(),Red);
        }else{
            for(int i=0;i<3;++i)bar(X-112+i*78,92,68,4,i<J.Track?1.f:i==J.Track?J.Lock:.0f,hue);
        }
        // Attitude ladder is clipped to the viewport. The movable gate is an
        // angular error, not a waypoint glued to the hull.
        for(int sign:{-1,1}){
            float fx=X+sign*389;
            for(int i=-10;i<=10;++i){
                float y=aimY+18*i;
                if(i==0)continue;
                float v=i%5?8:23;
                line(fx,y,fx+v*sign,y,A(White,i%5?.36f:.65f));
                if(i%5==0)mid(Int(-i),fx+43*sign,y-9,13,Mute,35,Mono,true);
            }
            line(fx-sign*14,aimY,fx+sign*17,aimY,hue,2.21f);
            const float a=FMath::DegreesToRadians(J.Bank);
            line(X+sign*16,aimY+sign*16*FMath::Sin(a),X+sign*82*FMath::Cos(a),aimY+sign*82*FMath::Sin(a),A(White,.91f),1.8f);
        }
        for(int j=0;j<4;++j)arc(X,aimY,113,8+j*90,68+j*90,A(White,.253f),1.f,20);
        circle(X,aimY,5.6f,White,1.54f,18);plus(X,aimY,13,White,1.38f);
        if(!J.Inside()){
            line(X+.12f*dx,aimY+.12f*dy,X+.76f*dx,aimY+.76f*dy,A(lock,.676f));
            diamond(gx,gy,14.6f,lock,2.f);plus(gx,gy,4,lock);
        }
        for(int k=0;k<4;++k)arc(gx,gy,scale*J.Radius(),k*90+11,k*90+79,lock,2.67f,11);
        arc(X,aimY,55,0,360*J.Lock,Green,4.f,54);
        if(J.Inside())mid(Q.Handheld?PP_WORD("已对准，长按「点火」","Aligned. Hold Burn."):PP_WORD("已对准，按住空格或点火键","Aligned. Hold Space or Burn."),X,aimY+92,18,Green,410,Strong,true);
        else mid(PP_FORMAT("偏差  %.1f°","Error  %.1f°",J.Error()),gx,gy+43,16,hue,217,Strong,true);
        float x=50,y=D-296;
        panel(x,y,267,167,hue,.711f);
        label(burn?TEXT("NAV  /  INERTIAL"):TEXT("GEO  /  TRIM"),x+18,y+18,14,hue,231,Mono);
        label(PP_WORD("偏航角","Yaw"),x+18,y+51,16,White);end(Flow(J.Yaw)+TEXT("°"),x+248,y+51,16,hue,109,Mono);
        label(PP_WORD("俯仰角","Pitch"),x+18,y+81,16,White);end(Flow(J.Pitch)+TEXT("°"),x+248,y+81,16,hue,109,Mono);
        bar(x+18,y+126,232,6,J.Throttle,hue,true);
        label(PP_WORD("推力","Thrust"),x+18,y+138,14,Mute);end(Int(int(J.Throttle*100))+TEXT("%"),x+247,y+138,13,White,112,Mono);
        float xx=W-302;
        button(xx-143,D-197,131,50,PP_WORD("点火","Burn"),U::ManualBurn,0,J.Inside()?Green:hue,J.Inside());
        button(xx+73,D-256,65,50,Q.Handheld?TEXT("↑"):TEXT("W"),U::NavPad,0,hue,false,0,false,1);
        button(xx,D-197,65,50,Q.Handheld?TEXT("←"):TEXT("A"),U::NavPad,-1,hue);
        button(xx+73,D-197,65,50,Q.Handheld?TEXT("↓"):TEXT("S"),U::NavPad,0,hue,false,0,false,-1);
        button(xx+146,D-197,65,50,Q.Handheld?TEXT("→"):TEXT("D"),U::NavPad,1,hue);
        button(W-339,D-106,278,54,Q.TapAssist?PP_WORD("接管中","Automatic trim"):PP_WORD("按住辅助对准","Hold for assist"),U::Engage,0,hue,true,0,true);
        mid(Q.Handheld?PP_WORD("拖动让亮圈对准准星，再长按「点火」。","Drag to centre the ring, then hold Burn."):PP_WORD("用 WASD 或拖动对准亮圈，按住空格或点火键。","WASD or drag to centre the ring. Hold Space or Burn."),X,D-107,19,Ivory,813,Strong,true);
        mid(Q.Handheld?PP_WORD("也可以长按右下方的辅助键，自动对准并点火。","Or hold the assist button to align and burn."):PP_WORD("按住 F 可辅助对准并点火","Hold F to trim and burn automatically"),X,D-62,15,Jade,702,Book,true);
        if(J.Attempt){
            panel(X-324,Y-139,648,278,Amber,.97f);
            mid(PP_WORD("惯性平台未锁定","No inertial lock"),X,Y-94,27,Ivory,551,Title);
            mid(Q.Handheld?PP_WORD("调用最后一份缓存重试。可长按右下方的辅助键。","Retry from the last buffer. Hold the assist button for help."):PP_WORD("调用最后一份缓存重试。按住 F 启用辅助。","Restore the last buffer. Hold F for assistance."),X,Y-28,17,White,579);
            button(X-172,Y+38,344,54,PP_WORD("重试修正","Repeat final burn"),U::RetryBurn,0,Amber,true,0,true);
        }
        return;
    }
    float x=59.f-22*(1-FlyIn),y=Y-261;
    const bool check=J.PhaseId==P::Checklist,route=J.PhaseId==P::Destination,safe=J.PhaseId==P::Safing;
    float w=check?446:487;
    C tone=safe?Amber:Jade;
    panel(x,y,w,559,tone,.843f);
    x+=28;w-=56;
    label(check?TEXT("01   /   COMMISSIONING"):route?TEXT("02   /   DESTINATION"):safe?TEXT("04   /   LAST CELL"):TEXT("03   /   LOW POWER"),x,y+28,14,tone,w,Mono);
    label(check?PP_WORD("离坞前检查","Flight readiness"):route?PP_WORD("选择曙光落点","Landing site on Eos"):
        safe?PP_WORD("只够一次重启","One restart left"):PP_WORD("基础航控交接","Hand over to guidance"),x,y+58,31,Ivory,w,Title);
    line(x,y+114,x+w,y+114,Border);
    if(check){
        const TCHAR* labels[]={PP_WORD("结构与气密","Pressure hull"),PP_WORD("六组推进器","Propulsion"),PP_WORD("生命保障","Life support")};
        const TCHAR* note[]={PP_WORD("纵向桁架已锁止。舰长 503 米，四道主承力环闭合。","Spine locked. 503 metres from bow to stern. Four primary collars sealed."),
            PP_WORD("六组线圈已预热。脱离牵引后，须手动校准三个试航向量。","All six coils are warm. Clear the tugs and calibrate three vectors by hand."),
            PP_WORD("最后一班船员仍在岗。试航完毕后，我将依序封闭休眠区。","The last watch is still on duty. I will seal the berths after the flight test.")};
        for(int i=0;i<3;++i){
            float off=y+143+61.f*i;
            bool checked=(J.Marks&(1<<i))!=0;
            bool hot=hit(x,off,w,49,U::Inspect,i);
            rect(x,off,w,49,A(Jade,hot?.178f:i==J.Readout?.131f:.043f));
            label(Digits(i+1),x+14,off+13,15,hot?White:Mute,52,Mono);
            label(labels[i],x+59,off+10,18,White,w-147,Strong);
            end(checked?TEXT("OK"):PP_WORD("检查","Scan"),x+w-18,off+12,16,checked?Green:Amber,83,Strong);
            if(i==J.Readout)bar(x,off+48,w,2,1.f-Q.FeedbackTime,Jade);
        }
        wrap(J.Marks?note[J.Readout]:PP_WORD("我是星舰的主控智能。点击三项读数，接管手动试航。","I am Asteria's primary AI. Inspect all three systems to take control."),x,y+352,w,18,White);
        const int n=P::Bits(J.Marks);
        button(x,y+466,w,59,PP_FORMAT("接管试航     %d / 3","Begin trials     %d / 3",n),n==3?U::Depart:0,0,Jade,true,0,true);
        end(TEXT("A S T E R I A    /    0 7"),W-69,D-119,24,Ivory,471,Title,true);
        end(TEXT("GEO      35 786 KM      /      503 M"),W-69,D-61,16,Mute,471,Mono,true);
    }else if(route){
        wrap(PP_WORD("赤道狭带适合定居。北侧山脊更冷，轨道残骸的可回收量也更高。","The equatorial strip is habitable. The colder northern ridge offers more salvage."),x,y+139,w,18,White);
        for(int i=0;i<2;i++){
            float off=y+237+i*93;
            bool hot=hit(x,off,w,81,U::PickShore,i);
            C tint=i?Jade:Amber;
            rect(x,off,w,81,A(tint,J.Shore==i?.21f:hot?.129f:.041f));
            if(J.Shore==i)rect(x,off,3,81,tint);
            label(i?PP_WORD("赤道冰缘","Equatorial margin"):PP_WORD("北部断崖","Northern ledge"),x+18,off+12,19,tint,w-146,Strong);
            label(i?PP_WORD("＋8 kWh   ＋4 L   环境 ＋2°C","+8 kWh   +4 L   air +2°C"):PP_WORD("＋5 合金   便于前期抢修","+5 alloy for early repairs"),x+18,off+47,15,White,w-46);
            end(i?TEXT("00°18′ N"):TEXT("18°06′ N"),x+w-21,off+13,15,Mute,128,Mono);
        }
        button(x,y+466,w,59,PP_WORD("写入航向","Commit course"),U::Chart,0,Jade,true,.67f,true);
    }else if(safe){
        wrap(PP_WORD("推进舱已失压。最后一块电池能支持触地重启，前提是我现在停止运算。","The drive bay is vented. One cell can restart me at touchdown if I stop computing now."),x,y+138,w,18,White);
        for(int i=0;i<2;++i){
            const bool set=(J.Interlocks&(1<<i))!=0;float row=y+249+68*i;
            button(x,row,w,54,i?PP_WORD("保留复苏电池","Isolate revival cell"):PP_WORD("触地后重启主机","Arm impact restart"),U::SetLatch,i,set?Green:Amber,set);
        }
        label(J.Interlocks==3?PP_WORD("触地后自动执行。最后的指令留给我自己。","The last instruction is for myself."):PP_WORD("先闭合两条联锁。","Close both interlocks."),x,y+408,16,Mute,w);
        button(x,y+466,w,59,PP_WORD("按住关停主计算机","Hold to shut down"),J.Interlocks==3?U::Shutdown:0,0,Amber,true,1.29f,true);
    }else{
        wrap(PP_WORD("最后一只休眠舱已锁。基础系统会循着我留下的航向值守，直到曙光进入传感器。","The last berth has locked. Basic systems will keep my course until Eos enters sensor range."),x,y+138,w,18,White);
        info(x,y+247,w,57,PP_WORD("惯性航控","Guidance"),PP_WORD("已接管","Ready"),Jade,1.f);
        info(x,y+312,w,57,PP_WORD("唤醒条件","Wake trigger"),PP_WORD("护盾连续受击","Repeated hits"),Amber);
        info(x,y+377,w,57,PP_WORD("主机功耗","Core load"),TEXT("0.8%"),Jade,.008f);
        button(x,y+466,w,59,PP_WORD("按住进入节能休眠","Hold to hibernate"),U::Standby,0,Jade,true,1.07f,true);
    }
}
void Frame::descent(){
    fade(0,0,W*.668f,D,A(Black,.936f),true);
    corner();
    float x=93,y=Y-233;
    label(TEXT("WATCHDOG   /   GROUND CONTACT"),x,y,16,Jade,586,Mono,0,true);
    label(PP_WORD("我还在。","Still here."),x-4,y+42,56,Ivory,624,Title,0,true);
    const TCHAR* key[]={PP_WORD("主计算机","Primary computer"),PP_WORD("星舰推进","Engines"),PP_WORD("独立服务器","Server vault"),PP_WORD("生命信号","Biosignatures")};
    const TCHAR* value[]={PP_WORD("降级运行","Degraded"),PP_WORD("失去响应","Offline"),PP_WORD("未连接","Disconnected"),PP_WORD("仅 3 名幸存者","3 survivors")};
    for(int i=0;i<4;++i){
        float a=Sat(Tm*1.26f-.86f-i*1.031f);
        float by=y+171+54.f*i;
        label(key[i],x,by,19,A(White,a),214,Book,0,true);
        end(value[i],x+486,by-2,21,A(i==3?Green:i?Red:Amber,a),242,Strong,true);
        bar(x,by+39,486,1.62f,a,A(Mute,.66f));
    }
    if(Tm>4.31f){
        button(x,y+441,359,58,PP_WORD("接入复苏控制","Access revival controls"),U::Boot,0,Jade,true,0,true);
    }else button(x,y+441,161,44,PP_WORD("快进自检","Skip scan"),U::FastForward,0,White);
}


void Frame::space(){
    const bool alarm=J.PhaseId==P::AwakeCore;
    if(Q.Page==U::Router)return;
    corner(true);
    if(alarm){
        float x=55,y=Y-277;
        panel(x,y,411,588,Amber,.88f);
        label(TEXT("INTERRUPT    /    K12"),x+25,y+24,14,Amber,362,Mono);
        label(PP_WORD("碎石环入侵","Ring crossing"),x+25,y+56,29,Ivory,375,Title);
        int sector=P::RadarOrder[FMath::Clamp(J.Disarmed,0,3)];
        float cx=x+208,cy=y+274,r=137;
        for(int k=0;k<4;++k)circle(cx,cy,39+33*k,A(Jade,.22f),1,52);
        const float scan=FMath::Fmod(Time*57.f,360.f);
        arc(cx,cy,r,scan,scan+43,A(Amber,.617f),2.31f,28);
        for(int i=0;i<3;++i){
            float a=FMath::DegreesToRadians(i*120.f-60.f);
            line(cx,cy,cx+r*FMath::Sin(a),cy-r*FMath::Cos(a),A(White,.397f));
            arc(cx,cy,145,120*i-58,120*i+58,i==sector?Amber:A(Jade,.589f),i==sector?2.87f:1.31f,32);
            float f=FMath::DegreesToRadians(i*120.f);
            mid(Digits(i+1),cx+116*FMath::Sin(f),cy-116*FMath::Cos(f)-10,15,i==sector?Amber:White,40,Mono);
            if(i==sector){
                float d=90.f-38*FMath::Frac(Time*.541f);
                float dx=cx+FMath::Sin(f)*d,dy=cy-FMath::Cos(f)*d;
                for(int j=0;j<4;++j){
                    float px=dx+13*FMath::Cos(j*7.4f),py=dy+11*FMath::Sin(j*7.4f);
                    diamond(px,py,3.f+j*.63f,Red,1.76f);
                }
                circle(dx,dy,18.f+7.f*FMath::Sin(6.f*Time),Amber,1.4f,24);
            }
        }
        icon(11,cx,cy,13,White);
        mid(PP_FORMAT("将线圈切至亮起的扇区     %d / 4","Energise the pulsing sector     %d / 4",J.Disarmed),cx,y+448,16,White,366,Strong);
        for(int i=0;i<3;++i){
            auto text=PP_FORMAT("%d  区","Sector %d",i+1);
            button(x+24+124*i,y+502,114,56,text,U::FocusSector,i,i==sector?Amber:Jade,i==sector);
        }
        panel(W-348,D-177,292,126,Jade,.81f);
        label(PP_WORD("主控唤醒","Core awake"),W-327,D-159,22,White,228,Strong);
        label(PP_WORD("六个子系统正常","Six live links"),W-327,D-121,16,Jade,229);
        bar(W-326,D-87,245,5,(4-J.Disarmed)*.25f,Amber,true);
        return;
    }
    fade(0,D-224,W,224,A(Black,.86f),false,true);
    panel(41,108,305,132,Lilac);
    label(PP_WORD("棱镜空间","Prism space"),61,121,27,Ivory,276,Title);
    label(PP_FORMAT("通道   %02d / 06     %s","Links   %02d / 06     %s",P::Bits(S.Attuned),N::Grade(S.Computer())),61,175,16,Lilac,261);
    bar(62,214,258,4,float(P::Bits(S.Attuned))/6.f,Lilac,true);
    const int gate=Q.Gate;
    const bool done=S.Has(gate),ready=S.LinkReady(gate)==P::Accepted;
    float x=W-348,y=Y-161;
    C tone=done?Jade:ready?Amber:Red;
    panel(x,y,302,281,tone,.892f);
    label(TEXT("GATE   /   ")+Digits(gate+1),x+18,y+21,14,tone,242,Mono);
    label(N::Node(gate),x+18,y+53,26,Ivory,257,Title);
    label(N::Region(P::Link[gate]),x+18,y+108,17,White,266);
    label(done?PP_WORD("连接稳定","Stable"):ready?PP_FORMAT("接线消耗   %d kWh","Reconnect   %d kWh",P::GateCost[gate]):N::Denied(S.LinkReady(gate)),x+18,y+145,15,tone,265);
    if(done)button(x+18,y+203,266,53,PP_WORD("查看机房","View servers"),U::PickPage,U::Machine,Lilac,true);
    else if(Q.AtGate()&&ready)button(x+18,y+203,266,53,PP_WORD("开始接线","Patch link"),U::PickPage,U::Router,Jade,true,0,true);
    else button(x+18,y+203,266,53,ready?PP_WORD("前往通道","Walk to gate"):PP_WORD("标记前置工程","Show worksite"),U::InspectGate,gate,tone,true,0,true);
    for(int i=0;i<6;++i){
        C tint=S.Has(i)?Jade:S.LinkReady(i)==P::Accepted?Amber:Mute;
        button(X-452+i*152,D-122,142,60,Digits(i+1)+TEXT("  ")+N::Node(i),U::GoPortal,i,tint,i==gate);
    }
    mid(Q.Handheld?PP_WORD("轻触通道，沿光桥前往     /     指挥时钟暂停","Tap a gate to glide across the bridge     /     Time suspended"):PP_WORD("按 1 – 6 或点选通道自动前往     /     WASD 漫游     /     指挥时钟暂停","Select a gate or press 1–6 to glide there     /     WASD to roam     /     Time suspended"),X,D-43,16,White,1001);
    button(42,D-122,226,60,PP_WORD("返回冰原","Return to Eos"),U::LeaveCore,0,Ivory);
    if(S.Lina)button(W-274,D-122,222,60,PP_WORD("与林娜交谈","Talk to Lina"),U::Chat,0,Amber);
}
void Frame::facet(){
    float x=X-378,y=Y-267+17*(1-In);
    panel(x,y,756,534,Lilac,.933f);
    heading(x+34,y+25,688,FString(N::Node(Q.Gate))+PP_WORD("   /   恢复通道","   /   Reconnect"),TEXT("OPTICAL SWITCH   /   ")+Digits(Q.Gate+1),Lilac);
    mid(PP_WORD("从左向右校准。每次点击将本棱镜和右侧相邻棱镜顺时针转动 90°。","Work from left to right. Each tap turns a prism and its right neighbour by 90°."),X,y+130,16,White,683);
    for(int i=0;i<3;++i){
        float xx=X+194*(i-1),yy=y+282;
        int value=Q.Grid.Values[i],goal=Q.Grid.Goal[i];
        bool match=value==goal;
        bool hot=hit(xx-84,yy-89,168,197,U::TapNode,i);
        C c=match?Jade:hot?White:Lilac;
        circle(xx,yy,67,hot?White:A(c,.41f),1.6f);
        diamond(xx,yy,54,A(c,.539f));
        for(int j=0;j<4;++j){
            float f=j*PI*.5f;V v(FMath::Sin(f),-FMath::Cos(f));
            float m=xx+v.X*69,n=yy+v.Y*69;
            if(j==goal)diamond(m,n,8.41f,Amber,2.4f);else plus(m,n,4,A(White,.46f));
            if(j==value){
                line(xx,yy,m,n,c,3.17f);circle(m,n,4.31f,c,2.2f,16);
            }
        }
        mid(Int(i+1),xx,yy+84,18,c,56,Mono);circle(xx,yy,12,c,1.8f,17);
        if(i<2)line(xx+78,yy,xx+116,yy,A(Jade,match?.87f:.217f),2.2f);
    }
    button(x+37,y+434,127,57,PP_WORD("复位","Reset"),U::ResetNode,0,Mute);
    button(x+174,y+434,189,57,PP_WORD("辅助一步","Assist one step"),U::TipNode,0,Lilac);
    button(x+377,y+434,342,57,Q.Grid.Ready()?PP_FORMAT("接通   −%d kWh","Connect   −%d kWh",P::GateCost[Q.Gate]):
        PP_WORD("对准金色菱形","Align the gold marks"),Q.Grid.Ready()?U::Rebuild:0,0,Jade,true,.66f,true);
}
} // namespace P7Draw
