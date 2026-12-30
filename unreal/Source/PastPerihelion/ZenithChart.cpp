// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
void APrismPawn::LoadLocalChart(){
    const int id=J.Planet.Site;
    if(id!=SheetPort||!ChartSheet){
        const FString key=FString::Printf(TEXT("T_Z12_Chart%d"),id);
        ChartSheet=LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Prism/")+key+TEXT(".")+key));
        if(!ChartSheet){
            UE_LOG(LogTemp,Error,TEXT("ZENITH_CHART_MISSING %d"),id);
            return;
        }
        ChartSheet->SetForceMipLevelsToBeResident(7200.f);
#if WITH_EDITOR
        FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        SheetPort=id;
    }
}
void APrismPawn::ShowLocalChart(bool requested){
    if(requested&&(!J.Planet.Driving()||Page))return;
    LocalChart=requested;
    if(requested){
        SetPilotLook(false);
        LoadLocalChart();
        if(!ChartSheet){LocalChart=false;return;}
        ChartGain=1.f;QuietHUD=false;
    }
    Sound(TEXT("P7_Click"),.267f,requested?.92f:1.17f);
    Inhibit=.125f;WasHeld=true;HoldTime=0;Hover={};Down={};KeyButton={};Buttons.Reset();
}
M11::Point APrismPawn::ChartHit()const{
    // DrawTexture and this inverse use the exact same continuous pixel box.
    const FVector2D offset=(Pointer-ChartBounds.GetCenter())*(3200./(ChartGain*FMath::Max(1.,ChartBounds.GetSize().X)));
    const int site=J.Planet.Site;
    const float north=FMath::Clamp(float(ChartFocus.X-offset.Y),-1599.f,1599.f);
    const float east=FMath::Clamp(float(ChartFocus.Y+offset.X),-1599.f,1599.f);
    float height=M11::Geo::Grade(site,north,east);
    const int craft=J.Planet.Car.Frame;
    if(craft==M11::Heron)height=FMath::Max(28.f,M11::Geo::Roof(site,north,east)+17.f);
    if(craft==M11::Petrel)height=0.f;
    return {north,east,height};
}
void APrismPawn::DropMarker(){
    if(!ChartBounds.IsInside(Pointer))return;
    const auto& n=J.Planet;
    const auto mark=ChartHit();
    if(!M11::Geo::Clear(n.Site,n.Car.Frame,mark.X,mark.Y,mark.Z)){
        Tell(PP_WORD("标记落在障碍物或禁行区内。","Marker on an obstacle or outside this craft’s range."),true,2.38f);
        return;
    }
    MarkHere=mark;MarkerSet=true;
    Sound(TEXT("P7_Lock"),.27f,1.11f);
}
namespace P7Draw {
namespace ZNav = MeridianText;
namespace {
float PlotBearing(M11::Point from,M11::Point to){
    return FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(to.Y-from.Y,to.X-from.X))+360.f,360.f);
}
}
void Frame::mCourseMarker(){
    const auto& c=J.Planet.Car;
    const float rel=FMath::RadiansToDegrees(c.To(Q.MarkHere));
    const float az=PlotBearing({c.X,c.Y,c.Z},Q.MarkHere);
    const float px=X+FMath::Clamp(rel,-62.f,62.f)*FMath::Min(476.f,W*.31f)/133.f;
    plus(px,89,6.5f,Lilac,2.21f);
    const FString word=PP_FORMAT("标记  %03.0f°   /   %.0f m","Pin  %03.0f°   /   %.0f m",az,c.Distance(Q.MarkHere));
    label(word,50,161,16,Lilac,348,Strong,0,true);
    const float angle=c.To(Q.MarkHere);
    const float radius=FMath::Clamp(c.Distance(Q.MarkHere)*.21f,8.f,87.f);
    plus(W-138+FMath::Sin(angle)*radius,D-158-FMath::Cos(angle)*radius,4.6f,Lilac,1.84f);
}
void Frame::mLocalChart(){
    const auto& n=J.Planet;
    const auto& c=n.Car;
    const int id=n.Site;
    const M11::Point here{c.X,c.Y,c.Z};
    const float size=FMath::Min(896.f,FMath::Min(W*.55f,D-116.f));
    const float x=X-635.f,y=Y-size*.5f;
    const float page=x+size+71.f,cols=FMath::Min(466.f,W-page-58.f);
    const float scale=size*Q.ChartGain/3200.f;
    const float limit=1600-1600/Q.ChartGain;
    const float north=FMath::Clamp(c.X,-limit,limit);
    const float east=FMath::Clamp(c.Y,-limit,limit);
    Q.ChartFocus=V(north,east);
    Q.ChartBounds=FBox2D(V(x,y)*K,V(x+size,y+size)*K);
    const V centre(x+size*.5f,y+size*.5f);
    const V first(x,y);
    auto point=[&](M11::Point m){return centre+V((m.Y-east)*scale,(north-m.X)*scale);};
    auto inside=[&](V p,float margin=0.f){
        return p.X>=x+margin&&p.X<=x+size-margin&&p.Y>=y+margin&&p.Y<=y+size-margin;
    };
    const bool known=!n.NeedsEcho()&&n.Task()!=M11::NoTask;
    const V vessel=point(here);
    const bool over=hit(x,y,size,size,U::MeridianControl,ZNav::SetAnchor);
    rect(0,0,W,D,A(Navy,.922f));
    fade(0,0,W,D,A(Black,.58f),false,true);
    const float range=1.f/Q.ChartGain;
    if(Q.ChartSheet)H.DrawTexture(Q.ChartSheet,x*K,y*K,size*K,size*K,.5f+east/3200.f-range*.5f,
        .5f-north/3200.f-range*.5f,range,range,C::White,BLEND_Opaque);
    // A metric chart, graticule, known fixed transmitters and our own trail.
    // No cache, wildlife or remote vehicle is painted from a hidden state.
    const int spacing=Q.ChartGain>1.8f?200:400;
    for(int j=-1400;j<=1400;j+=200){
        if(j%spacing)continue;
        const float b=float(centre.X)+(j-east)*scale;
        const float a=float(centre.Y)+(north-j)*scale;
        const C grid=A(White,j==0?.294f:.122f);
        if(b>x+4&&b<x+size-4){
            line(b,y,b,y+size,grid);
            mid(Int(j),b,y+size+7,13,Mute,67,Mono);
            line(b,y+size-6,b,y+size+3,A(Ivory,.74f));
        }
        if(a>y+4&&a<y+size-4){
            line(x,a,x+size,a,grid);
            end(Int(j),x-12,a-9,13,Mute,68,Mono);
            line(x-3,a,x+7,a,A(Ivory,.74f));
        }
    }
    rim(x,y,size,size,A(White,.45f),1.14f);
    auto solid=[&](M11::Point a,M11::Point b,C ink,float width){
        V p=point(a),q=point(b);
        // Clip both endpoints to the current zoom rectangle.
        V d=q-p;
        double lo=0,hi=1.;
        for(int k=0;k<2;++k){
            const double l=first[k]+2.,r=first[k]+size-2.;
            if(FMath::Abs(d[k])<1.e-6){if(p[k]<l||p[k]>r)return;continue;}
            double e=(l-p[k])/d[k],f=(r-p[k])/d[k];
            lo=FMath::Max(lo,FMath::Min(e,f));hi=FMath::Min(hi,FMath::Max(e,f));
        }
        if(hi>lo)Pen.Line(p+d*lo,p+d*hi,ink,width);
    };
    // Fixed infrastructure comes from the harbour plans in the local
    // dispatch manifest. Only survey tracks within camera range are live.
    const C quay=A(Ivory,.417f);
    for(float pier:{-49.f,158.f}){
        solid({pier,-51,0},{pier,99,0},quay,27.f*scale);
    }
    solid({-214,-128,0},{-74,-128,0},quay,37.f*scale);
    solid({11,-168,0},{119,-168,0},quay,29.f*scale);
    solid({40,-254,0},{128,-254,0},quay,23.f*scale);
    if(id==2)for(int k=0;k<4;++k)
        solid({-670.f+162*k,109,0},{-650.f+162*k,245,0},quay,21.f*scale);
    const auto pad=M11::Geo::Centre(id);
    const M11::Point address{pad.X,pad.Y,0};
    const auto icon=point(address);
    const float markerRadius=FMath::Max(6.f,pad.R*scale);
    const C stationInk=(n.Online()&M11::Bit(id))?Jade:Ivory;
    if(M11::Atlas[id].Pilot==M11::Badger)
        solid(address,M11::Geo::Mark(id,M11::Badger),A(stationInk,.86f),1.87f);
    if(inside(icon,markerRadius+6)){
        circle(float(icon.X),float(icon.Y),markerRadius,A(Black,.55f),markerRadius,8);
        circle(float(icon.X),float(icon.Y),markerRadius,stationInk,1.78f,8);
        if(inside(icon,18.f)&&icon.X<x+size-151&&
            (Q.ChartGain>=1.61f||M11::Atlas[id].Pilot!=M11::Heron)){
            label(ZNav::Port(id),float(icon.X)+markerRadius+17,float(icon.Y)-10,14,stationInk,120,Book,0,true);
        }
    }
    for(int i=0;i<M11::Geo::DishCount(id);++i){
        M11::Point p;
        if(!M11::Geo::Receiver(id,i,p))continue;
        const V iconP=point(p);
        if(inside(iconP,6)){
            const C tint=(n.Online()&M11::Bit(id))?Jade:Mute;
            circle(float(iconP.X),float(iconP.Y),3.04f,A(tint,.82f),1.36f,6);
        }
    }
    if(id==0){
        solid({-379,-497,0},{121,-497,0},A(Black,.44f),FMath::Max(4.1f,94*scale));
        solid({-379,-497,0},{121,-497,0},A(Ivory,.59f),FMath::Max(1.43f,26*scale));
        const V berth=point({-129,-497,0});
        if(inside(berth,51))mid(TEXT("A 07"),float(berth.X),float(berth.Y)-10,13,Ivory,65,Mono,true);
    }
    auto trace=[&](const M11::Trail& path,C ink){
        for(int i=1;i<path.Size;++i)solid(path.P[i-1],path.P[i],ink,2.23f);
    };
    if(n.Joined)for(int k=0;k<3;++k){
        if((n.Surveyed&n.Channel(k))==0)continue;
        trace(n.Path(id,k),A(White,.4f));
    }
    trace(n.Course,A(Jade,.86f));
    if(n.Course.Size)solid(n.Course.P[n.Course.Size-1],here,Jade,2.f);
    auto bearing=[&](M11::Point m,C ink,bool pin){
        const V delta=point(m)-vessel;
        const double steps=FMath::Clamp(delta.Size()/13.,1.,92.);
        for(int j=0;j<int(steps);++j){
            const V a=vessel+delta*(j/steps),b=vessel+delta*((j+.417)/steps);
            if(inside(a,2)&&inside(b,2))Pen.Line(a,b,A(ink,.76f),1.38f);
        }
        const auto dest=point(m);
        const float px=FMath::Clamp(float(dest.X),x+18,x+size-18);
        const float py=FMath::Clamp(float(dest.Y),y+18,y+size-18);
        circle(px,py,13,A(Navy,.74f),10.f,32);
        if(pin)plus(px,py,7,Lilac,2);else diamond(px,py,6.8f,Gold,2);
        circle(px,py,15,ink,1.81f,36);
        if(inside(dest,44.f)&&!pin)mid(FString::Printf(TEXT("%.0f m"),c.Distance(m)),px,py-42,15,ink,109,Mono,true);
    };
    if(known)bearing(n.Aim(),Gold,false);
    if(Q.MarkerSet)bearing(Q.MarkHere,Lilac,true);
    const V front(FMath::Sin(c.Bearing),-FMath::Cos(c.Bearing)),cross(-front.Y,front.X);
    const V origin(FMath::Clamp(vessel.X,double(x+11),double(x+size-11)),
        FMath::Clamp(vessel.Y,double(y+11),double(y+size-11)));
    circle(float(origin.X),float(origin.Y),10.81f,A(Navy,.75f),8.17f,28);
    for(int sign:{-1,1})Pen.Line(origin+front*12.,origin-front*7.+cross*(sign*7.6),Ivory,2.72f);
    Pen.Line(origin,origin-front*6.,Ivory,2.91f);
    label(TEXT("N"),x+34,y+31,16,Ivory,26,Mono,0,true);
    line(x+41,y+58,x+41,y+99,Ivory,1.91f);
    line(x+33,y+79,x+41,y+58,Ivory,2.03f);
    line(x+49,y+79,x+41,y+58,Ivory,2.03f);
    const float bar=spacing*scale;
    line(x+32,y+size-36,x+32+bar,y+size-36,White,2.39f);
    for(float u:{.0f,.5f,1.f})line(x+32+bar*u,y+size-43,x+32+bar*u,y+size-34,White,1.79f);
    label(Int(spacing)+TEXT(" m"),x+31,y+size-70,15,White,113,Mono,0,true);
    const float top=Y-337;
    label(TEXT("LOCAL CHART   /   ")+Digits(id+1),page,top,15,Jade,cols-97,Mono);
    end(PP_WORD("已暂停","Paused"),page+cols,top,15,Gold,107,Strong);
    label(ZNav::Port(id),page,top+36,43,Ivory,cols,Title);
    label(ZNav::Region(id),page,top+109,18,Mute,cols,Book);
    line(page,top+158,page+cols,top+158,A(Jade,.456f));
    diamond(page+8,top+207,6,Gold,2.f);
    label(ZNav::FieldTask(n),page+29,top+191,20,Gold,cols-30,Strong);
    if(known){
        label(PP_FORMAT("方位  %03.0f°     /     斜距  %.0f m","Bearing %03.0f°     /     Range %.0f m",
            PlotBearing(here,n.Aim()),n.Gap()),page,top+244,17,White,cols,Book);
    }else label(n.NeedsEcho()?PP_WORD("未定位   /   E 传感器扫描","Unknown   /   E   Sweep"):
        PP_WORD("已完成该载具的本地采集","Local survey complete"),page,top+244,17,Mute,cols,Book);
    const M11::Point readout=over?Q.ChartHit():Q.MarkerSet?Q.MarkHere:here;
    label(over?PP_WORD("指针坐标","Cursor"):Q.MarkerSet?PP_WORD("自定标记","Waypoint"):PP_WORD("载具坐标","Vehicle"),
        page,top+319,17,over?White:Q.MarkerSet?Lilac:Jade,cols*.657f,Strong);
    end(FString::Printf(TEXT("%.1f x"),Q.ChartGain),page+cols,top+319,16,Jade,102,Mono);
    label(FString::Printf(TEXT("N  %+.0f     E  %+.0f     /    %.0f m"),readout.X,readout.Y,c.Distance(readout)),
        page,top+354,17,White,cols,Mono);
    line(page,top+409,page+cols,top+409,A(White,.294f));
    wrap(PP_WORD("点击海图留标，右键清除。滚轮缩放。紫色十字只指示方向，G 辅助仍驶向任务点。",
        "Click to mark, right-click to clear. Scroll to zoom. Purple marks guide hand steering. G follows the mission."),
        page,top+432,cols,17.6f,Mute,1.43f);
    button(page,top+553,57,44,TEXT("−"),U::MeridianControl,ZNav::ScaleChart,Jade,false,0,false,-1);
    button(page+69,top+553,57,44,TEXT("+"),U::MeridianControl,ZNav::ScaleChart,Jade,false,0,false,1);
    button(page+146,top+553,cols-146,44,PP_WORD("清除标记","Clear marker"),U::MeridianControl,ZNav::ClearAnchor,Lilac);
    button(page,top+622,cols,58,PP_WORD("M    返回驾驶","M    Return to helm"),U::MeridianControl,ZNav::OpenChart,Jade,true);
}
}
