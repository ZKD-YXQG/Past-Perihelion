// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PrismOutlook.h"

namespace P7Draw{
void Frame::outlook(){
    const int selected=Q.TestHeat;
    const P::Outlook prediction(S,selected),base(S,S.Heater);
    const int n=prediction.Span;
    const float x=X-517,y=Y-382+18*(1-In),w=1034;
    const auto& last=prediction.Time[n];
    panel(x-32,y-14,1098,790,Jade,.976f);
    heading(x,y+12,w,PP_WORD("下一班的温度","The next watch"),TEXT("EOS    /    THERMAL OUTLOOK"),Jade);
    const TCHAR* source=S.Lina?PP_WORD("林娜","Lina"):S.On(P::Forecast)?PP_WORD("测风桅","Wind mast"):S.A[P::Pilot].Awake?PP_WORD("驾驶员","Pilot"):PP_WORD("舱外传感器","Hull sensors");
    end(PP_FORMAT("%s   /   预警范围 %d h","%s   /   Forecast range %d h",source,S.Warning()/P::Hours),x+w-70,y+47,16,Jade,508,Strong);
    for(int k=0;k<3;++k){
        FString text=k==0?PP_WORD("1   保底供暖","1   Low heat"):k==1?PP_WORD("2   正常供暖","2   Normal heat"):PP_WORD("3   强热","3   Boost");
        if(k==S.Heater)text+=PP_WORD("    ·    当前","    ·    Active");
        button(x+347*k,y+108,336,47,text,U::TrialHeat,k,Amber,selected==k);
    }
    float l=x+29,top=y+226,gw=966,h=235;
    rect(x,top-7,w,h+14,A(Blue,.043f));
    const int span=FMath::Max(1,n);
    const float dx=gw/float(span);
    const float cap=FMath::Max(1.f,S.MaxCharge());
    const float hi=29.f;
    const float lo=FMath::Min(-11.f,FMath::Min(prediction.MinTemp,base.MinTemp)-1.f);
    auto ty=[&](float temp){return top+h*(1.f-Sat((temp-lo)/(hi-lo)));};
    auto cy=[&](float stored){return top+h*(1.f-Sat(stored/cap));};
    auto key=[&](float px,FString word,C color,bool broken=false){
        if(broken){
            line(px,y+189,px+8,y+189,color,2.3f);
            line(px+13,y+189,px+21,y+189,color,2.3f);
        }else line(px,y+189,px+21,y+189,color,3.2f);
        label(word,px+32,y+178,15,color,201,Strong);
    };
    key(l,PP_WORD("储电   kWh","Charge  kWh"),Jade);
    key(l+204,PP_WORD("舱温   °C","Cabin   °C"),Amber);
    key(l+414,PP_WORD("寒潮强度","Storm intensity"),Blue);
    if(selected!=S.Heater)key(l+672,PP_WORD("当前档位","Active setting"),Mute,true);
    float play=Ease(Q.PageAge/.467f);
    for(int i=1;i<=n;++i){
        float a=l+(i-1)*dx;
        float level=prediction.Time[i].Storm;
        if(level>.001f)rect(a,top+h*(1-level),dx+.3f,h*level,A(Blue,.126f+.09f*level));
    }
    for(int i=0;i<=4;++i){
        float col=l+i*gw/4.f;
        line(col,top,col,top+h,A(Mute,.269f));
        float row=top+h*i/4.f;
        line(l,row,l+gw,row,A(Mute,.169f));
        mid(i==0?PP_WORD("现在","Now"):FString::Printf(TEXT("+%.1f h"),n*i/(4.f*P::Hours)),
            col,top+h+19,14,White,83,i==0?Book:Mono);
    }
    float cold=ty(-4.f);
    line(l,cold,l+gw,cold,A(Red,.48f),1.15f);
    label(TEXT("−4°C"),l+7,cold-21,13,Red,60,Strong);
    label(TEXT("28°C"),l+4,top+3,13,Amber,63,Strong);
    end(FString::FromInt(int(cap))+TEXT(" kWh"),l+gw-4,top+3,13,Jade,121,Mono);
    auto trace=[&](const P::Outlook& p,bool compare){
        const int endIndex=FMath::Min(FMath::Min(p.Span,n),FMath::CeilToInt(play*n));
        for(int i=1;i<=endIndex;++i){
            float a=l+(i-1)*dx;
            const auto& m=p.Time[i-1];const auto& b=p.Time[i];
            float k=compare?.59f:1.f;
            line(a,cy(m.Charge),a+dx*k,cy(FMath::Lerp(m.Charge,b.Charge,k)),A(Jade,compare?.56f:.972f),compare?1.5f:3.2f);
            line(a,ty(m.Temp),a+dx*k,ty(FMath::Lerp(m.Temp,b.Temp,k)),A(Amber,compare?.56f:.972f),compare?1.5f:3.2f);
        }
        if(!compare){
            circle(l+endIndex*dx,cy(p.Time[endIndex].Charge),6.f,Jade,2.6f);
            circle(l+endIndex*dx,ty(p.Time[endIndex].Temp),6.f,Amber,2.6f);
        }
    };
    if(S.Heater!=selected)trace(base,true);
    trace(prediction,false);
    int cursor=n;
    if(Q.Pointer.X/K>=l&&Q.Pointer.X/K<=l+gw&&Q.Pointer.Y/K>=top&&Q.Pointer.Y/K<=top+h){
        cursor=FMath::Clamp(FMath::RoundToInt((Q.Pointer.X/K-l)/dx),0,n);
        const float ax=l+cursor*dx;
        line(ax,top,ax,top+h,White,1.4f);
        const float ox=FMath::Clamp(ax-87,l,l+gw-173);
        rect(ox,top+7,173,29,A(Navy,.908f));
        mid(N::At(S.Clock+cursor),ox+86,top+12,14,White,161,Mono);
    }
    const auto& pick=prediction.Time[cursor];
    info(x,y+516,250,54,PP_WORD("储电","Charge"),F(pick.Charge)+TEXT(" kWh"),Jade);
    info(x+261,y+516,250,54,PP_WORD("舱温","Cabin"),F(pick.Temp)+TEXT("°C"),pick.Temp< -4?Red:Amber);
    info(x+522,y+516,250,54,PP_WORD("饮水","Water"),F(pick.Water)+TEXT(" L"),last.Water<.01f?Red:Blue);
    info(x+783,y+516,250,54,PP_WORD("口粮","Meals"),F(pick.Meals),last.Meals<.01f?Red:Green);
    label(PP_FORMAT("最低储电  %.1f kWh    /    最低舱温  %.1f°C","Minimum charge  %.1f kWh    /    Minimum cabin temperature  %.1f°C",prediction.MinCharge,prediction.MinTemp),
          x,y+589,18,prediction.FirstDark>=0||prediction.FirstShort>=0||prediction.FirstCold>=0?Red:Ivory,992,Strong);
    const TCHAR* limit=prediction.Decision?PP_WORD("推演停在下一项船员决定之前。","Calculation stops for the next crew decision."):
        prediction.Terminal?PP_WORD("推演期内将触发生存期限或失守。","A failure or deadline falls within this window."):
        prediction.Offline?PP_WORD("推演停在林娜触发低电量休眠时。","Projection stops at Lina’s low-power shutdown."):
        S.Auto?PP_WORD("预测包含已授权的自动调暖和除冰。","Includes authorised heating and de-icing."):
        PP_WORD("假设维持现有任务，时间没有推进。","Assumes current orders. Time stays paused.");
    label(limit,x,y+633,16,White,1015);
    button(x,y+691,226,53,PP_WORD("返回","Back"),U::Close);
    button(x+580,y+691,451,53,S.Heater!=selected?PP_WORD("采用此档位","Apply heat setting"):PP_WORD("正在使用此档位","Already active"),
        S.Heater!=selected?U::AdoptHeat:0,selected,Amber,S.Heater!=selected,.493f,true);
}
}
