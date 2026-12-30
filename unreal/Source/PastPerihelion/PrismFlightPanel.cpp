// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
namespace P7Draw {
void Frame::orbit(){
    if(J.PhaseId==P::Checklist){readiness();return;}
    if(J.PhaseId==P::Safing){reservePower();return;}
    if(!J.IsFlight()){orbitNotes();return;}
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
        const float x=39,y=D-405;
        const float yawImpulse=J.Rigid.Valve[0]-J.Rigid.Valve[1];
        const float pitchImpulse=.5f*(J.Rigid.Valve[4]+J.Rigid.Valve[5]-J.Rigid.Valve[2]-J.Rigid.Valve[3]);
        const bool acceleration=FMath::Max(FMath::Abs(yawImpulse),FMath::Abs(pitchImpulse))>.036f;
        const bool braking=yawImpulse*J.YawSpeed+pitchImpulse*J.PitchSpeed<-.048f;
        const bool coasting=FMath::Abs(J.YawSpeed)+FMath::Abs(J.PitchSpeed)>.12f;
        const C plume=braking?Gold:Jade;
        fade(0,y-61,407,405,A(Navy,.83f),true);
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
        fade(W-398,D-294,398,294,A(Navy,.68f),true,true);
        if(Q.Handheld){
            const float xx=W-301;
            button(xx-144,D-182,133,56,PP_WORD("点火","Burn"),U::ManualBurn,0,J.Inside()?Green:hue,J.Inside());
            button(xx+73,D-249,65,59,TEXT("↑"),U::NavPad,0,hue,false,0,false,1);
            button(xx,D-182,65,59,TEXT("←"),U::NavPad,-1,hue);
            button(xx+73,D-182,65,59,TEXT("↓"),U::NavPad,0,hue,false,0,false,-1);
            button(xx+146,D-182,65,59,TEXT("→"),U::NavPad,1,hue);
        }else{
            button(W-323,D-168,268,47,PP_WORD("空格    点火","Space    Burn"),U::ManualBurn,0,J.Inside()?Green:hue,J.Inside());
        }
        button(W-323,D-99,268,54,Q.TapAssist?PP_WORD("接管中","Automatic trim"):PP_WORD("按住辅助对准","Hold for assist"),U::Engage,0,hue,true,0,true);
        mid(Q.Handheld?PP_WORD("拖动转向，对准光圈后长按点火","Drag to steer. Hold Burn when aligned."):
            Q.ManualView?PP_WORD("独立镜头    /    中键回正    ·    菱形仍指示舰艏停点","Optics only    /    Middle click centres    ·    Diamond shows hull drift"):
            PP_WORD("WASD 或左拖转向    ·    右拖环视    ·    菱形为惯性停点","WASD or left drag steers  ·  Right drag looks  ·  Diamond predicts drift"),
            X,D-81,17,Ivory,759,Book,true);
        if(J.Attempt){
            panel(X-324,Y-139,648,278,Amber,.97f);
            mid(PP_WORD("惯性平台未锁定","No inertial lock"),X,Y-94,27,Ivory,551,Title);
            mid(Q.Handheld?PP_WORD("调用最后一份缓存重试。可长按右下方的辅助键。","Retry from the last buffer. Hold the assist button for help."):PP_WORD("调用最后一份缓存重试。按住 F 启用辅助。","Restore the last buffer. Hold F for assistance."),X,Y-28,17,White,579);
            button(X-172,Y+38,344,54,PP_WORD("重试修正","Repeat final burn"),U::RetryBurn,0,Amber,true,0,true);
        }
        return;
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
