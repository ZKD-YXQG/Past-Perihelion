// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PrismMapLayout.h"
#include "PPShip.h"
#include "PrismLexicon.h"
#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#endif

namespace P7Draw {
void Frame::map(){
    if(Q.Page==U::Editorial||Q.Scene==5||Q.Scene==4||Q.Coda())return;
    if(Q.Remote>=0){rig();return;}
    const auto f=S.Flow();
    const float margin=29;
    const int next=Q.RelayPending()?P::Switchyard:S.Goal();
    const int goal=next<=-100?-100-next:next;
    const bool detail=Q.Selected>=0&&!Q.StationFold;
    // The toolbar moves when the order panel opens. Use the same footprint
    // for map layout, hit testing and drawing, including while the camera eases.
    const float toolWidth=Q.Handheld&&En?81.f:55.f;
    const float toolsX=(detail?W-459.f:W-34.f)-toolWidth;
    const FBox2D toolsArea({toolsX-8.f,Y-65.f},{toolsX+toolWidth+8.f,Y+141.f});
    const float mapEdge=detail?W-446.f:W-12.f;
    // The map retains its own projection. Only the clickable glyphs are
    // limited by the safe zone, so the player can still frame distant terrain.
    struct Tag {int Id=0;float X=0,Y=0;bool Primary=false;C Color;bool Over=false,Expanded=false;};
    TArray<Tag> marks;
    for(int i=0;i<P::Sites&&Q.Follow<0&&!Q.FlightCamera;++i){
        const bool observed=Q.Located(i);
        // A catalogue of bearings survives in the black box. Until a camera
        // confirms a sector, the fix is only one 30 m tile and has no ID.
        FVector v=Q.PanelPosition(i)+FVector(0.,0.,(S.D[i].Tier?482.:112.));
        if(!observed&&i!=P::Switchyard){
            if(i!=goal&&i!=Q.Selected&&Q.Tactical!=2&&!S.Intact(P::Map[i].Before))continue;
            v.X=FMath::GridSnap(v.X,3000.);v.Y=FMath::GridSnap(v.Y,3000.);
            v.Z=Q.Ship->GetActorLocation().Z+180.;
        }
        auto pixel=H.Project(v);
        float x=pixel.X/K,y=pixel.Y/K;
        if(pixel.Z<=0||x<66||y<107||x>W-55||y>D-147)continue;
        if(detail&&x>W-465&&y>136)continue;
        if((x<375&&y<230)||(x<186&&y>Y-228&&y<Y+274))continue;
        if(x>W-321&&y<310)continue;
        bool active=S.D[i].Job>0,good=S.On(i),selected=Q.Selected==i;
        bool hot=Q.CamZoom>=.75f&&Q.Tactical!=2&&Q.Hover.Op==U::SelectSite&&Q.Hover.Arg==i;
        bool open=i==P::Berths||S.Intact(P::Map[i].Before);
        bool primary=goal==i||selected||hot||active||i==P::Berths||(!S.Intact(i)&&S.D[i].Tier);
        if(Q.Tactical==1&&!primary)continue;
        C color=S.D[i].Wear>=100?Red:active?Amber:selected?Ivory:goal==i?Amber:good?Jade:open?White:Mute;
        if(Q.Tactical==2&&good)color=P::Map[i].Draw<0?Green:P::Map[i].Draw>0?Amber:Jade;
        if(!observed)color=i==goal?Gold:Mute;
        else if(!Q.Live(i)&&!active&&!selected&&i!=goal&&S.D[i].Wear<100)color=FLinearColor(.493f,.633f,.693f);
        marks.Add({i,x,y,primary,color});
    }
    // Reserve every pin up front. Site names and action targets share the
    // final rectangle even when projected coordinates are close together.
    marks.StableSort([](const Tag& a,const Tag& b){return a.Primary>b.Primary;});
    P::MapLayout::Plan<P::Sites> layout({12.f,107.f,mapEdge,D-144.f});
    layout.protect({toolsX-8.f,Y-65.f,toolsX+toolWidth+8.f,Y+141.f});
    layout.protect({margin-2.f,102.f,margin+285.f,233.f});
    layout.protect({margin-2.f,Y-207.f,margin+78.f,Y+212.f});
    if(!detail)layout.protect({W-264.f,102.f,W-26.f,258.f});
    if(Q.StationFold&&Q.Selected>=0)layout.protect({W-319.f,220.f,W-27.f,270.f});
    if(S.PromiseDue>S.Clock||S.Dark||S.Starved||S.HeatStrike||S.Dispute)
        layout.protect({X-221.f,90.f,X+221.f,154.f});
    if(S.AirTime>0&&!(detail&&Q.Unit==P::Pilot&&Q.Selected!=P::Berths))
        layout.protect({X-177.f,D-233.f,X+177.f,D-178.f});
    for(const auto& tag:marks)layout.project(tag.X,tag.Y);
    for(int n=0;n<marks.Num();++n){
        auto& tag=marks[n];
        int i=tag.Id;
        const auto& d=S.D[i];
        const bool expanded=tag.Primary||Q.CamZoom<.75f||Q.Tactical==2;
        const float w=expanded?FMath::Clamp(52.f+FMath::CeilToFloat(extent(contactName(i),15.5f,Strong)),119.f,232.f):42.f;
        const bool plant=i>0&&(d.Tier||d.Job==P::Build);
        const float gap=plant?FMath::Clamp((i==P::Wind||i==P::Relay?39.f:23.f)/FMath::Max(.13f,Q.CamZoom),16.f,159.f):tag.Primary?25.f:13.f;
        tag.Expanded=expanded&&layout.place(n,w,43.f,gap);
        if(!tag.Expanded&&!layout.place(n,42.f,38.f,gap))continue;
        const auto box=layout.items[n].rect;
        tag.Over=hit(box.l,box.t,box.r-box.l,box.b-box.t,U::SelectSite,i);
        if(tag.Over||Q.Selected==i)tag.Color=Ivory;
    }
#if WITH_EDITOR
    static const bool auditPins=FParse::Param(FCommandLine::Get(),TEXT("PrismInk"));
    const bool tracePins=auditPins&&Q.Capture&&FScreenshotRequest::IsScreenshotRequested();
    if(tracePins)for(int n=0;n<marks.Num();++n){
        const auto& a=layout.items[n];
        UE_LOG(LogTemp,Display,TEXT("PIN8 %d %d %d %.2f %.2f %.2f %.2f %.2f %.2f"),
            Q.TickCount,marks[n].Id,int(a.visible),a.from.x,a.from.y,a.rect.l,a.rect.t,a.rect.r,a.rect.b);
    }
#endif
    // Underlay first. Broken leaders stop outside other labels, even when
    // a later pin would previously have been drawn on top of a glyph.
    for(int n=0;n<marks.Num();++n){
        if(!layout.items[n].visible)continue;
        const auto& tag=marks[n];
        float x=tag.X,y=tag.Y;
        if(toolsArea.IsInsideOrOn({x,y}))continue;
        if(tag.Primary||tag.Over){
            float pulse=FMath::Frac(Time*.64f+tag.Id*.193f);
            float radius=13.f+pulse*29.f;
            for(int k=0;k<marks.Num();++k)if(layout.items[k].visible){
                const auto box=layout.items[k].rect;
                float dx=x-FMath::Clamp(x,box.l,box.r),dy=y-FMath::Clamp(y,box.t,box.b);
                radius=FMath::Min(radius,FMath::Sqrt(dx*dx+dy*dy)-2.5f);
            }
            if(radius>7.f)arc(x,y,radius,0,360,A(tag.Color,.73f*(1-pulse)),1.64f,32);
        }
        layout.connector(n,[&](P::MapLayout::Point a,P::MapLayout::Point b){
#if WITH_EDITOR
            if(tracePins)UE_LOG(LogTemp,Display,TEXT("LINK8 %d %d %.2f %.2f %.2f %.2f"),
                Q.TickCount,tag.Id,a.x,a.y,b.x,b.y);
#endif
            line(a.x,a.y,b.x,b.y,A(tag.Color,.62f),1.18f);
        });
        diamond(x,y,5.91f,tag.Color,1.65f);
    }
    for(int n=0;n<marks.Num();++n){
        const auto& labelBox=layout.items[n];
        if(!labelBox.visible)continue;
        const auto& tag=marks[n];
        const auto box=labelBox.rect;
        float left=box.l,upper=box.t,w=box.r-box.l,h=box.b-box.t;
        int i=tag.Id;
        const auto& d=S.D[i];
        const bool over=tag.Over,expanded=tag.Expanded,select=Q.Selected==i;
        const auto color=tag.Color;
        float cx=left+21,cy=upper+h*.5f;
        rect(left,upper,w,h,over?A(color,.953f):A(Navy,tag.Primary?.909f:.732f));
        line(left,upper+h,left+w,upper+h,A(color,.87f),select?2.7f:1.3f);
        auto hue=over?Navy:color;
        int glyph[]={6,0,4,1,0,8,5,4,3,9,7,10,2,0,4,5,11};
        if(Q.Located(i)||i==P::Switchyard)icon(glyph[i],cx,cy,11.6f,hue);
        else{
            arc(cx,cy,10,18,153,hue,1.36f);
            arc(cx,cy,10,198,333,hue,1.36f);
            mid(TEXT("?"),cx,cy-9,14.3f,hue,17,Strong);
        }
        if(Q.Live(i))circle(left+4,upper+4,2.33f,Jade,2.4f,16);
        if(expanded){
            label(contactName(i),left+40,upper+10,15.5f,hue,w-46,Strong);
            if(d.Job>0&&d.Need>0)bar(left,upper+h-4,w,4,d.Work/d.Need,Amber);
            else if(Q.Live(i)&&i!=P::Berths&&d.Wear>61)bar(left,upper+h-3,w,3,d.Wear*.01f,Red);
        }else if(d.Tier)plus(left+w-4,upper+4,3.7f,Jade,2.f);
    }
    for(int i=0;i<P::Units;++i)if(S.A[i].Duty&&!Q.Members.IsEmpty()&&Q.Follow<0&&!Q.FlightCamera){
        FVector pos=Q.Members[i]->GetActorLocation();
        auto v=H.Project(pos);float x=v.X/K,y=v.Y/K;
        if(v.Z<=0||x<106||y<130||x>W-(detail?452.f:37.f)||y>D-155)continue;
        if(x+16.f>mapEdge||!layout.freeBox({x-16.f,y-16.f,x+16.f,y+16.f}))continue;
        C tone=CrewColor(i);
        diamond(x,y,12.f,A(Navy,.97f),5.3f);diamond(x,y,11.f,tone,1.7f);
        rect(x-3,y-3,6,6,tone);
        hit(x-16,y-16,32,32,U::FocusAgent,i);
    }
    sensors();
    // Power, cabin, food and trust share one scale, regardless of display aspect.
    fade(0,0,W,211,A(Black,.81f));
    rect(0,0,W,86,A(Navy,.79f));
    logo(44,45,19,Jade);
    label(PP_FORMAT("第 %02d 日","DAY %02d",S.Day()),82,11,16,Ivory,114,Strong);
    label(N::At(S.Clock),81,35,25,White,119,Mono);
    const int glyph[]={0,2,1,3,4,8,5};
    const auto trust=Int(FMath::RoundToInt(S.Trust))+TEXT("%");
    FString names[]={PP_WORD("储电","Charge"),PP_WORD("舱温","Cabin"),PP_WORD("饮水","Water"),PP_WORD("口粮","Meals"),PP_WORD("合金","Alloy"),PP_WORD("信任","Trust"),PP_WORD("线程","Threads")};
    FString values[]={Int(int(S.Charge))+TEXT(" kWh"),F(S.Temp)+TEXT("°C"),F(S.Water)+TEXT(" L"),F(S.Meals),Int(int(S.Metal)),trust,Int(S.Threads())+TEXT(" / ")+Int(S.Capacity())};
    FString rates[]={Flow(f.Net()),Flow(f.Heat-S.Temp),Tiny(f.Water),Tiny(f.Meals),TEXT(""),TEXT(""),FString(En&&S.Computer()==3?TEXT("Full"):N::Grade(S.Computer()))};
    C colors[]={f.Net()<0?Amber:Jade,S.Temp<2?Red:Ivory,S.Water<3?Amber:Blue,S.Meals<3?Amber:Green,White,S.Trust<24?Red:Jade,Lilac};
    const float cell=(W-305)/7;
    for(int i=0;i<7;++i){
        float x=198.f+cell*i;bool hot=hit(x,0,cell,86,U::PickPage,i==6?U::Machine:i==5?U::Bill:U::Inventory);
        if(hot)rect(x,0,cell,86,A(colors[i],.122f));
        line(x,20,x,68,A(White,.161f));icon(glyph[i],x+24,44,12,colors[i]);
        label(names[i],x+48,12,14,Mute,cell-57);
        const float available=cell-64.f;
        float rate=0.f;
        if(!rates[i].IsEmpty()){
            const float a=extent(values[i],20.2f,Strong),b=extent(rates[i],13.6f,Book);
            // Keep deltas together on the heading line when narrow cells
            // cannot hold voltage, unit and signed rate at native size.
            if(i<4 && (PixelScale<.8f||a+b>available) && extent(names[i],14,Book)+b+5.f<available){
                end(rates[i],x+cell-12,12,13.6f,colors[i],b+1.f,Book);
            }else{
                rate=FMath::Min(b+1.f,available*b/FMath::Max(1.f,a+b));
                end(rates[i],x+cell-12,42,13.6f,colors[i],rate,Book);
            }
        }
        label(values[i],x+46,36,20.2f,White,available-rate,Strong);
    }
    button(W-91,19,65,47,Q.Handheld?PP_WORD("菜单","Menu"):TEXT("ESC"),U::PickPage,U::Pause,White);
    line(0,86,W,86,Border);
    // Cold-front timeline, including the extra warning horizon bought by a forecast or a pilot.
    float left=margin,top=106;
    bool incoming=S.ToClear()>0||(S.ToFront()>0&&S.ToFront()<=S.Warning());
    C weather=incoming?Amber:White;
    float ticks=S.ToClear()>0?S.ToClear():S.ToFront();
    bool chart=hit(left,top,281,73,U::PickPage,U::ForecastPanel);
    rect(left,top,281,73,A(Navy,chart?.982f:.812f));
    if(chart)rim(left,top,281,73,Amber,1.44f);
    end(TEXT("N"),left+269,top+41,13,chart?Amber:Mute,27,Mono);
    label(PP_FORMAT("室外   %.0f°C","Outside   %.0f°C",f.Air),left+14,top+9,16,weather,199,Strong);
    label(!incoming?PP_WORD("观测范围内无寒潮","Front outside forecast range"):
        S.ToClear()?PP_FORMAT("寒潮还将持续 %.1f h","Storm ends in %.1f h",ticks/6.f):
                    PP_FORMAT("距寒潮抵达 %.1f h","Storm in %.1f h",ticks/6.f),left+14,top+41,15,weather,228);
    for(int j=0;j<11;++j){
        float height=6+12*(.51f+.41f*FMath::Sin(j*.811f+Time*2.1f))+9*f.Storm;
        rect(left+199+6*j,top+32-height,3.5f,height,A(weather,.59f));
    }
    if(S.PromiseDue>S.Clock){
        mid(PP_FORMAT("承诺期限   %.1f h","Promise due   %.1f h",(S.PromiseDue-S.Clock)/6.f),X,125,17,Amber,431,Strong,true);
    }
    if(!detail){
        button(W-259,106,228,44,PP_WORD("供热与收支","Heat and supply"),U::PickPage,U::Inventory,White);
        button(W-259,158,228,44,PP_WORD("航行日志","Watch log"),U::PickPage,U::Entries,White);
        int left7=0;
        for(int i=0;i<3;++i)left7+=S.Access(i)==P::Accepted;
        button(W-259,210,228,44,Q.Handheld?PP_FORMAT("应急电池舱    %d","Reserve cells    %d",left7):PP_FORMAT("应急电池舱    %d    I","Reserve cells    %d    I",left7),U::PickPage,U::SwitchRoom,left7?Amber:Mute);
    }
    agents(margin,Y-202);
    button(margin,189,226,39,Q.Handheld?PP_WORD("工地总览","All districts"):PP_WORD("工地总览     B","All districts    B"),U::PickPage,U::Options,Jade);
    if(S.AirTime>0&&!(detail&&Q.Unit==P::Pilot&&Q.Selected!=P::Berths))
        button(Q.Follow>=0?W-399:X-172,D-229,344,46,Q.FlightCamera?PP_WORD("退出机载画面","Leave drone camera"):PP_FORMAT("跟随无人机  /  %s","Drone  /  %s",*contactName(S.FlyTo)),U::FlightCam,0,Jade,false);
    auto tool=[&](float at,FString s0,int op,int arg){button(toolsX,at,toolWidth,43,s0,op,arg,White);};
    tool(Y-57,TEXT("+"),U::Zoom,-1);tool(Y-8,TEXT("−"),U::Zoom,1);
    tool(Y+41,Q.Handheld?PP_WORD("复位","Home"):TEXT("R"),U::ResetMap,0);tool(Y+90,Q.Handheld?PP_WORD("图层","Map"):TEXT("V"),U::View,0);
    if(detail)order(W-438,120);
    if(Q.Follow>=0&&Q.Follow<P::Units){
        // Keep the centre clear for boots, tracks and the service arm.
        const float dock=399.f,yy=D-253;
        panel(dock-265,yy,530,82,CrewColor(Q.Follow));
        label(N::Name(Q.Follow),dock-241,yy+11,19,White,176,Strong);
        const auto a=S.A[Q.Follow];
        label(a.Target<0?FString(N::Job(Q.Follow)):contactName(a.Target),dock-241,yy+46,15,Mute,218);
        if(Q.Follow>=P::Rook&&S.RemoteReady(Q.Follow)==P::Accepted)
            button(dock-164,yy-68,328,54,PP_WORD("手动接驳   /   节省 38% 工时","Take control   /   save 38%"),U::JackIn,Q.Follow,Amber,true,0,true);
        button(dock+44,yy+15,203,50,Q.Handheld?PP_WORD("退出跟随","Leave view"):PP_WORD("退出跟随   R","Leave view   R"),U::ResetMap,0,White);
    }
    if(Q.StationFold&&Q.Selected>=0)button(W-316,223,284,44,contactName(Q.Selected),U::Fold);
    if(S.Dark||S.Starved||S.HeatStrike||S.Dispute){
        const int left7=S.Dark?7*6-S.Dark:S.HeatStrike?7*6-S.HeatStrike:S.Starved?11*6-S.Starved:5*6-S.Dispute;
        FString risk=S.Dark?PP_WORD("电池耗尽","Blackout"):S.HeatStrike?PP_WORD("舱室失温","Hypothermia"):
            S.Starved?PP_WORD("断粮或断水","Supply failure"):PP_WORD("指令遭拒","Orders refused");
        rect(X-216,94,432,47,A(Black,.932f));
        mid(risk+PP_FORMAT("     /     剩余 %.1f h","     /     %.1f h left",left7/6.f),X,105,18,Red,418,Strong);
    }
    // Common bottom rail. The recommended order points to real work without queuing it.
    fade(0,D-209,W,209,A(Black,.768f),false,true);
    rect(0,D-124,W,124,A(Navy,.89f));
    line(0,D-124,W,D-124,Border);
    auto speed=[&](int j,FString value,int speed7){
        button(27+58*j,D-97,53,44,value,U::Speed,speed7,Jade,Q.Pace==speed7);
    };
    speed(0,TEXT("II"),0);speed(1,TEXT("1×"),1);speed(2,TEXT("2×"),2);speed(3,TEXT("4×"),4);speed(4,TEXT("8×"),8);
    label(Q.Handheld?(Q.Pace?PP_WORD("轻触 II 暂停","Tap II to pause"):PP_WORD("暂停中   /   选择倍速继续","Paused   /   Tap a speed")):Q.Pace?PP_WORD("空格   暂停","Space   Pause"):PP_WORD("暂停中   /   空格继续","Paused    /    Space resumes"),29,D-40,15,Q.Pace?Mute:Amber,274,Strong);
    const float navX=W-688;
    const int nav[]={U::Crew,U::Bill,U::Machine,U::Ending,U::Help};
    const TCHAR* navText[]={PP_WORD("船员","Crew"),PP_WORD("议事","Charter"),PP_WORD("机房","Server"),PP_WORD("去留","Fate"),PP_WORD("指引","Guide")};
    for(int i=0;i<5;++i)button(navX+i*97,D-100,89,56,navText[i],U::PickPage,nav[i],i==2?Lilac:i==3?Amber:White);
    button(W-196,D-100,168,56,PP_WORD("棱镜空间","Prism"),U::EnterCore,-1,Lilac,false,0,false);
    if(S.Entry(0))logline(0,navX+2,D-30,636);
    float w=navX-357;
    bool hover=hit(338,D-108,w,97,U::FocusHome,0,0,!detail);
    rect(338,D-108,w,97,A(hover?Jade:White,hover?.11f:.028f));rect(338,D-108,3,96,Jade);
    label(S.Stage==1?PP_WORD("第一章    /    最初的热量","CH 01    /    First heat"):PP_WORD("第二章    /    白风","CH 02    /    White wind"),357,D-98,14,Jade,w-58,Strong);
    FString orderName=N::Goal(next);
    if(next>=0)orderName=FString(N::Act(S.Action(next)))+TEXT("   /   ")+orderName;
    if(Q.RelayPending())orderName=PP_WORD("派船员合闸   /   配电区","Send crew   /   Close breaker");
    else if(P::ValidSite(goal)&&!Q.Located(goal)&&goal!=P::Switchyard)
        orderName=FString(PP_WORD("派出镜头   /   ","Survey   /   "))+contactName(goal);
    label(orderName,357,D-66,19,White,w-117,Strong);
    end(PP_WORD("定位","Locate"),325+w,D-63,15,hover?White:Jade,77);
}
void Frame::agents(float x,float y){
    for(int i=0;i<P::Units;i++){
        const auto& u=S.A[i];
        bool awake=S.Running(i),active=u.Duty!=P::Idle;
        bool hot=hit(x,y+68*i,63,63,U::FocusAgent,i);
        if(!awake&&Q.Buttons.Num()&&Q.Buttons.Last().Op==U::FocusAgent&&Q.Buttons.Last().Arg==i){
            auto& btn=Q.Buttons.Last();btn.Op=i<3?U::ViewCrew:U::PickPage;btn.Arg=i<3?i:U::Machine;
        }
        C tone=awake?CrewColor(i):Mute;
        rect(x,y+68*i,64,64,A(Navy,.93f));
        portrait(i,x+4,y+68*i+4,56,awake?1.f:.284f);
        if(!awake)label(TEXT("Z"),x+45,y+68*i+5,13,White,16,Mono);
        if(Q.Follow==i||hot)rim(x,y+i*68,64,64,tone,2);
        if(active)bar(x+3,y+i*68+59,58,4,u.Duty==P::Return?1.f-float(u.Home)/FMath::Max(1,u.HomeMax):
            S.D[u.Target].Need?S.D[u.Target].Work/S.D[u.Target].Need:0.f,tone);
        if(hot){
            panel(x+73,y+i*68,223,64,tone);
            label(N::Name(i),x+89,y+i*68+5,17,White,190,Strong);label(awake?N::Process(u.Duty):PP_WORD("离线","Offline"),x+89,y+i*68+35,14,tone);
        }
    }
}


void Frame::order(float x,float y){
    int id=Q.Selected;
    if(!P::ValidSite(id))return;
    const auto& d=S.D[id];
    const auto& def=P::Map[id];
    C key=d.Job?Amber:d.Tier?Jade:White;
    const float h=FMath::Min(626.f,D-260.f);
    x+=19*(1-Ease(Q.ActiveAge/.206f));
    panel(x,y,407,h,key,.938f);
    x+=21;
    const bool lockout=id==P::Switchyard&&Q.RelayPending();
    const bool uncharted=!Q.Located(id)&&id!=P::Switchyard;
    FString header=Digits(id)+TEXT("    /    ");
    const int32 age=J.MinutesSinceContact(id);
    if(Q.Live(id))header+=PP_WORD("现场画面","LIVE OPTICS");
    else if(uncharted)header+=PP_WORD("未核实","NO FEED");
    else if(age<0)header+=PP_WORD("舰内蓝图","DECK PLAN");
    else if(age<10)header+=PP_WORD("刚刚断开","JUST LOST");
    else header+=PP_FORMAT("上次画面  %d:%02d 前","LAST  %dh %02dm AGO",age/60,age%60);
    label(header,x,y+20,14,key,249,Strong);
    label(contactName(id),x,y+47,26,Ivory,246,Title);
    button(x+269,y+28,43,37,TEXT("−"),U::Fold,0,Mute);
    button(x+321,y+28,43,37,TEXT("×"),U::DismissSite,0,Mute);
    if(uncharted||lockout){surveyOrder(x,y,lockout);return;}
    if(id==P::Switchyard&&!d.Tier)wrap(PP_WORD("发电机需要船员现场合闸。维修机可以协助搭线，无法单独恢复主机画面。",
        "A crew member must close the breaker here. A robot can lay the wiring but cannot reconnect the camera bus."),x,y+103,362,15,White,1.393f);
    else wrap(N::Plant(id),x,y+103,362,15,White,1.393f);
    if(id==P::Berths){
        for(int i=0;i<3;++i){
            float row=y+191+i*94;
            portrait(i,x,row,70);
            label(N::Name(i),x+88,row+6,18,White,137,Strong);
            label(N::Job(i),x+88,row+39,15,Mute,152);
            button(x+235,row+13,128,47,S.A[i].Awake?PP_WORD("档案","File"):PP_WORD("复苏","Revive"),U::ViewCrew,i,CrewColor(i));
        }
        button(x,y+498,363,52,PP_WORD("供热与收支","Heat and supply"),U::PickPage,U::Inventory,Jade);
        button(x,y+561,363,46,PP_WORD("值班章程","Watch charter"),U::PickPage,U::Bill,Amber);return;
    }
    float row=y+185;
    auto action=S.Action(id);bool harvest=id==P::Stores||id==P::Breakers||id==P::Shelf;
    int crew=Q.Unit;const auto& unit=S.A[crew];
    bool traveling=unit.Out&&unit.Duty!=P::Return;
    bool live=S.On(id);bool icy=d.Wear>=100.f;
    FString status=d.Job?FString(N::Process(d.Job)):!d.Tier?PP_WORD("未恢复","Offline"):icy?PP_WORD("冻结","Frozen"):
        d.Offline?PP_WORD("已断电","Isolated"):d.Tier==2?PP_WORD("二级","Tier II"):PP_WORD("运行中","Online");
    if(d.Job&&S.JobsAt(id)==0)status=PP_WORD("等待接手","Awaiting crew");
    label(status,x,row,16,key,144,Strong);
    if(d.Job){
        end(PP_FORMAT("%.1f / %.1f 工时     ·     %d 组","%.1f / %.1f work h     ·     %d units",d.Work,d.Need,S.JobsAt(id)),x+362,row+1,15,White,218);
        bar(x,row+31,362,4,d.Work/FMath::Max(d.Need,.1f),Amber);
    }else if(!d.Tier){
        FString need=contactName(def.Before);
        if(id==P::Garden)need+=TEXT(" + ")+contactName(P::Melt);
        if(id==P::Causeway)need+=TEXT(" + ")+contactName(P::Hangar);
        if(id==P::Passage)need=PP_WORD("供电通道","Power link");
        if(id==P::Relay)need=PP_WORD("算力通道","Compute link");
        bool jump=hit(x+136,row-3,230,36,U::Project,def.Before);
        end(FString(PP_WORD("前置   ","Needs   "))+need,x+362,row,15,jump?White:Jade,224,Strong);
        line(x,row+34,x+362,row+34,Border);
    }else{
        if(Q.Live(id)||S.On(id))end(PP_FORMAT("积冰 %.0f%%   ·   加固 %.0fh","Ice %.0f%%   ·   insulation %.0fh",d.Wear,d.Shield),x+362,row,15,icy?Red:White,221);
        else end(PP_WORD("无遥测","Telemetry lost"),x+362,row,15,Mute,221);
        if(Q.Live(id)||S.On(id))bar(x,row+31,362,4,d.Wear*.01f,icy?Red:Blue);
    }
    row=y+235;
    for(int i=0;i<P::Units;i++){
        float sx=x+62*i;
        const bool picked=crew==i;
        const bool mobile=S.Running(i)&&!(i<3&&i!=S.First&&!S.Intact(P::Passage));
        auto hot=hit(sx,row,54,56,U::PickUnit,i);
        portrait(i,sx+1,row+1,52,mobile?1.f:.19f);
        if(hot||picked)rim(sx,row,54,54,picked?Amber:White,2.44f);
        if(S.A[i].Duty||(i==P::Pilot&&S.AirTime))rect(sx+38,row+38,9,9,Amber);
    }
    row=y+307;
    label(FString(N::Name(crew))+TEXT("   ·   ")+N::Job(crew),x,row,16,White,255,Strong);
    const bool flying=crew==P::Pilot&&S.AirTime>0;
    end(flying?PP_WORD("飞行中","Piloting"):!S.Running(crew)?PP_WORD("未上线","Offline"):traveling?PP_WORD("途中","En route"):N::Process(unit.Duty),x+362,row,15,unit.Duty?Amber:CrewColor(crew),99,Strong);
    if(flying){
        label(PP_FORMAT("勘探   %s     /     %.1f h 后返航","Survey   %s     /     Return in %.1f h",*contactName(S.FlyTo),S.AirTime/6.f),x,row+32,15,Jade,364);
        button(x,row+66,363,51,Q.FlightCamera?PP_WORD("退出机载画面","Leave drone camera"):PP_WORD("跟随无人机","Follow drone"),U::FlightCam,0,Jade);
    }else if(unit.Duty){
        FString title=contactName(unit.Target);
        if(unit.Duty==P::Return||traveling)title+=TEXT("    ")+F((unit.Duty==P::Return?unit.Home:unit.Out)/6.f)+TEXT(" h");
        label(title,x,row+32,15,Mute,352);
        bool control=crew>=P::Rook&&S.RemoteReady(crew)==P::Accepted;
        button(x,row+66,178,51,control?PP_WORD("手动接驳","Take over"):PP_WORD("跟随镜头","Follow"),control?U::JackIn:U::FocusAgent,crew,control?Amber:Jade);
        button(x+187,row+66,176,51,PP_WORD("召回","Recall"),U::Recall,crew,Amber);
    }else{
        const auto ok=S.Eligible(crew,id,action);
        const float duration=((d.Job?FMath::Max(0.f,d.Need-d.Work):S.Labour(id,action))/FMath::Max(.01f,S.Pace(crew,id)))+S.Travel(crew,id)/6.f;
        int price=d.Job?0:S.Price(id,action);
        FString cost=FMath::IsNearlyZero(def.Draw)?
            PP_FORMAT("%d 合金     ·     约 %.1f h     ·     0 kW","%d alloy     ·     ~%.1f h     ·     0 kW",price,duration):
            PP_FORMAT("%d 合金     ·     约 %.1f h     ·     %+.1f kW","%d alloy     ·     ~%.1f h     ·     %+.1f kW",price,duration,-def.Draw);
        label(ok==P::Accepted?cost:FString(N::Denied(ok)),x,row+32,15,ok==P::Accepted?Jade:Amber,364);
        button(x,row+66,363,52,FString(d.Job?PP_WORD("接手或协作","Join task"):N::Act(action)),U::Work,action,ok==P::Accepted?Jade:Amber,ok==P::Accepted,0,true);
    }
    row=y+442;
    const bool upgrade=harvest&&d.Tier==1&&!d.Job&&live;
    if(harvest)button(x,row,177,43,Q.RunningLoop?PP_WORD("往返开启","Repeat on"):PP_WORD("单次往返","Single trip"),U::Repeat,0,Amber,Q.RunningLoop);
    if(upgrade)button(x+187,row,176,43,PP_FORMAT("扩建  −%d","Upgrade  −%d",S.Price(id,P::Expand)),U::Work,P::Expand,Jade);
    if(!harvest&&d.Tier&&def.Draw>0)button(x,row,177,43,live?PP_WORD("切断供电","Shed load"):PP_WORD("接回供电","Reconnect"),U::ToggleStation,0,Amber);
    if(!harvest&&d.Tier&&!d.Job&&live&&d.Shield<=8)
        button(x+187,row,176,43,PP_WORD("加固   −3","Insulate   −3"),U::Work,P::Reinforce,Ivory);
    if(!d.Tier&&!harvest){
        label(FString(PP_WORD("专长   ","Specialist   "))+N::Job(def.Specialist),x,row+9,15,Mute,358);
    }
    row=y+498;
    if(d.Tier&&d.Wear>0&&!d.Job)button(x,row,177,43,PP_WORD("清除积冰","Remove ice"),U::Work,P::Patch,Blue);
    for(int i=0;i<P::Buses;++i)if(P::Link[i]==id&&live&&!S.Has(i))
        button(x+187,row,176,43,FString(N::Node(i))+PP_WORD("接线"," link"),U::EnterCore,i,Lilac,true);
    if(S.A[P::Pilot].Awake){
        auto t=FMath::Max(0,S.NextFlight-S.Clock);
        if(S.AirTime>0)label(PP_FORMAT("无人机已出发    /    %s","In flight    /    %s",*contactName(S.FlyTo)),x,y+573,15,Jade,361);
        else button(x,y+559,363,48,t?PP_FORMAT("无人机回充   %.1f h","Drone charging    %.1f h",t/6.f):
            PP_WORD("派驾驶员勘探   −6 kWh","Survey by drone   −6 kWh"),U::Drone,0,Amber);
    }else label(PP_WORD("复苏驾驶员可执行无人机勘探","Revive the pilot for drone surveys"),x,y+573,15,Mute,361);
}
} // namespace P7Draw


