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
        float aimY=Y-89;
        float gx=X+dx,gy=aimY+dy;
        C lock=J.Settled()?Green:hue;
        fade(0,D-182,W,182,A(Black,.91f),false,true);
        mid(burn?PP_WORD("主母线离线   /   写入最后航向","Bus offline   /   Burn to Eos"):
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
        // The secondary reticle is the predicted pointing direction if
        // the captain releases the controls now. It is not another target.
        const float restX=X+(J.StopYaw()-J.Yaw)*scale;
        const float restY=aimY-(J.StopPitch()-J.Pitch)*scale;
        if(FMath::Square(restX-X)+FMath::Square(restY-aimY)>118.f){
            line(X,aimY,restX,restY,A(Gold,.64f),1.18f);
            diamond(restX,restY,5.61f,Gold,1.58f);
        }
        if(J.Inside()&&!J.Settled())mid(PP_WORD("反推制动中","Braking to settle"),X,aimY+92,18,Gold,343,Strong,true);
        else if(J.Settled())mid(Q.Handheld?PP_WORD("已对准，长按「点火」","Aligned. Hold Burn."):PP_WORD("已对准，按住空格或点火键","Aligned. Hold Space or Burn."),X,aimY+92,18,Green,410,Strong,true);
        else mid(PP_FORMAT("偏差  %.1f°","Error  %.1f°",J.Error()),gx,gy+43,16,hue,217,Strong,true);
        const float x=48,y=D-447;
        const float yawImpulse=J.Rigid.Valve[0]-J.Rigid.Valve[1];
        const float pitchImpulse=.5f*(J.Rigid.Valve[4]+J.Rigid.Valve[5]-J.Rigid.Valve[2]-J.Rigid.Valve[3]);
        const bool acceleration=FMath::Max(FMath::Abs(yawImpulse),FMath::Abs(pitchImpulse))>.036f;
        const bool braking=yawImpulse*J.YawSpeed+pitchImpulse*J.PitchSpeed<-.048f;
        const bool coasting=FMath::Abs(J.YawSpeed)+FMath::Abs(J.PitchSpeed)>.12f;
        const C plume=braking?Gold:Jade;
        panel(x,y,289,307,plume,.769f);
        label(TEXT("RCS   /   12"),x+17,y+13,14,plume,119,Mono);
        end(braking?PP_WORD("反推制动","BRAKING"):acceleration?PP_WORD("姿态调节","FIRING"):coasting?
            PP_WORD("惯性转动","COAST"):PP_WORD("姿态保持","HOLD"),x+271,y+10,16,Ivory,137,Strong);
        line(x+16,y+42,x+271,y+42,A(Ivory,.27f));
        // Two small projections, both bow-up. Each wedge is the actual
        // exhaust direction. Each azimuth socket has its own valve.
        for(int view=0;view<2;++view){
            const float cx=x+76+view*136,cy=y+112;
            const float top=cy-49,tail=cy+46;
            for(int side:{-1,1}){
                const C c=A(Ivory,.73f);
                line(cx,top,cx+side*10,top+7,c);
                line(cx+side*10,top+7,cx+side*10,tail-13,c);
                line(cx+side*10,tail-13,cx+side*15,tail,c);
                line(cx+side*15,tail,cx,tail,c);
                line(cx+side*10,cy+15,cx+side*23,cy+26,A(Gold,.69f));
                line(cx+side*23,cy+26,cx+side*10,cy+20,A(Gold,.69f));
            }
            const float rate=view?J.PitchSpeed:J.YawSpeed;
            diamond(cx,cy,3.2f,plume);
            for(int pitchSide=0;pitchSide<2;++pitchSide){
                const int base=pitchSide?6:0;
                const float v=cy+(pitchSide?31.f:-36.f);
                for(int side:{-1,1}){
                    const int first=base+(view?(side==1?2:4):(side==1?1:0));
                    const float duty=view?(J.Rigid.Valve[first]+J.Rigid.Valve[first+1])*.5f:J.Rigid.Valve[first];
                    const C dye=duty>.02f?plume:A(White,.52f);
                    line(cx+side*10,v,cx+side*15,v,dye,2.98f);
                    if(duty>.01f){
                        const float ex=cx+side*(16+32*FMath::Sqrt(duty));
                        for(int sign:{-1,1})line(cx+side*16,v+4*sign,ex,v,A(dye,.93f),1.28f);
                        line(cx+side*16,v,ex,v,A(dye,.52f),2.7f);
                    }
                }
            }
            mid(view?PP_WORD("俯仰","Pitch"):PP_WORD("偏航","Yaw"),cx,y+167,15,Mute,105,Book);
            mid(FString::Printf(TEXT("%+.1f°/s"),rate),cx,y+191,17,Ivory,120,Strong);
            mid(Flow(view?J.Pitch:J.Yaw)+TEXT("°"),cx,y+217,14,plume,115,Book);
        }
        bar(x+17,y+250,254,5,J.Throttle*J.AvailableThrust(),hue,true);
        label(PP_WORD("主机推力","Main thrust"),x+18,y+267,15,Mute,154);
        end(Int(int(J.Throttle*J.AvailableThrust()*100))+TEXT("%"),x+269,y+264,17,hue,90,Strong);
        button(x,y-59,189,43,Q.PilotPlan?PP_WORD("V    舰背光学镜","V    Dorsal lens"):
            PP_WORD("V    测距重建","V    Hull scan"),U::PilotCamera,0,Gold);
        float xx=W-302;
        button(xx-143,D-197,131,50,PP_WORD("点火","Burn"),U::ManualBurn,0,J.Inside()?Green:hue,J.Inside());
        button(xx+73,D-256,65,50,Q.Handheld?TEXT("↑"):TEXT("W"),U::NavPad,0,hue,false,0,false,1);
        button(xx,D-197,65,50,Q.Handheld?TEXT("←"):TEXT("A"),U::NavPad,-1,hue);
        button(xx+73,D-197,65,50,Q.Handheld?TEXT("↓"):TEXT("S"),U::NavPad,0,hue,false,0,false,-1);
        button(xx+146,D-197,65,50,Q.Handheld?TEXT("→"):TEXT("D"),U::NavPad,1,hue);
        button(W-339,D-106,278,54,Q.TapAssist?PP_WORD("接管中","Automatic trim"):PP_WORD("按住辅助对准","Hold for assist"),U::Engage,0,hue,true,0,true);
        mid(Q.Handheld?PP_WORD("拖动让亮圈对准准星，再长按「点火」。","Drag to centre the ring, then hold Burn."):PP_WORD("WASD 或拖动转向，金色菱形预示松手后的朝向。","Steer with WASD or drag. Gold marks where you will stop."),X,D-107,19,Ivory,813,Strong,true);
        mid(Q.Handheld?PP_WORD("也可以长按右下方的辅助键，自动对准并点火。","Or hold the assist button to align and burn."):PP_WORD("对准后按住空格点火   /   按住 F 辅助驾驶","Hold Space to burn when aligned, or hold F for assist"),X,D-62,15,Jade,702,Book,true);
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
    label(check?PP_WORD("离坞前检查","Flight readiness"):route?PP_WORD("曙光航线","Course to Eos"):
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
        wrap(PP_WORD("目的地是埃吉尔的卫星曙光。赤道附近四季温和，河流终年不冻。","Our destination is Eos, a moon of Aegir. Its equatorial rivers stay ice-free throughout the year."),x,y+139,w,18,White);
        info(x,y+241,w,55,PP_WORD("任务目标","Mission"),PP_WORD("赤道温带","Temperate belt"),Jade);
        info(x,y+305,w,55,PP_WORD("预定轨道","Target orbit"),PP_WORD("赤道环绕","Equatorial"),Jade);
        info(x,y+369,w,55,PP_WORD("入轨条件","Insertion"),PP_WORD("主引擎反推制动","Braking burn"),Ivory);
        button(x,y+466,w,59,PP_WORD("上传预定航线","Upload flight plan"),U::Chart,0,Jade,true,.67f,true);
    }else if(safe){
        wrap(PP_WORD("推进舱已失压。最后一块电池能支持触地重启，前提是我现在停止运算。","The drive bay is vented. One cell can restart me at touchdown if I stop computing now."),x,y+138,w,18,White);
        for(int i=0;i<2;++i){
            const bool set=(J.Interlocks&(1<<i))!=0;float row=y+249+68*i;
            button(x,row,w,54,i?PP_WORD("保留复苏电池","Isolate revival cell"):PP_WORD("触地后重启主机","Arm impact restart"),U::SetLatch,i,set?Green:Amber,set);
        }
        label(J.Interlocks==3?PP_WORD("触地后自动执行。最后的指令留给我自己。","The last instruction is for myself."):PP_WORD("先闭合两条联锁。","Close both interlocks."),x,y+408,16,Mute,w);
        button(x,y+466,w,59,PP_WORD("按住关停主计算机","Hold to shut down"),J.Interlocks==3?U::Shutdown:0,0,Amber,true,1.29f,true);
    }else{
        wrap(PP_WORD("休眠舱已锁。值守程序能自行偏转碎石。如果护盾来不及回充，避让又超出权限，就叫醒我。","Berths sealed. Guidance can deflect debris. Wake me if the shield cannot recharge in time and a safe turn exceeds its authority."),x,y+138,w,18,White);
        info(x,y+247,w,57,PP_WORD("自主偏航上限","Auto turn limit"),PP_WORD("左右各 0.6°","±0.6°"),Jade,1.f);
        info(x,y+312,w,57,PP_WORD("唤醒条件","Wake trigger"),PP_WORD("双重风险持续 0.7 秒","Both risks for 0.7 s"),Amber);
        info(x,y+377,w,57,PP_WORD("主机功耗","Core load"),TEXT("0.8%"),Jade,.008f);
        button(x,y+466,w,59,PP_WORD("按住进入节能休眠","Hold to hibernate"),U::Standby,0,Jade,true,1.07f,true);
    }
}
void Frame::descent(){
    fade(0,0,W*.668f,D,A(Black,.936f),true);
    firstLight();
    logo(78,46,23,Jade);
    float x=93,y=Y-233;
    label(TEXT("WATCHDOG   /   GROUND CONTACT"),x,y,16,Jade,586,Mono,0,true);
    label(PP_WORD("触地自检","Impact diagnostics"),x-4,y+38,46,Ivory,787,Title,0,true);
    const auto point=J.Impact();
    const int lon=FMath::Abs(point.east);
    const FString position=FString::Printf(TEXT("%02d°%02d′ N   %03d°%02d′ %s"),point.north/60,point.north%60,lon/60,lon%60,point.east<0?TEXT("W"):TEXT("E"));
    label(point.Shelf()?PP_WORD("北境冰架","Northern shelf"):PP_WORD("高纬冰脊","Polar ridge"),x,y+116,17,Jade,174,Strong,0,true);
    end(position,x+486,y+116,16,Ivory,301,Mono,true);
    label(PP_WORD("制动失败，偏离赤道航线。","Braking failed. Equatorial orbit missed."),x,y+393,16,Amber,544,Book,0,true);
    const TCHAR* key[]={PP_WORD("主计算机","Primary computer"),PP_WORD("星舰推进","Engines"),PP_WORD("独立服务器","Server vault"),PP_WORD("生命信号","Biosignatures")};
    const TCHAR* value[]={PP_WORD("降级运行","Degraded"),PP_WORD("失去响应","Offline"),PP_WORD("未连接","Disconnected"),PP_WORD("仅 3 名幸存者","3 survivors")};
    for(int i=0;i<4;++i){
        float a=Sat(Tm*1.26f-.86f-i*1.031f);
        float by=y+171+54.f*i;
        label(key[i],x,by,19,A(White,a),214,Book,0,true);
        end(value[i],x+486,by-2,21,A(i==3?Green:i?Red:Amber,a),242,Strong,true);
        bar(x,by+39,486,1.62f,a,A(Mute,.66f));
    }
    if(Tm>6.81f){
        button(x,y+441,359,58,PP_WORD("接入复苏控制","Access revival controls"),U::Boot,0,Jade,true,0,true);
    }else button(x,y+441,161,44,PP_WORD("快进自检","Skip scan"),U::FastForward,0,White);
}


void Frame::space(){
    if(Q.Page==U::Router)return;
    corner(true);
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
    label(contactName(P::Link[gate]),x+18,y+108,17,White,266);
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
