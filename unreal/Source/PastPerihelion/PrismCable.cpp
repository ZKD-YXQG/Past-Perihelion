// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PrismLeads.h"
#include "PrismDecks.inc"

// X-ray annotations. The same model-space conductor can be seen from either
// side of a bulkhead. Clip in chart space, not by dropping an off-screen end.
namespace {
using P7Draw::V;
bool ClipLeader(const V& p,const V& d,double width,double bottom,double& lo,double& hi){
    auto clip=[&](double x,double v,double a,double b){
        if(FMath::Abs(v)<1.e-5)return a<=x&&x<=b;
        const double r=(a-x)/v,s=(b-x)/v;
        lo=FMath::Max(lo,FMath::Min(r,s));hi=FMath::Min(hi,FMath::Max(r,s));
        return lo<hi;
    };
    return clip(p.X,d.X,14.,width-14.)&&clip(p.Y,d.Y,158.,bottom);
}
}
namespace P7Draw {
void Frame::leads(FVector origin,float edge,float band){
    using namespace PPLeads;
    const auto& entry=Rooms[Q.DeckIndex];
    const auto* pc=Cast<APlayerController>(Q.GetController());
    if(!pc)return;
    auto point=[&](FVector at,V& screen){
        if(!pc->ProjectWorldLocationToScreen(origin+at*100.,screen,true))return false;
        screen/=K;
        return !screen.ContainsNaN();
    };
    const float trim=band-91.f;
    auto beam=[&](Span path,C ink){
        FVector last=Along(path,0);
        V p(0.,0.);bool visible=point(last,p);
        const float gap=path.Metres/FMath::Clamp(FMath::CeilToInt(path.Metres/33.f),2,15);
        double arcLength=0;
        double cursor=FMath::Fmod(Q.WorkAge*FMath::Clamp(path.Metres*.13f,6.f,24.f),gap);
        for(int i=1;i<path.Size;++i){
            const FVector knot=Along(path,i);
            const double metres=(knot-last).Size();
            V b(0.,0.);const bool show=point(knot,b);
            const auto v=b-p;
            double lo=0.,hi=1.;
            if(show&&visible&&v.SizeSquared()>.17&&ClipLeader(p,v,W,trim,lo,hi)){
                const V a1=p+v*lo,a2=p+v*hi;
                line(a1.X,a1.Y,a2.X,a2.Y,A(Black,.8f),5.1f);
                line(a1.X,a1.Y,a2.X,a2.Y,A(ink,.94f),2.42f);
            }
            // Interpolate in metres before perspective projection. Uniform
            // spacing in pixels would jump on vertical risers and tight bends.
            while(cursor<arcLength+metres){
                V at;
                if(point(FMath::Lerp(last,knot,(cursor-arcLength)/metres),at)
                    &&at.Y>159&&at.Y<trim&&at.X>15&&at.X<W-15){
                    diamond(at.X,at.Y,5,Black,3);diamond(at.X,at.Y,4.3f,ink,2.3f);
                    diamond(at.X,at.Y,2.2f,Ivory,2.3f);
                }
                cursor+=gap;
            }
            arcLength+=metres;last=knot;p=b;visible=show;
        }
    };
    if(Q.WorkTrace==2)beam(entry.Power,Gold);
    if(Q.WorkTrace==3){beam(entry.Inlet,Jade);beam(entry.Return,C(1.f,.377f,.241f));}
    V occupied[5];int used=0;
    auto pin=[&](FVector pos,const FString& title,C colour,int action,int direction){
        V at;
        if(!point(pos,at)||at.X<19||at.X>W-19||at.Y<154||at.Y>trim)return;
        const float side=at.X<X?-1.f:1.f;
        float tx=0,ty=0;
        bool found=false;
        for(int i=0;i<32&&!found;++i){
            const float rise=94.f+52.f*((i/4)%4);
            const float shift=99.f+111.f*(i/16);
            tx=FMath::Clamp(float(at.X)+side*((i/2)%2?-shift:shift),edge+82,W-edge-82);
            ty=FMath::Clamp(float(at.Y)+rise*direction*(i%2?-1:1),189.f,trim-22.f);
            if(FMath::Abs(ty-at.Y)<47&&FMath::Abs(tx-at.X)<102)continue;
            found=true;
            for(int j=0;j<used;++j)
                if(FMath::Abs(tx-occupied[j].X)<166&&FMath::Abs(ty-occupied[j].Y)<54)found=false;
        }
        if(!found||used>=int(UE_ARRAY_COUNT(occupied)))return;
        occupied[used++]=V(tx,ty);
        const bool over=hit(tx-81,ty-23,162,46,U::WorksAdjust,action);
        const C ink=over?White:colour;
        const float ay=ty+(at.Y>ty?17.f:-17.f);
        line(at.X,at.Y,tx,ay,A(Black,.87f),3.8f);
        line(at.X,at.Y,tx,ay,A(ink,.88f),1.19f);
        circle(at.X,at.Y,8,Black,4.f);circle(at.X,at.Y,8,ink,1.7f);
        diamond(at.X,at.Y,3.f,ink,1.9f);
        fade(tx-81,ty-20,162,40,A(Black,.94f),true);
        line(tx-72,ty+16,tx+72,ty+16,ink,1.61f);
        mid(title,tx,ty-13,16,over?White:Ivory,144,Mono,true);
    };
    if(Q.WorkTrace==1){
        for(int j=0;j<entry.Count;++j){
            const auto port=Links[entry.First+j];
            const bool below=port.To>Q.DeckIndex;
            FString caption=KeplerAtlas::Ledger[port.To].Key;
            if(port.Style==3)caption=(below?TEXT("DN    D"):TEXT("UP    D"))+Digits(5+port.To/30);
            else if(port.Style==1)caption=TEXT("R   ")+caption;
            else if(port.Style==2)caption=TEXT("X   ")+caption;
            pin(At(port.Pin),caption,port.Style==3?Blue:port.Style==1?Jade:Gold,
                100+j,port.Style==3?(below?1:-1):j%2?-1:1);
        }
    }else{
        const auto tag=KeplerAtlas::Ledger[Q.DeckIndex].Key;
        const bool bus=Q.WorkTrace==2;
        const auto plant=bus?(Q.DeckIndex%2?TEXT("RX-S"):TEXT("RX-P")):TEXT("ENV-P");
        const C ink=bus?Gold:Jade;
        for(int i=1;i<=Q.WorkTrace;++i){
            if(Q.WorkAnchor&&Q.WorkAnchor!=i)continue;
            pin(EndPoint(entry,Q.WorkTrace,i),i==1?plant:i==2?tag:TEXT("ENV-S"),
                i==3?C(1.f,.377f,.241f):ink,14+i,i==1?1:-1);
        }
    }
}
}