namespace P7Draw {
void Frame::districts(){
    float x=X-589,y=Y-367+23*(1-In);
    panel(x,y,1178,734,Jade,.968f);
    x+=36;
    heading(x,y+26,1106,PP_WORD("工地总览","District ledger"),TEXT("EOS    /    16 DISTRICTS"));
    label(PP_WORD("点选任一地点查看前置条件或派工。重复派人可协同施工。","Select a district to inspect requirements or send a team. Multiple units can work together."),x,y+121,16,Mute,1077);
    for(int col=0;col<2;col++){
        float xx=x+563*col;
        label(PP_WORD("区号   /   设施","District"),xx+12,y+179,15,Jade,194,Strong);
        label(PP_WORD("运行状态","State"),xx+218,y+179,15,Jade,156,Strong);
        end(PP_WORD("合金 / 积冰","Alloy / Ice"),xx+520,y+179,15,Jade,131,Strong);
        line(xx,y+209,xx+541,y+209,Border);
        for(int n=0;n<8;n++){
            int i=1+col*8+n;float row=y+221+n*55;
            auto& d=S.D[i];
            bool hot=hit(xx,row,540,48,U::Project,i);
            bool here=S.Intact(i),busy=d.Job!=0;
            C tone=busy?Amber:d.Wear>=100.f?Red:S.On(i)?Jade:Mute;
            rect(xx,row,540,48,A(hot?Jade:White,hot?.19f:.033f));
            if(i==S.Goal())rect(xx,row,3,48,Amber);
            label(Digits(i),xx+15,row+14,14,tone,33,Mono);
            label(contactName(i),xx+59,row+10,16.5f,White,142,Strong);
            if(!Q.Located(i)&&i!=P::Switchyard){
                label(PP_WORD("待勘察","No feed"),xx+218,row+11,15,Mute,176);
                end(TEXT("—"),xx+519,row+11,16,Mute,109);
                continue;
            }
            FString status;
            if(busy){
                status=FString(S.JobsAt(i)?N::Process(d.Job):PP_WORD("已暂停","Unstaffed"))+TEXT("  ")+Int(int(100.f*d.Work/FMath::Max(d.Need,.02f)))+TEXT("%");
                bar(xx+219,row+40,122,2,d.Work/d.Need,tone);
            }else if(here)status=d.Offline?PP_WORD("已断电","Off"):d.Tier==1?PP_WORD("在线  I","Online  I"):PP_WORD("在线  II","Online  II");
            else if(d.Tier)status=PP_WORD("冻结","Frozen");
            else status=FString(PP_WORD("需  ","Needs  "))+contactName(P::Map[i].Before);
            label(status,xx+218,row+11,15,tone,176);
            end(d.Tier?((Q.Live(i)||S.On(i))?Int(int(d.Wear))+TEXT("%"):FString(TEXT("—"))):busy?PP_WORD("已配料","Paid"):Int(P::Map[i].Credit),xx+519,row+11,16,White,109,Strong);
        }
    }
    label(PP_WORD("合金为首次开工成本。建成后显示积冰，达到 100% 会停机。","Alloy is the first construction cost. Completed districts show icing. At 100% they shut down."),x,y+682,15,Mute,1082);
}
}
