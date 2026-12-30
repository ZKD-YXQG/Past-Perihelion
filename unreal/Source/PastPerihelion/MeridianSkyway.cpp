// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
namespace Skyway {
const TCHAR* TitleOf(int i){
    if(i==0)return PP_WORD("授时星座","Timekeepers");
    if(i==1)return PP_WORD("种子方舟","Seed vault");
    return PP_WORD("返航灯","Wayfinder");
}
C Hue(int i){return i==0?Blue:i==1?Jade:Gold;}
}
void Frame::mTraces(){
    const auto& n=J.Planet;
    if(!n.Completed())return;
    const FVector camera=Q.LastEye/10000.;
    const auto view=Q.Lens->GetComponentRotation();
    const double focal=X/FMath::Tan(FMath::DegreesToRadians(Q.Lens->FieldOfView*.5f));
    auto screen=[&](const FVector& p,V& out){
        FVector local=view.UnrotateVector(p-camera);
        if(local.X<=.01)return false;
        const FVector toward=(p-camera).GetSafeNormal();
        const float at=float(-FVector::DotProduct(camera,toward));
        if(at>0&&at<float((p-camera).Size())&&(camera+at*toward).Size()<1.003)return false;
        out=V(X+local.Y*focal/local.X,Y-local.Z*focal/local.X);
        return out.X>200.&&out.X<W-492&&out.Y>114&&out.Y<D-138;
    };
    for(int orbit=0;orbit<3;++orbit){
        const bool built=n.Star(orbit),pending=n.Running==orbit;
        if(!built&&!pending)continue;
        const auto tint=Skyway::Hue(orbit);
        const FRotator plane=FRotator(12.+orbit*19.6,51.+orbit*71.,orbit*31.-15.);
        double radius=1.092+orbit*.069;
        const double covered=built?1.:1.-double(n.DurationLeft)/n.TripDays(orbit);
        auto pos=[&](double q){return plane.RotateVector(FVector(FMath::Cos(q)*radius,FMath::Sin(q)*radius,0));};
        V old(0,0);bool have=false;
        for(int j=0;j<=156;++j){
            V p;
            const double u=j/156.;
            if(!screen(pos(u*UE_DOUBLE_PI*2.),p)){have=false;continue;}
            const bool intact=covered>=u;
            if(have&&(intact||j%8<4))Pen.Line(old,p,A(tint,intact?.64f:.29f),intact?1.31f:1.03f);
            old=p;have=true;
        }
        const int count=orbit==0&&built?3:1;
        for(int j=0;j<count;++j){
            V p;
            if(!screen(pos(Q.PlanetAge*(.135+.042*orbit)+j*2.094+orbit+.217*n.Day),p))continue;
            const float r=10+3*FMath::Sin(Time*2);
            circle(p.X,p.Y,r,A(tint,.54f),1.52f,24);
            diamond(p.X,p.Y,4.5f,Ivory,1.94f);
            if(orbit!=2){
                line(p.X-11,p.Y,p.X-5,p.Y,tint,3.2f);line(p.X+5,p.Y,p.X+11,p.Y,tint,3.2f);
            }
        }
    }
}
void Frame::mMission(float x,float y,float w){
    const auto& n=J.Planet;
    const int k=FMath::Clamp(Q.ActiveTech,0,2);
    const bool done=n.Star(k);
    auto ink=Skyway::Hue(k);
    label(PP_WORD("轨道船厂","Orbital yard"),x,y,31,Ivory,w-105,Title,0,true);
    end(FString::Printf(TEXT("%02d   /   03"),M11::Count(n.Deployed)),x+w,y+15,15,Gold,119,Mono,true);
    const auto resolution=n.Answer(M11::Orbit)==1?PP_WORD("守望网保护中继。熔线和长夜台同时在线才可升轨。","Watch net protects relays. Cinder and Vigil must stay online."):
        PP_WORD("船坞加速升轨，每项工程缩短一天。维持熔线和长夜台在线。","Each launch is one day faster. Keep Cinder and Vigil online.");
    wrap(resolution,x,y+68,w,16.72f,White,1.44f);
    for(int i=0;i<3;++i){
        const float ry=y+167+59*i;
        bool hot=hit(x,ry-2,w,51,U::MeridianControl,MeridianText::ProjectPage,0,false,i);
        const C tint=Skyway::Hue(i);
        if(k==i||hot)fade(x,ry-2,w,51,A(tint,.163f),true);
        diamond(x+15,ry+21,k==i?5.2f:3.31f,tint,1.47f);
        label(Skyway::TitleOf(i),x+33,ry+8,18,k==i?Ivory:White,w-195,k==i?Strong:Book);
        const auto state=n.Star(i)?FString(PP_WORD("在轨","In orbit")):n.Running==i?
            PP_FORMAT("还需 %d 天","%d days left",n.DurationLeft):PP_FORMAT("%d 天","%d days",n.TripDays(i));
        end(state,x+w-14,ry+12,15,n.Running==i||n.Star(i)?tint:Mute,171,Book);
        float length=n.Running==i?1.f-float(n.DurationLeft)/n.TripDays(i):n.Star(i)?1.f:0.f;
        bar(x,ry+47,w,2,length,tint);
    }
    if(n.Answered()&&k==2){
        const bool earth=n.Answer(M11::ReplyAtDawn)==1;
        label(earth?PP_WORD("地球的雨","Rain on Earth"):PP_WORD("曙光的清晨","Dawn on Eos"),x,y+371,23,Gold,318,Title);
        wrap(earth?PP_WORD("六座前哨的窗户同时起雾。林线以北已经十一年没人听过雨了。","Windows mist over at six stations. North of the tree line, nobody has heard rain for eleven years."):
            PP_WORD("新的声音会随下一班船回到地球。第一声鸟鸣被标记成了曙光的零时。","The next ship will take this recording home. The first bird call marks midnight on Eos."),x,y+426,w,16.45f,White,1.46f);
        button(x,y+517,w,48,PP_WORD("重听广播","Play the broadcast"),U::MeridianControl,MeridianText::Broadcast,Gold,true,0,true);
        return;
    }
    const TCHAR* use=k==0?PP_WORD("行星网络将多出一条专线。空中记录可降低测绘需求。","Gain one priority link. Aerial notes reduce the data cost."):
        k==1?PP_WORD("每天额外提供 4 份补给。潮汐样本能减少发射所需的种苗。","Four extra stores daily. Sea samples reduce the launch supply cost."):
        PP_WORD("重开七号泊位，每天增加 2 测绘。陆上记录可以节约合金。","Reopen berth Seven and gain 2 data per day. Land surveys save alloy.");
    wrap(use,x,y+368,w,16.56f,White,1.51f);
    auto fee=n.Price(M11::Commission,k);
    const bool outage=(n.Online()&48)!=48;
    label(done?FString(PP_WORD("永久运行   /   产出已结算","Online   /   Yield active")):n.Running==k?
        FString(outage||n.Short?PP_WORD("暂停中，请恢复通信和供给。","Paused. Restore links and supplies."):PP_WORD("保持供电，逐日推进。","Maintain supply. Advance a day.")):
        MeridianText::Cost(fee),x,y+464,15.21f,done?Jade:ink,w,Strong);
    const auto okay=n.Check(M11::Commission,k);
    auto hint=done?PP_WORD("部署完成","Deployed"):outage?PP_WORD("需要熔线与长夜台","Need Cinder and Vigil"):
        n.Running==k?PP_WORD("工程进行中","In progress"):okay==M11::Ok?PP_WORD("批准发射","Commission flight"):MeridianText::Deny(okay);
    mAction(x,y+515,w,53,hint,M11::Commission,k,ink,okay==M11::Ok,true);
}
}
