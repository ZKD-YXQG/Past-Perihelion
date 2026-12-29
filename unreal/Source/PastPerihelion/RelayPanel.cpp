// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "RelayTable.h"
#include "RelayCanopy.h"

namespace P7Draw {
namespace CheckArt {
constexpr float Left=68.f,Span=334.f;
const C Foam(.398f,.944f,.817f),Porcelain(.946f,.903f,.773f),Lead(.448f,.593f,.624f),Peach(.997f,.521f,.253f);
const C Deep(.0015f,.0065f,.011f);
}
using namespace CheckArt;

// An illuminated key on a single baseline. Keyboard, mouse, touch and
// controller register the same logical rectangle and the same hold time.
void Frame::rail(float x,float y,float w,FString text,int op,int arg,C ink,float hold,bool keyboard)const{
    const bool hover=hit(x-3,y-4,w+6,62,op,arg,hold,keyboard);
    float f=hover?Ease(Q.HoverAge/.172f):0.f;
    const bool active=op&&Q.Down.Op==op&&Q.Down.Arg==arg;
    const float amount=active&&hold>0?Sat(Q.HoldTime/hold):0.f;
    const C col=op?FMath::Lerp(ink,White,f*.54f):Mute;
    const float r=active?15.5f:17.5f+f;
    const float bx=x+20,by=y+24;
    fade(x-3,y-3,w,55,A(col,op?.041f+f*.109f:.015f),true);
    circle(bx,by,r,A(col,.53f),1.26f);
    if(op)arc(bx,by,r+4.f,-90,-90+360*(amount>0?amount:.077f+.077f*f),col,2.7f);
    if(Q.Handheld)diamond(bx,by,5.f,col,1.46f);
    else mid(TEXT("F"),bx,by-11.f,17.f,col,26,Mono);
    label(text,x+56+(active?1.f:0),y+11.f,19,op?Porcelain:Mute,w-103,Strong,0,true);
    const float x1=x+w-13+5*f;
    line(x1-7,by-6,x1,by,col,1.6f);line(x1,by,x1-7,by+6,col,1.6f);
    line(x1-23-f*8,by,x1-1,by,A(col,.8f),1.2f);
    line(x,y+56,x+w,y+56,A(col,.25f));
    line(x,y+56,x+w*(amount>0?amount:.139f+.861f*f),y+56,col,1.67f);
}

void Frame::stationGlyph(int i,float x,float y,C ink,float a)const{
    if(i==0){
        // A sealed bulkhead, two hatches and an axial pressure register.
        Pen.Orbit(V(x-5,y),7.4f,12.f,0,91,269,ink,1.54f);
        Pen.Orbit(V(x+5,y),7.4f,12.f,0,0,360,ink,1.5f);
        line(x-5,y-12,x+5,y-12,ink,1.57f);line(x-5,y+12,x+5,y+12,ink,1.57f);
        line(x-11,y+.4f,x+2,y+.4f,ink,1.5f);
        line(x+5,y-4,x+5,y+4,ink,1.67f);
        if(a>0)Pen.Orbit(V(x-5+10*FMath::Frac(Time*.72f),y),7.4f,12.f,0,0,360,A(ink,a*.65f),1.35f);
    }else if(i==1){
        for(int sign:{-1,1}){
            line(x+12,y+sign*12.f,x-5,y+sign*5.f,ink,1.5f);
            line(x-5,y+sign*5.f,x-11,y+sign*5.f,ink,1.5f);
            line(x+11,y+sign*8.f,x+11,y+sign*3.6f,ink,1.5f);
        }
        line(x-10,y-5,x-10,y+5,ink,1.5f);
        line(x-5,y-5,x-5,y+5,ink,1.5f);
        line(x+.6f,y,x+13+a*3*FMath::Sin(Time*13.f),y,ink,1.76f);
    }else{
        arc(x,y+3,9.6f,-27,207,ink,1.55f);
        line(x-8.55f,y-1.41f,x,y-14,ink,1.55f);
        line(x+8.55f,y-1.41f,x,y-14,ink,1.55f);
        arc(x,y+3,5.6f,92,156,ink,1.54f);
        if(a>0)circle(x,y+3,2+a*FMath::Abs(2*FMath::Sin(Time*4)),A(ink,.78f));
    }
}

void Frame::readiness(){
    const auto& test=J.Console;
    const int current=test.Running,n=P::Bits(J.Marks),next=test.Next(J.Marks);
    const bool active=current>=0;
    const float x=Left,y=Y-292,w=Span,t=test.Time();
    const C tone=current==1?Gold:Foam;
    const float entry=Ease((Tm-8.76f)/.54f);
    fade(0,0,FMath::Max(748.f,.47f*W),D,A(Deep,.99f),true);
    fade(0,0,603,D,A(Deep,.942f),true);
    fade(148,0,398,D,A(Deep,.52f),true);
    fade(0,D-262,W,262,A(Deep,.901f),false,true);
    corner();
    label(TEXT("01    /    PRE-FLIGHT"),x,y,14,tone,w,Mono,0,true);
    label(PP_WORD("离坞前检查","Preflight checks"),x-2,y+36,39,Porcelain,w+54,Title,0,true);
    line(x,y+111,x+w,y+111,A(Lead,.356f));
    line(x,y+111,x+w*(n+test.Frac()*(active&&!(J.Marks&(1<<current))))/3.f,y+111,tone,2);
    const TCHAR* labels[]={PP_WORD("结构与气密","Pressure hull"),PP_WORD("推进与偏转","Drive & deflection"),PP_WORD("生命保障","Life support")};
    for(int i=0;i<3;++i){
        float row=y+142+64*i;
        const bool chosen=current==i,done=(J.Marks&(1<<i))!=0;
        const bool hover=hit(x-7,row-6,w+14,61,!active?U::Inspect:0,i);
        const float emphasis=chosen?1.f:hover?Ease(Q.HoverAge/.137f):0;
        const C c=chosen?tone:hover?White:done?Foam:Lead;
        const float off=4.3f*emphasis+9*(1.-entry);
        if(chosen||hover){
            fade(x-3,row-5,w+16,56,A(c,.106f*emphasis),true);
            line(x-7,row+13,x-7,row+32,c,2.1f);
        }
        stationGlyph(i,x+16+off,row+21,c,emphasis);
        label(labels[i],x+52+off,row+8,20,active&&!chosen?Lead:Porcelain,w-154,chosen?Strong:Book,0,true);
        const float ux=x+w-4;
        if(chosen){
            arc(ux-58,row+23,6,-90,-90+test.Frac()*360,c,1.83f);
            end(FString::Printf(TEXT("%02d%%"),FMath::FloorToInt(test.Frac()*100)),ux,row+13,15,c,56,Mono,true);
        }else if(done&&!hover){
            line(ux-16,row+23,ux-10,row+28,c,1.9f);line(ux-10,row+28,ux+1,row+15,c,1.9f);
        }else if(hover||Q.Handheld){
            end(done?PP_WORD("回看","Repeat"):PP_WORD("检查","Run"),ux,row+10,16,c,79,Strong,true);
        }else end(Digits(i+1),ux,row+11,16,c,80,Mono,true);
    }
    line(x,y+343,x+w,y+343,A(Lead,.264f));
    if(active){
        const int progress=current==0?test.Sealed():current==2?test.LivePlant():
            int(t>=PP7::Commissioning::Check::Coil(5)+.415f)+int(t>=6.27f)+int(t>=8.27f);
        const int total=current==0?9:current==2?4:3;
        mid(Int(progress)+TEXT(" / ")+Int(total),x+w-34,y+366,16,tone,67,Mono);
        label(current==0?PP_WORD("分段保压","Pressure hold"):current==1?PP_WORD("无载试车","Unloaded run"):PP_WORD("维生回路","Life support loop"),
              x,y+363,19,White,w-79,Strong,0,true);
        for(int i=0;i<3;++i){
            const int index=current==0?i*3:current==2?(i==0?0:i+1):i;
            const int past=current==0?index+3:current==2?(i==0?2:index+1):index+1;
            const bool done=progress>=past,running=progress>=index&&!done;
            const auto color=done?Foam:running?Porcelain:A(Lead,.78f);
            const float yy=y+409+i*34;
            const TCHAR* air[]={PP_WORD("储水与净化","Water and filters"),PP_WORD("双侧气体处理","Air processors"),PP_WORD("培养室温控","Nursery climate")};
            const TCHAR* drive[]={PP_WORD("六组主机","Six primary drives"),PP_WORD("十二个姿控喷口","Twelve trim jets"),PP_WORD("偏转场闭合","Deflection field")};
            const TCHAR* hold[]={PP_WORD("动力与配电","Drive and power"),PP_WORD("休眠与生态","Cryo and habitat"),PP_WORD("船坞与舰桥","Hangar and bridge")};
            if(done){line(x+1,yy+10,x+5,yy+14,color,1.48f);line(x+5,yy+14,x+13,yy+5,color,1.48f);}
            else if(running)arc(x+7,yy+10,5,t*242,t*242+234,tone,1.54f);
            else circle(x+7,yy+10,3,A(color,.58f));
            label(current==0?hold[i]:current==1?drive[i]:air[i],x+29,yy,15.4f,color,w-98,Book,0,true);
            end(done?TEXT("OK"):running?TEXT("..."):TEXT("—"),x+w-8,yy,15,color,42,Mono);
        }
        for(int i=0;i<64;++i){
            const float h=5+9*FMath::Exp(-.022f*FMath::Square(i-test.Frac()*64.f));
            rect(x+i*w/64,y+553-h*.5f,2.f,h,i<test.Frac()*64?tone:A(tone,.2f));
        }
        scans(current);
    }else{
        const bool ok=J.ReadyForDeparture();
        const TCHAR* status[]={PP_WORD("九段密封完好","All nine sections sealed"),PP_WORD("推力及偏转正常","Drives and field nominal"),PP_WORD("双侧循环稳定","Both loops stable")};
        label(ok?PP_WORD("准许离坞","Cleared for departure"):n?status[J.Readout]:PP_WORD("等待指令","Awaiting command"),
            x,y+371,20,n?Foam:Porcelain,w+27,Strong,0,true);
        wrap(ok?PP_WORD("牵引锁已释放。接管姿态控制，完成三次定向。","Tow locks released. Take the helm for three attitude trials."):
             n?PP_WORD("选择下一项检查，或点按已完成的项目回看。","Continue, or select a completed test to replay it."):
               PP_WORD("选择一套系统。我会调出对应的舰体剖面和传感器读数。","Choose a system to inspect the hull and read its sensors."),
             x,y+417,w+16,16,Lead,1.68f);
        rail(x,y+517,w,ok?PP_WORD("接管试航","Begin trials"):PP_FORMAT("检查%s","Test %s",labels[next]),ok?U::Depart:U::Inspect,ok?0:next,ok?Gold:Foam);
        const float ox=W-80;
        end(TEXT("ASTERIA    /    07"),ox,D-143,14,Foam,330,Mono,true);
        end(PP_WORD("地球同步轨道","Geosynchronous orbit"),ox,D-112,21,Porcelain,390,Title,true);
        end(TEXT("35 786 km    ·    503 m"),ox,D-70,15,Lead,370,Mono,true);
    }
}

void Frame::scans(int row){
    const auto& test=J.Console;
    const float t=test.Time();
    const float f=PP7::Commissioning::Envelope(t,.87f,float(PP7::Commissioning::Duration[row])-.77f,.376f,.287f);
    if(!Q.Vessel||f<.01f)return;
    const float cx=X+198.f;
    auto* player=Cast<APlayerController>(Q.GetController());
    auto locate=[&](FVector v,V& pos){
        if(!player||!player->ProjectWorldLocationToScreen(Q.Vessel->GetActorTransform().TransformPosition(100.*v),pos,true))return false;
        pos/=K;
        return pos.X>Left+Span+31&&pos.X<W-20&&pos.Y>86&&pos.Y<D-53;
    };
    auto focus=[&](V p,C tone,float r,bool selected){
        const float dt=selected?Time*64:18;
        circle(p.X,p.Y,r+1,A(Black,.564f*f),3.5f);
        for(int i=0;i<3;i++)arc(p.X,p.Y,r,dt+i*120,dt+86+i*120,A(tone,f),selected?2.3f:1.38f);
        if(selected)circle(p.X,p.Y,r+8+3*FMath::Sin(Time*5.f),A(tone,.33f*f));
        diamond(p.X,p.Y,2.7f,A(tone,.96f*f));
    };
    auto connect=[&](V p,V anchor,C c,float radius){
        float sgn=anchor.Y<p.Y?-1:1;
        float dx=anchor.X-p.X;
        float d=FMath::Min(FMath::Abs(dx),FMath::Abs(anchor.Y-p.Y)*.51f);
        V elbow(p.X,anchor.Y-d*sgn);
        if((elbow.Y-p.Y)*sgn>radius+4){
            line(p.X,p.Y+sgn*(radius+3),elbow.X,elbow.Y,A(c,.59f*f));
            line(elbow.X,elbow.Y,anchor.X,anchor.Y,A(c,.59f*f));
        }
    };
    if(row==0){
        // Read actual welded bulkhead stations. Labels progress in the same
        // physical direction as the test, even with mirrored camera handedness.
        const float along=FMath::Clamp((t-1.03f)/.492f,.0f,8.f);
        const int station=FMath::FloorToInt(along);
        const float span=FMath::Min(929.f,W-578.f);
        const float y=Y-243;
        fade(cx-span*.58f,y-81,span*1.16f,174,A(Black,.64f*f));
        for(int i=0;i<9;++i){
            const auto& band=P10::Hull[i];
            const float ss=test.Seal(i);
            const float x=cx+span*(.5f-(i+.5f)/9.f);
            const C color=ss>=1?Foam:ss<=0?Lead:Gold;
            const bool now=station==i;
            V p;
            if(locate({(band.A+band.B)*.5,-14.,12.9},p)){
                connect(p,{x,y+68},color,7);
                focus(p,color,now?11:6.7f,now);
            }
            mid(band.Id,x,y,15,A(now?White:color,f),78,Mono,true);
            mid(ss==1?FString::Printf(TEXT("%.2f"),PP7::Commissioning::Check::Leak(i)):
                ss>0?TEXT("..."):TEXT("—"),x,y+27,18,A(color,f),75,Mono,true);
            line(x-26,y+59,x+26,y+59,A(Lead,.381f*f));
            if(ss>0)line(x-26,y+59,x-26+52*ss,y+59,A(color,f),2);
        }
        const auto& part=P10::Hull[station];
        const FString key=FString(En?part.En:part.Zh)+PP_FORMAT("    /    %d 舱室    %d 道密封门","    /    %d rooms    %d closures",part.Rooms,part.Doors);
        mid(key,cx,D-147,22,A(Porcelain,f),796,Strong,true);
        mid(PP_WORD("试压差 4.8 kPa     ·     允许压降小于 1 Pa/min","Test differential 4.8 kPa     /     Pressure drop below 1 Pa/min"),
            cx,D-98,16,A(Foam,f),745,Book,true);
    }else if(row==1){
        const float acc=PP7::Commissioning::Step(3.64f,4.75f,t);
        const bool trim=t>=4.2f&&t<6.3f;
        const bool shield=t>=6.3f;
        if(t<4.2f){
            for(int i=0;i<6;++i){
                const auto& socket=P::Prop::Main[i];
                V p,mark;
                if(!locate({socket.X,socket.Y,socket.Z},p))continue;
                if(!locate({socket.X,socket.Y,socket.Z+socket.Radius},mark))continue;
                const C c=test.Main(i)>.041f?Foam:Lead;
                const float radius=FMath::Clamp(float(V::Distance(mark,p)),15.f,109.f);
                const float light=1.f-acc;
                for(int k=0;k<4;++k)arc(p.X,p.Y,radius+6,k*90+13,k*90+73,A(c,.84f*f*light),1.57f);
            }
        }
        if(trim)for(int j=0;j<P::Prop::Count;++j){
            const auto& nozzle=P::Prop::Trim[j];V p;
            const float duty=test.Jet(j);
            if(duty>.04f&&locate({nozzle.X,nozzle.Y,nozzle.Z},p)){
                // The arrow and the gases share a measured exhaust vector.
                // Aft and forward partners sit on opposite faces of the ship.
                const float light=Sat(duty/.623f)*f;
                focus(p,Gold,8+duty*15,true);
                V q;
                const double reach=nozzle.Radius*20.1;
                if(locate({nozzle.X+reach*nozzle.Ex,nozzle.Y+reach*nozzle.Ey,nozzle.Z+reach*nozzle.Ez},q)){
                    const auto delta=(q-p).GetSafeNormal();
                    if(V::Distance(q,p)>28.){
                        const V side(-delta.Y,delta.X);
                        V start=p+delta*21.;
                        line(start.X,start.Y,q.X,q.Y,A(Black,.61f*light),3.4f);
                        line(start.X,start.Y,q.X,q.Y,A(Gold,.94f*light),1.4f);
                        for(float sign:{-1.f,1.f}){
                            V cornerPos=q-delta*10.+side*(sign*5.);
                            line(cornerPos.X,cornerPos.Y,q.X,q.Y,A(Gold,light),1.9f);
                        }
                    }
                }
            }
        }
        if(shield){
            // Each induction station paints one meridian on the near face.
            // All markers are projected in hull coordinates. The field can
            // still be read at the low effects setting without translucency.
            for(int j=0;j<4;++j){
                const float power=test.Field(j);
                if(power<=.015f)continue;
                const double along=P10::Emitters[j];
                V last=V::ZeroVector;
                bool seen=false;
                const int n=FMath::Clamp(int(88*power),1,88);
                for(int k=0;k<=n;++k){
                    const double a=(.5-double(k)/88.)*PI;
                    V px;
                    const bool front=locate(RelayField::Meridional(along,a),px);
                    if(front&&seen){
                        const float shine=.5f+.5f*FMath::Cos(float(a)*5.f+6.f*t+j);
                        const float v=power*f*(.18f+.52f*shine*shine);
                        line(last.X,last.Y,px.X,px.Y,A(Blue,.31f*v),4.3f);
                        line(last.X,last.Y,px.X,px.Y,A(Foam,v),1.21f);
                    }
                    if(k==n&&front&&n<88)circle(px.X,px.Y,3.1f,A(White,power*f),1.8f);
                    if(front)last=px;
                    seen=front;
                }
            }
        }
        if(shield)for(int j=0;j<4;++j){
            V p;
            if(test.Field(j)>.11f&&locate({P10::Emitters[j],-50.,11.},p))focus(p,Foam,8.f,true);
        }
        const int count=shield?4:trim?12:6;
        const float span=trim?732:644;
        const float gap=span/count;
        const float y=D-156.f;
        for(int i=0;i<count;++i){
            const float x=cx-span*.5f+gap*(i+.5f);
            float power=shield?test.Field(i):trim?test.Jet(i)/.623f:test.Main(i)*2.37f;
            const FString name=shield?TEXT("K")+Int(i+1):trim?FString(ANSI_TO_TCHAR(P::Prop::Trim[i].Label)):TEXT("M")+Int(i+1);
            C ink=power>.01f?(trim?Gold:Foam):Lead;
            mid(name,x,y,15.1f,A(ink,f),gap-12,Mono,true);
            float width=gap-17;
            line(x-width*.5f,y+33,x+width*.5f,y+33,A(Lead,.31f*f),1.35f);
            if(power>.01f)line(x-width*.5f,y+33,x+width*(power-.5f),y+33,A(ink,.986f*f),2.84f);
        }
        mid(shield?PP_WORD("偏转线圈    /    包络测试","Deflection coils    /    Field sweep"):
            trim?PP_WORD("姿控喷口    /    对置脉冲","Attitude control    /    Opposed pulses"):
                PP_WORD("主引擎    /    低功率点火","Main drives    /    Low-power ignition"),cx,D-98,18,A(Porcelain,f),683,Book,true);
    }else{
        // Both sides of each circuit light at the physical survey coordinates.
        // Put values on separate leaders. Never substitute a 2D ship for the
        // room, filters or supply/return geometry in the 3D view.
        int watch=FMath::Clamp(FMath::FloorToInt((t-1.11f)/1.24f),0,3);
        const float cols[]={.79f,.648f,.457f,.188f};
        const float span=FMath::Min(W-605,918.f);
        const TCHAR* units[]={TEXT("L"),TEXT("L/min"),TEXT("% O2"),TEXT("°C")};
        const float nominal[]={23400.f,51.4f,20.9f,22.3f};
        for(int k=0;k<4;++k){
            const auto& p=P10::Plant[k];
            float a=test.Air(k),rx=cx+(cols[k]-.5f)*span,ry=Y+(k%2?157.f:-226.f);
            const bool up=!(k%2),exam=watch==k;
            const C c=exam?Gold:a>=1?Foam:Lead;
            V actual;
            for(int side:{1,-1})if(locate({p.X,p.Y*side,p.Z},actual)){
                if(side==(up?-1:1))connect(actual,V(rx,ry+(up?68.f:-8.f)),c,13.f);
                focus(actual,c,exam?12.f:7.f,exam);
            }
            const float value=nominal[k]*PP7::Commissioning::Step(0.f,.911f,a);
            const FString read=a<=0?TEXT("—"):k==0?FString::Printf(TEXT("%.0f %s"),value,units[k]):FString::Printf(TEXT("%.1f %s"),value,units[k]);
            mid(En?p.En:p.Zh,rx,ry,17,A(Porcelain,f),209,Strong,true);
            mid(read,rx,ry+31,17,A(c,f),205,Book,true);
        }
        mid(PP_FORMAT("送气 %d    ·    回气 %d    ·    循环水 %d","Supply %d    /    Return %d    /    Water %d",P10::AirLines,P10::ReturnLines,P10::WaterLines),cx,D-87,16,A(Foam,f),623,Book,true);
    }
}

void Frame::reservePower(){
    const auto& energy=J.Console;
    const float sec=energy.Remaining();
    const C c=sec<=6.001f?Red:Peach;
    const float x=Left,y=Y-257,w=398.f;
    const bool closed=J.Interlocks==3;
    const float cx=X+223,cy=Y-9;
    fade(0,0,859,D,A(Deep,.971f),true);
    fade(0,D-199,W,199,A(Deep,.8f),false,true);
    corner(true);
    label(TEXT("04    /    EMERGENCY BUS"),x,y,15,c,w,Mono,0,true);
    label(PP_WORD("电网过载","Power overload"),x-3,y+43,42,Porcelain,w+51,Title,0,true);
    line(x,y+119,x+32,y+119,c,2.f);
    wrap(PP_WORD("应急电源已启动。主计算机仅能维持 30 秒，倒计时结束时将强制关机。",
        "Emergency power is online. The main computer has 30 seconds before forced shutdown."),
        x,y+148,w,19,White,1.611f);
    for(int i=0;i<2;++i){
        const float yy=y+273+i*45;
        const bool on=J.Interlocks&(1<<i);
        const C ink=on?Foam:Lead;
        const auto msg=i?PP_WORD("隔离复苏电池","Isolate revival cell"):PP_WORD("写入触地唤醒指令","Arm impact restart");
        if(!on){
            hit(x-5,yy-8,w,42,U::SetLatch,i);
            arc(x+10,yy+12,7,Time*198,Time*198+(i?116:238),c,1.68f);
        }else{
            line(x+4,yy+13,x+8,yy+17,ink,1.75f);line(x+8,yy+17,x+17,yy+7,ink,1.75f);
        }
        label(msg,x+35,yy+1,17,ink,w-124,Book,0,true);
        end(on?TEXT("OK"):PP_WORD("执行中","Running"),x+w-7,yy+2,15,on?Foam:c,83,Book,true);
    }
    if(!energy.Closing){
        // No page stack, monitor failure or damaged camera can cover the
        // independent contactor clock. Its minute hand is a continuous arc.
        for(int i=0;i<120;++i){
            float a=(3*i-90)*PI/180;
            float r0=i%4==0?174:182,r1=188;
            const float v=i/120.f;
            line(cx+r0*FMath::Cos(a),cy+r0*FMath::Sin(a),cx+r1*FMath::Cos(a),cy+r1*FMath::Sin(a),
                 v<sec/30?A(c,i%4?.62f:1.f):A(Mute,.31f),i%4?1.f:2.f);
        }
        circle(cx,cy,162,A(c,.161f));
        arc(cx,cy,162,-90,-90+12.f*sec,c,3.06f,150);
        const int hundred=FMath::Max(0,FMath::CeilToInt(sec*100-.0001f));
        mid(PP_WORD("距离强制关机","FORCED SHUTDOWN"),cx,cy-93,16,White,259,En?Mono:Book,true);
        mid(Digits(hundred/100)+TEXT(".")+Digits(hundred%100),cx,cy-51,68,c,284,Mono,true);
        mid(PP_WORD("秒","SECONDS"),cx,cy+58,15,Lead,190,En?Mono:Book,true);
        if(closed)rail(x,y+421,w,PP_WORD("按住，立即关机","Hold to shut down"),U::Shutdown,0,c,.95f);
        else label(PP_WORD("保留触地重启所需的最后一份电量。","Reserving enough charge to restart at touchdown."),x,y+426,16,Lead,w+36,Book,0,true);
        const float shadow=PP7::Commissioning::Step(0.f,.42f,.42f-sec);
        if(shadow>0)rect(0,0,W,D,A(Black,shadow));
    }else{
        rect(0,0,W,D,A(Black,1.f-Sat(sec/.536f)));
    }
}

void Frame::orbitNotes(){
    const bool route=J.PhaseId==P::Destination;
    const float x=Left,w=396.f,y=Y-221.f;
    fade(0,0,935,D,A(Deep,.959f),true);
    fade(0,0,603,D,A(Deep,.64f),true);
    corner();
    label(route?TEXT("02    /    EOS"):TEXT("03    /    WATCHDOG"),x,y,15,Foam,w,Mono,0,true);
    label(route?PP_WORD("曙光航线","Course to Eos"):PP_WORD("航控交接","Transfer control"),x-2,y+31,42,Porcelain,w+37,Title,0,true);
    wrap(route?PP_WORD("目的地是曙光的赤道温带。抵达后，主引擎将反向点火进入环绕轨道。","Bound for the temperate belt of Eos. A braking burn will take us into equatorial orbit."):
        PP_WORD("休眠舱已锁定。以下三项同时持续 0.7 秒时，值守程序将唤醒我。","Berths locked. Wake me if all three conditions persist for 0.7 seconds."),
         x,y+119,w,18,White,1.66f);
    const TCHAR* left[]={PP_WORD("计划轨道","Planned orbit"),PP_WORD("地表气候","Surface"),PP_WORD("入轨方式","Insertion"),
        PP_WORD("冲击载荷","Impact load"),PP_WORD("护盾回充","Recharge"),PP_WORD("避让角度","Correction")};
    const TCHAR* right[]={PP_WORD("赤道环绕","Equatorial"),PP_WORD("温和、无冰","Mild, ice-free"),PP_WORD("主机反推","Retrograde burn"),
        PP_WORD("超过额定上限","Above limit"),PP_WORD("慢于撞击间隔","Slower than impacts"),PP_WORD("超过 0.6°","Over 0.6°")};
    for(int i=0;i<3;++i){
        const int id=(route?0:3)+i;float r=y+246+i*46;
        label(left[id],x,r,16,Lead,w*.39f,Book,0,true);
        end(right[id],x+w,r,17,route?Foam:Gold,w*.61f,Strong,true);
        line(x,r+35,x+w,r+35,A(Lead,.225f));
    }
    rail(x,y+435,w,route?PP_WORD("写入航线","Upload course"):PP_WORD("进入节能休眠","Enter standby"),route?U::Chart:U::Standby,0,Foam,route?.67f:1.07f);
}
} // namespace P7Draw
