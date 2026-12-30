// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
namespace Courses=MeridianText;
void Frame::mRoutes(float x,float y,float w){
    const auto& n=J.Planet;
    const int site=n.Site;
    const int k=FMath::Clamp(Q.ChartEntry,0,2);
    const bool online=(n.Online()&M11::Bit(site))!=0;
    const bool active=n.Service(site)==k;
    const auto& path=n.Path(site,k);
    const bool known=path.Size>1;
    label(PP_WORD("复航计划","Route memory"),x,y,30,Ivory,w-92,Title);
    end(Courses::Port(site),x+w,y+17,15,Gold,123,Strong);
    const TCHAR* badges[]={PP_WORD("岩獾","Badger"),PP_WORD("白鹭","Heron"),PP_WORD("海燕","Petrel")};
    for(int i=0;i<3;++i){
        float px=x+w*i/3.f,width=w/3.f-7;
        bool hot=hit(px,y+67,width,45,U::MeridianControl,Courses::Ledger,0,false,i);
        C ink=hot?Ivory:i==k?Gold:n.Path(site,i).Size?Jade:Mute;
        mid(badges[i],px+width*.5f,y+75,16,ink,width-33,Strong);
        if(n.Service(site)==i)diamond(px+width-12,y+87,3.87f,Jade);
        line(px,y+109,px+width,y+109,A(ink,.68f),k==i?2.15f:1.f);
    }
    const auto a=M11::Geo::Dock(site,k),b=M11::Geo::Mark(site,k);
    float minX=FMath::Min(a.X,b.X),minY=FMath::Min(a.Y,b.Y),maxX=FMath::Max(a.X,b.X),maxY=FMath::Max(a.Y,b.Y);
    for(int j=0;j<path.Size;++j){
        const auto m=path.P[j];
        minX=FMath::Min(minX,m.X);minY=FMath::Min(minY,m.Y);
        maxX=FMath::Max(maxX,m.X);maxY=FMath::Max(maxY,m.Y);
    }
    const float ly=y+145,height=131;
    float scale=FMath::Min((w-54)/(maxX-minX+32),height/(maxY-minY+62));
    auto screen=[&](M11::Point p){
        return V(x+w*.5f+(p.X-.5f*(minX+maxX))*scale,
            ly+height*.5f+(p.Y-.5f*(minY+maxY))*scale);
    };
    for(int col=0;col<27;++col){
        float px=x+w*(col+.5f)/27;
        line(px,ly-7,px,ly+height+7,A(Mute,col%3?.086f:.177f));
    }
    for(int row=0;row<10;++row){
        float py=ly-5+(height+11)*row/9;
        line(x,py,x+w,py,A(Mute,row%3?.086f:.168f));
    }
    for(int row=0;row<5;++row){
        V last(0.,0.);
        for(int j=0;j<44;++j){
            float r=j/43.f;
            float u=FMath::Lerp(minX,maxX,r);
            float alto=M11::Geo::Bed(site,u,M11::Mix(a.Y,b.Y,r)+34.f*(row-2));
            float lift=17.f*FMath::Sin(r*7.1+row*.52)+13.f*M11::Geo::Relief(r*9,row*.337f);
            V p(x+r*w,ly+height*(row+.66)/5.6+lift-FMath::Clamp(alto*.119f,-6.f,22.f));
            if(j)Pen.Line(last,p,A(k==M11::Petrel?Blue:Jade,.134f),1.13f);
            last=p;
        }
    }
    V start=screen(a),endp=screen(b);
    if(known){
        for(int j=1;j<path.Size;++j){
            V p=screen(path.P[j-1]),q=screen(path.P[j]);
            Pen.Line(p,q,A(Black,.81f),4.1f);
            Pen.Line(p,q,active?Jade:Gold,1.72f);
            if(j%4==0)circle(p.X,p.Y,2.34f,White,1.14f,13);
        }
        endp=screen(path.P[path.Size-1]);
        float phase=FMath::Frac(Q.PlanetAge/(active?4.23f:6.38f));
        V unit=screen(path.At(phase));
        circle(unit.X,unit.Y,6.3f,A(Ivory,.552f),1.5f,32);
        diamond(unit.X,unit.Y,3.46f,Ivory,2.f);
    }else{
        for(int j=0;j<16;++j)Pen.Line(FMath::Lerp(start,endp,j/16.),FMath::Lerp(start,endp,(j+.44)/16.),A(Mute,.77f),1.41f);
    }
    circle(start.X,start.Y,5.8f,Jade,1.97f,30);
    diamond(endp.X,endp.Y,7.42f,Gold,1.79f);
    label(known?PP_FORMAT("已记录   %.0f m","Recorded   %.0f m",path.Travel):FString(PP_WORD("尚无记录","No track yet")),x,y+307,16,White,w*.58f,Strong);
    if(known){
        auto flow=n.Output(site,k);
        FString yield=k==M11::Heron?PP_FORMAT("每日  %+d 电力","%+d power per day",flow[0]):
            PP_FORMAT("每日  %+d %s   %+d 电力","%+d %s   %+d pwr / d",flow[n.Economy(k)],Courses::Goods(n.Economy(k)),flow[0]);
        end(yield,x+w,y+307,14,Jade,w*.55f,Book);
    }
    const bool studied=(n.Finds&n.Channel(k))!=0;
    const auto desc=!online?PP_WORD("和这座前哨重新建立通信后，就能下发无人运输指令。","Reconnect this station to transmit a route."):
        !known?PP_WORD("驾驶到第一处设备并接驳。主控会记住沿途轨迹，委派无人车队每天复航。","Pilot to the first instrument and connect. Teach a route for a daily autonomous run."):
        active&&studied?PP_WORD("野外记录已纳入计划。复航每天额外提供 1 测绘。","Field note integrated. Each run earns one extra data."):
        active?PP_WORD("复航占用一条专线。取回同一航线的野外记录，每日可再得 2 份产出和 1 测绘。","One priority link in use. A field note boosts daily yield by 2 goods and 1 data."):
        n.Reserved(site)?PP_WORD("替换本站的专线任务，消耗 1 电力。更短的航路会减少每日能耗。","Use 1 power to replace this station's assignment. Shorter routes use less power."):
        PP_WORD("消耗 1 电力，分配一条专线。风暴断网会让车队停运。","Spend 1 power to assign one priority link. Blackouts stand the fleet down.");
    wrap(desc,x,y+365,w,16.37f,White,1.43f);
    if(known){
        if(active){
            mAction(x,y+450,w*.5f-6,45,PP_WORD("重新录制","Retrain"),M11::Teach,k,Mute);
            mAction(x+w*.5f+6,y+450,w*.5f-6,45,PP_WORD("停止复航","Stand down"),M11::Route,k,Amber);
            mAction(x,y+511,w,57,PP_WORD("接入复航镜头","Ride with fleet"),M11::Monitor,k,Jade,true,true);
        }else{
            mAction(x,y+452,w,44,PP_WORD("重新驾驶并记录","Pilot a replacement route"),M11::Teach,k,Mute);
            mAction(x,y+514,w,55,PP_WORD("交由车队复航","Assign autonomous fleet"),M11::Route,k,Jade,true,true);
        }
    }else{
        bool access=online||M11::Atlas[site].Pilot==k;
        if(access)mAction(x,y+514,w,55,PP_WORD("驾驶并记录","Drive and record"),M11::Field,k,Gold,true,true);
    }
}
}
