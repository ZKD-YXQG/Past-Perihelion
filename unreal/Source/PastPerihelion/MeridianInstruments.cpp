// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
namespace Nav=MeridianText;
void Frame::mHop(){
    const auto& n=J.Planet;
    const auto& leg=n.Hop;
    const int next=leg.Next();
    const auto p=J.Impact();
    const double arcKm=Nav::LengthKm(p.north/60.f,p.east/60.f);
    const auto path=leg.Track(arcKm);
    const auto coord=Nav::Course(p.north/60.f,p.east/60.f,path.Fraction);
    float t=leg.Seconds;
    fade(0,D-229,W,229,A(Black,.93f),false,true,18);
    fade(0,0,W,171,A(Black,.787f),false,false,16);
    label(TEXT("ASTERIA  07    /    TUG  02"),51,36,14,Jade,400,Mono,0,true);
    label(t<3?PP_WORD("脱离冰架","Breaking free"):t<18?PP_WORD("爬升","Climb"):t<35?PP_WORD("越过晨昏线","Over the terminator"):
        t<48?PP_WORD("向赤道滑翔","Equatorial glide"):PP_WORD("初阳港进近","Morrow approach"),49,64,28,Ivory,415,Title,0,true);
    const float pathW=FMath::Min(W*.327f,621.f);
    const float from=X-pathW*.5f,py=58;
    line(from,py,from+pathW,py,A(White,.43f));
    line(from,py,from+pathW*leg.Progress(),py,Jade,2.24f);
    for(int j=0;j<3;++j){
        float px=from+pathW*M11::Journey::Gates[j]/leg.Duration;
        bool ready=leg.Samples&M11::Bit(j);
        const C ink=ready?leg.Cleared&M11::Bit(j)?Green:Amber:White;
        diamond(px,py,6,ink,1.7f);
        mid(Digits(j+1),px,py+14,13,ink,46,Mono,true);
    }
    circle(from+pathW*leg.Progress(),py,8,Jade,1.53f,32);
    mid(FString::Printf(TEXT("%05.2f° N     %06.2f° %s"),coord.X,FMath::Abs(coord.Y),coord.Y<0?TEXT("W"):TEXT("E")),X,23,14,White,405,Mono,true);
    const FString distance=path.ToGo<1000.?PP_FORMAT("距初阳港   %.0f m","Morrow   %.0f m",path.ToGo):
        path.ToGo<20000.?PP_FORMAT("距初阳港   %.1f km","Morrow   %.1f km",path.ToGo*.001):
        PP_FORMAT("距初阳港   %.0f km","Morrow   %.0f km",path.ToGo*.001);
    const FString altitude=leg.Height()<1000.f?PP_FORMAT("高度   %.0f m","Altitude   %.0f m",leg.Height()):
        PP_FORMAT("高度   %.1f km","Altitude   %.1f km",leg.Height()*.001);
    end(distance,W-103,30,17,Ivory,306,Strong,true);
    end(altitude,W-103,64,16,Jade,304,Book,true);
    if(path.Scale>=1.05)
        label(PP_FORMAT("航时  ×%.1f","Ship time  ×%.1f",path.Scale),52,111,14,Mute,261,Book,0,true);
    const bool steer=next<3;
    const auto error=leg.Error();
    const float px=X,cy=Y-6;
    const float h=FMath::Min(.272f*D,261.f);
    if(steer){
        float sx=px+error.X*h,sy=cy-error.Y*h;
        const float r=h*((n.First==2||(n.Mods&2))?.355f:.248f);
        bool good=FMath::Square(sx-px)+FMath::Square(sy-cy)<r*r;
        const C tone=good?Jade:Gold;
        if(!good){
            const V offset=V(sx-px,sy-cy).GetSafeNormal();
            auto start=V(px,cy)+offset*28.,endp=V(sx,sy)-offset*double(r+8);
            if((endp-start).Size()>13&&FVector2D::DotProduct(endp-start,offset)>0){
                Pen.Line(start,endp,A(Black,.533f),3.8f);
                Pen.Line(start,endp,A(tone,.841f),1.35f);
            }
        }
        circle(sx,sy,r,A(Black,.56f),4.72f,96);
        circle(sx,sy,r,A(tone,.91f),1.71f,96);
        for(int j=0;j<4;++j)arc(sx,sy,r+7,j*90-11,j*90+11,tone,2.58f,10);
        const float timer=FMath::Max(leg.Gates[next]-t,0.f);
        arc(sx,sy,r+2,-90,-90+360*Sat(1.f-timer/13.f),A(tone,.81f),2.13f,64);
        mid(FString::Printf(TEXT("G%d     %.1f s"),next+1,timer),sx,sy-r-39,15,White,190,Mono,true);
        for(float sign:{-1.f,1.f}){
            line(px+sign*7,cy,px+sign*23,cy,A(Black,.797f),4.33f);
            line(px+sign*7,cy,px+sign*23,cy,Ivory,1.34f);
            line(px,cy+sign*6,px,cy+sign*11,White,1.45f);
        }
        diamond(px,cy,4.46f,good?Jade:Ivory,1.85f);
    }
    if(Q.MeridianCue>0&&Q.FeedbackCode==3&&next){
        const bool locked=leg.Cleared&M11::Bit(next-1);
        mid(locked?PP_WORD("稳定穿越   /   电力 +2    合金 +1","Clean passage    /    2 power   1 alloy"):
            PP_WORD("修正偏差   /   继续前进","Drift corrected    /    Course held"),X,D-217,16,locked?Jade:Gold,600,Strong,true);
    }
    label(PP_WORD("航标对准","Flight gates"),54,D-146,17,Jade,211,Strong,0,true);
    label(PP_FORMAT("通过 %d / 3","Clear  %d / 3",M11::Count(leg.Cleared)),53,D-110,27,Ivory,272,Title,0,true);
    label(PP_FORMAT("地速  %.0f m/s","Track  %.0f m/s",path.Speed),54,D-56,14,Mute,239,Book,0,true);
    mid(steer?PP_WORD("让准星留在圆内，直到航标计时归零","Keep the reticle in the ring until the timer expires"):
        PP_WORD("升力架接管着陆。地面组已让出停机坪。","Lift frames have control. The apron is clear."),X,D-132,20,Ivory,W-824,Strong,true);
    mid(steer?PP_WORD("W/S 俯仰    A/D 航向    G 辅助    鼠标环视    Alt 光标","W/S pitch    A/D yaw    G assist    Mouse look    Alt cursor"):
        PP_WORD("即将接入岩獾的车载相机","Transferring to the Badger camera"),X,D-85,16,Jade,W-836,Book,true);
    if(steer)mAction(W-357,D-154,297,48,leg.Auto?PP_WORD("G    退出辅助","G    Disengage"):PP_WORD("G    辅助驾驶","G    Engage assist"),M11::Assist,0,Gold,false,leg.Auto!=0);
    button(W-357,D-91,297,46,Q.MeridianSeat?PP_WORD("V    拖船镜头","V    Tug camera"):PP_WORD("V    舰载镜头","V    Hull camera"),
        U::MeridianControl,Nav::Camera,White);
}
void Frame::mRover(){
    auto& n=J.Planet;
    const auto& c=n.Car;
    int frame=c.Frame;
    const bool drone=frame==M11::Heron;
    const bool hidden=n.NeedsEcho();
    const bool active=n.Task()!=M11::NoTask&&!hidden;
    const float gap=n.Gap();
    const bool inRange=n.InRange()==M11::Ok;
    const C tone=inRange?Jade:Gold;
    fade(0,0,W,171,A(Black,.853f),false,false,20);
    fade(0,D-234,W,234,A(Black,.9f),false,true,21);
    fade(0,0,521,199,A(Navy,.552f),true);
    label(FString::Printf(TEXT("EOS    /    %02d      %s"),n.Site+1,Q.MeridianSeat?TEXT("OPTICAL"):TEXT("CHASE CAM")),50,28,14,Jade,396,Mono,0,true);
    label(Nav::Port(n.Site),49,54,28,Ivory,369,Title,0,true);
    label(Nav::Region(n.Site),50,104,15,White,441,Book,0,true);
    if(!Q.Handheld)label(PP_WORD("移动鼠标环视   ·   中键回正   ·   Alt 光标","Mouse look    /    MMB centre    /    Alt cursor"),
        50,132,14,Jade,445,Book,0,true);
    const float span=FMath::Min(476.f,W*.31f),cx=X;
    const float azimuth=FMath::Fmod(360.+FMath::RadiansToDegrees(c.Bearing),360.);
    for(int j=-13;j<=13;++j){
        int a=(FMath::RoundToInt(azimuth/5)+j)*5;
        float sx=cx+(a-azimuth)*span/133.f;
        float alpha=Sat(1.32f-2.88f*FMath::Abs(sx-cx)/span);
        line(sx,65,sx,65-(a%30?6:12),A(White,alpha),1.31f);
        if(a%30==0){
            int b=(a+360)%360;
            auto word=b==0?TEXT("N"):b==90?TEXT("E"):b==180?TEXT("S"):b==270?TEXT("W"):nullptr;
            mid(word?FString(word):Int(b),sx,28,13,A(White,alpha),46,Mono,true);
        }
    }
    diamond(cx,67,4.8f,Ivory,1.81f);
    if(active){
        const auto mark=n.Aim();
        const V center(X,Y);
        const FVector pin(mark.X*100.,mark.Y*100.,(mark.Z+(drone?0.0:4.5))*100.);
        const FVector rel=Q.Lens->GetComponentRotation().UnrotateVector(pin-Q.LastEye);
        const float focal=X/FMath::Tan(FMath::DegreesToRadians(.5f*Q.Lens->FieldOfView));
        float x=X+float(rel.Y)*focal/FMath::Max(10.f,float(rel.X));
        float y=Y-float(rel.Z)*focal/FMath::Max(10.f,float(rel.X))-37;
        const bool behind=rel.X<2||x<133||x>W-133||y<145||y>D-234;
        if(behind){
            x=rel.X<2?(rel.Y>0?W-128:128):FMath::Clamp(x,125.f,W-125.f);
            y=rel.X<2?Y:FMath::Clamp(y,221.f,D-246);
        }
        // Keep range, site and mouse hints out of one another's boxes.
        if(x<494.f)y=FMath::Max(y,Q.MarkerSet?246.f:214.f);
        if(x>W-386.f)y=FMath::Max(y,n.Joined?239.f:196.f);
        if(Q.MeridianCue<=0||Q.FeedbackCode!=2){
            if(!behind){
                const float r=13+2*FMath::Sin(Q.PlanetAge*3.1f);
                line(x,y+17,x,y+37,A(tone,.66f),1.49f);
                diamond(x,y,r,A(Black,.69f),4.31f);diamond(x,y,r,tone,1.91f);
                diamond(x,y,3.3f,White,1.67f);
            }else{
                float dx=x<X?-1:1;
                for(float sign:{-1.f,1.f})line(x,y+11*sign,x+dx*10,y,tone,2.63f);
            }
            mid(FString::Printf(TEXT("%.0f m"),gap),x,y-44,17,Ivory,194,Mono,true);
        }
        float bearing=FMath::RadiansToDegrees(c.To(mark));
        float pos=cx+FMath::Clamp(bearing,-62.f,62.f)*span/133.f;
        diamond(pos,82,4.3f,tone,2);
    }
    // A short-range polar readout remains local to the camera operator.
    const float sx=W-138,sy=D-158;
    fade(W-298,D-298,298,298,A(Navy,.483f),true,true,12);
    for(float radius:{32.f,62.f,92.f})circle(sx,sy,radius,A(White,radius==92?.5f:.21f),1.24f,72);
    for(int j=0;j<24;++j){
        const float a=UE_TWO_PI*j/24;
        float l=j%3?88:83;
        line(sx+FMath::Cos(a)*l,sy+FMath::Sin(a)*l,sx+FMath::Cos(a)*92,sy+FMath::Sin(a)*92,A(Ivory,.73f));
    }
    if(c.Ping)circle(sx,sy,(1-c.Ping/3.5f)*91,A(Jade,c.Ping/3.5f),2.39f,64);
    auto radar=[&](M11::Point m,C col,float z){
        float angle=c.To(m),r=Sat(c.Distance(m)/617.f)*84.f;
        diamond(sx+FMath::Sin(angle)*r,sy-FMath::Cos(angle)*r,z,col,1.57f);
    };
    radar(M11::Geo::Dock(n.Site,frame),Blue,3.6f);
    if(active)radar(n.Aim(),tone,5.39f);
    if(c.Ping>0&&n.Joined)for(int k=0;k<3;++k)radar(M11::Geo::Mark(n.Site,k),Jade,3.1f);
    line(sx-6,sy+5,sx,sy-8,Ivory,2);line(sx+6,sy+5,sx,sy-8,Ivory,2);
    const bool ping=hit(sx-84,sy-85,168,171,U::MeridianControl,Nav::Sense);
    mid(PP_WORD("E    扫描","E    Sweep"),sx,D-49,15,ping?Gold:White,189,Strong,true);
    if(n.Joined)mAction(W-337,24,228,45,PP_WORD("Tab    行星调度","Tab    Planet"),M11::TakeMap,0,Jade,false,true);
    button(W-337,n.Joined?77:26,228,42,Q.MeridianSeat?PP_WORD("V    跟随镜头","V    Chase camera"):PP_WORD("V    机载镜头","V    Onboard"),U::MeridianControl,Nav::Camera,Ivory);
    button(W-337,n.Joined?124:73,228,42,PP_WORD("M    区域海图","M    Local chart"),U::MeridianControl,Nav::OpenChart,Jade);
    if(Q.MarkerSet)mCourseMarker();
    const float px=144,py=D-140;
    const float velocity=FMath::Abs(c.Speed);
    arc(px,py,78,142,395,A(White,.457f),1.6f,80);
    arc(px,py,78,142,142+253.f*Sat(velocity/c.Limit()),Jade,3.37f,78);
    for(int j=0;j<=20;++j){
        const float a=FMath::DegreesToRadians(142+j*12.65f);
        const V k(FMath::Cos(a),FMath::Sin(a));
        Pen.Line(V(px,py)+k*70,V(px,py)+k*(j%4?66:60),A(White,.71f),1.16f);
    }
    mid(FString::Printf(TEXT("%03d"),FMath::RoundToInt(velocity*3.6f)),px,py-34,36,Ivory,116,Mono,true);
    mid(c.Speed<-.06f?TEXT("REV   KM/H"):TEXT("KM/H"),px,py+19,12,Jade,134,Mono,true);
    mid(Nav::Craft(frame),px,D-64,17,White,271,Strong,true);
    if(drone)mid(PP_FORMAT("离地 %.0f m","AGL %.0f m",n.Clearance()),px,D-253,15,White,211,Book,true);
    if(n.Rider)mAction(265,D-157,245,49,PP_WORD("G    手动接管","G    Take the helm"),M11::Assist,0,Jade,false,true);
    else if(hidden)button(265,D-157,245,49,PP_WORD("E    主动探测","E    Active scan"),U::MeridianControl,Nav::Sense,Gold,true);
    else if(active)mAction(265,D-157,245,49,c.Cruise?PP_WORD("G    停止引导","G    Manual control"):PP_WORD("G    引导至目标","G    Guide to target"),M11::Assist,0,Jade,false,c.Cruise!=0);
    mAction(265,D-95,245,42,PP_WORD("R    回到出发点","R    Recall"),M11::Recall,0,Ivory);
    const float midX=cx+37,boxW=FMath::Min(W-936.f,671.f);
    bool found=Q.MeridianCue>0&&Q.FeedbackCode==2;
    if(n.Rider){
        const auto& trail=n.Path(n.Site,frame);
        mid(PP_WORD("车队复航   /   机载链路","Fleet run   /   Live link"),midX,D-194,22,Ivory,boxW,Title,true);
        mid(PP_WORD("沿已记录路线行驶。按方向键接管。","Following your route. Steer to take over."),midX,D-140,16,Jade,boxW,Book,true);
        bar(midX-boxW*.38f,D-95,boxW*.76f,2.9f,Sat(c.Run/FMath::Max(1.f,trail.Travel)),Jade);
    }else if(found){
        const TCHAR* line1=Q.ScanKey==M11::Demonstrate?PP_WORD("已更新航路","Route replaced"):Q.ScanKey==M11::Retune?PP_WORD("前哨已接入","Link established"):Q.ScanKey==M11::Blackout?
            PP_WORD("恢复供电","Power restored"):Q.ScanKey==M11::ReturnVisit?PP_WORD("找到野外记录","Field note recovered"):PP_WORD("勘测完成","Survey recorded");
        mid(line1,midX,D-185,23,Jade,boxW,Title,true);
        const auto detail=Q.ScanKey==M11::ReturnVisit?Nav::Finding(n.Site,frame):
            Q.ScanKey==M11::Demonstrate?PP_WORD("车队将在下个班次采用这条路线。","The next shift will follow this course."):
            PP_WORD("路线已留存，可在调度台安排复航。","Course stored. Assign a fleet run at the planet desk.");
        mid(detail,midX,D-137,17,Ivory,boxW,Book,true);
        if(Q.ScanKey==M11::Demonstrate)mid(PP_WORD("新轨迹已写入本地中继。","The relay learned this path."),midX,D-92,16,Jade,boxW,Strong,true);
        else mid(PP_FORMAT("测绘 +%d    /    %s +%d", "Data +%d    /    %s +%d",Q.ScanKey==M11::ReturnVisit?3:2,Nav::Goods(frame==0?1:frame==1?0:2),n.Has(M11::Truss)?7:5),
            midX,D-92,16,Jade,boxW,Strong,true);
    }else{
        mid(Nav::FieldTask(n),midX,D-189,22,Ivory,boxW,Strong,true);
        if(inRange){
            const bool warm=hit(midX-185,D-146,370,65,U::MeridianTouch,0);
            fade(midX-185,D-146,370,66,A(Jade,warm?.19f:.11f),true);
            circle(midX-131,D-112,21,A(White,.42f),1.59f,52);
            arc(midX-131,D-112,21,-90,-90+360*c.Contact,Jade,3.1f,64);
            mid(TEXT("F"),midX-131,D-123,17,White,30,Strong,true);
            const TCHAR* action=c.Contact<.012f?PP_WORD("按住接驳","Hold to connect"):
                drone?(c.Contact<.48f?PP_WORD("捕获导频","Acquire pilot"):PP_WORD("锁定相位","Lock phase")):
                frame==M11::Petrel?(c.Contact<.51f?PP_WORD("发射声脉冲","Send pulse"):PP_WORD("核验回波","Check return")):
                c.Contact<.52f?PP_WORD("接入光纤","Seat fibre"):n.Task()==M11::FirstMile?
                    PP_WORD("写入舰钟时标","Write ship time"):PP_WORD("校验帧序列","Verify frames");
            mid(action,midX+25,D-127,20,Jade,242,Strong,true);
        }else if(hidden){
            mid(PP_WORD("按 E 搜索第二采样点。也可以按 Tab 返回调度。","E locates the second sample. Tab returns to command."),midX,D-132,16,Gold,boxW,Book,true);
        }else if(Q.MeridianCue>0&&Q.FeedbackCode==4){
            mid(PP_WORD("锁定反射源    /    测绘 +1","Echo located    /    1 data"),midX,D-132,17,Jade,boxW,Strong,true);
        }else if(c.Bump)mid(c.Bump==2?PP_WORD("达到中继边界，调头或按 R 返航","Relay limit. Turn or recall with R."):
            PP_WORD("前路受阻，倒车转向或按 R 返航","Obstruction. Reverse or use R."),midX,D-126,16,Amber,boxW,Strong,true);
        else if(active){
            const int climb=FMath::RoundToInt(n.Aim().Z-c.Z);
            const auto hint=drone&&FMath::Abs(climb)>17&&gap<160?PP_FORMAT("高度差 %+d m    空格上升    C 下降","Altitude %+d m    Space up    C down",climb):
                n.InRange()==M11::BrakeFirst?FString(PP_WORD("按 Shift 制动，保持接驳距离","Brake with Shift and hold position")):
                FString(PP_WORD("WASD 驾驶    /    Shift 制动    /    靠近后按住 F","WASD drive    /    Shift brake    /    Hold F on site"));
            mid(hint,midX,D-130,16,White,boxW,Book,true);
        }
    }
    if(n.Joined){
        for(int k=0;k<3;++k){
            const float bw=boxW/3.f;
            const float a=midX+(k-1)*bw;
            const bool ready=(n.Online()&M11::Bit(n.Site))!=0;
            bool hover=ready&&k!=frame&&hit(a-bw*.5f,D-64,bw-5,46,U::MeridianAct,M11::Helm,0,false,k);
            const auto name=k==0?PP_WORD("1    岩獾","1    Badger"):k==1?PP_WORD("2    白鹭","2    Heron"):PP_WORD("3    海燕","3    Petrel");
            mid(name,a,D-56,16,hover?Gold:k==frame?Ivory:ready?White:Mute,bw-18,Strong,true);
            line(a-64,D-24,a+64,D-24,hover?Gold:k==frame?Jade:A(Mute,.41f),k==frame?2:1);
        }
    }else mid(PP_WORD("校时完成后，可调度其余载具。","Complete sync to access the fleet."),midX,D-62,15,Jade,boxW,Book,true);
    if(Q.Handheld){
        button(61,Y-19,131,54,PP_WORD("制动","Brake"),U::MeridianTouch,1,Gold);
        if(drone){
            button(W-172,Y-52,136,52,PP_WORD("爬升","Climb"),U::MeridianTouch,2,Jade);
            button(W-172,Y+12,136,52,PP_WORD("下降","Descend"),U::MeridianTouch,3,Jade);
        }
    }
}
}
