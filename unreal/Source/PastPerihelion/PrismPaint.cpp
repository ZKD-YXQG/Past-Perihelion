// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "MediaTexture.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"

namespace P7Draw {
class FInk final:public FCanvasTextItem{
public:
    using FCanvasTextItem::FCanvasTextItem;
    double Width()const{return GetTextSize(1.f).X;}
};
static TSharedPtr<const FCompositeFont> Font(Typeface face){
    auto custom=[](FString name){
        FString path=FPaths::ProjectContentDir()/TEXT("Typography")/(name+TEXT(".ttf"));
        return MakeShared<FCompositeFont>(FName(TEXT("Regular")),path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    };
    static const auto Regular=custom(TEXT("PrismDeck"));
    static const auto Semibold=custom(TEXT("PrismDeckStrong"));
    static const auto Serif=custom(TEXT("PrismDisplay"));
    static const auto Fixed=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansMono.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    return face==Title?Serif:face==Strong?Semibold:face==Mono?Fixed:Regular;
}
Frame::Frame(APrismHUD& hud,APrismPawn& pilot,UCanvas* c):H(hud),Q(pilot),Canvas(c),J(pilot.J),S(J.S){
    K=FMath::Max(.23f,FMath::Min(c->ClipX/1600.f,c->ClipY/900.f));
    W=c->ClipX/K;D=c->ClipY/K;X=W*.5f;Y=D*.5f;Time=Q.Uptime;Tm=Q.PhaseAge;
    In=Ease(Q.PageAge/.279f);FlyIn=Ease(Tm/.604f);En=PPText::English();
    Q.Screen={c->ClipX,c->ClipY};Q.Buttons.Reset();Q.KeyButton={};
}
void Frame::line(float x,float y,float x1,float y1,C c,float px)const{
    H.DrawLine(x*K,y*K,x1*K,y1*K,c,FMath::Max(1.f,px*K));
}
void Frame::rect(float x,float y,float w,float h,C c)const{
    if(w>0&&h>0&&c.A>.002f)H.DrawRect(c,x*K,y*K,w*K,h*K);
}
void Frame::rim(float x,float y,float w,float h,C c,float px)const{
    line(x,y,x+w,y,c,px);line(x+w,y,x+w,y+h,c,px);line(x+w,y+h,x,y+h,c,px);line(x,y+h,x,y,c,px);
}
void Frame::fade(float x,float y,float w,float h,C c,bool across,bool reverse,int strips)const{
    strips=FMath::Clamp(strips,2,9);
    TArray<FCanvasUVTri> triangles;triangles.Reserve(2*strips);
    auto tint=[&](float t){float u=reverse?1.f-t:t;return A(c,1.f-u*u*(3.f-2.f*u));};
    auto pos=[&](float t,float d){return V(x+w*(across?t:d),y+h*(across?d:t))*K;};
    for(int j=0;j<strips;++j){
        float t=float(j)/strips,v=float(j+1)/strips;
        FCanvasUVTri a{},b{};
        a.V0_Pos=pos(t,0);a.V1_Pos=pos(t,1);a.V2_Pos=pos(v,1);
        b.V0_Pos=pos(t,0);b.V1_Pos=pos(v,1);b.V2_Pos=pos(v,0);
        a.V0_Color=a.V1_Color=b.V0_Color=tint(t);
        a.V2_Color=b.V1_Color=b.V2_Color=tint(v);
        triangles.Add(a);triangles.Add(b);
    }
    // Ask the Engine API for its flat tile. This keeps the same renderer
    // texture on game and cook hosts without linking RenderCore globals.
    const FCanvasTileItem tile(V::ZeroVector,V(1.,1.),C::White);
    FCanvasTriangleItem item(triangles,tile.Texture);
    item.BlendMode=SE_BLEND_Translucent;
    Canvas->DrawItem(item);
}
void Frame::arc(float x,float y,float r,float begin,float last,C c,float px,int steps)const{
    if(last-begin<.021f)return;
    double a=FMath::DegreesToRadians(double(begin));
    V previous(x+r*FMath::Sin(a),y-r*FMath::Cos(a));
    for(int j=1;j<=steps;++j){
        double angle=FMath::DegreesToRadians(double(begin)+(last-begin)*j/steps);
        V now(x+r*FMath::Sin(angle),y-r*FMath::Cos(angle));
        line(previous.X,previous.Y,now.X,now.Y,c,px);previous=now;
    }
}
void Frame::plus(float x,float y,float r,C c,float size)const{
    line(x-r,y,x+r,y,c,size);line(x,y-r,x,y+r,c,size);
}
void Frame::diamond(float x,float y,float r,C c,float size)const{
    line(x-r,y,x,y-r,c,size);line(x,y-r,x+r,y,c,size);line(x+r,y,x,y+r,c,size);line(x,y+r,x-r,y,c,size);
}
void Frame::logo(float x,float y,float r,C c)const{
    for(float sign:{-1.f,1.f}){
        line(x+sign*r,y+.611f*r,x,y-r,c,1.95f);
        line(x+sign*r,y+.611f*r,x+sign*r*.3f,y+.473f*r,c,1.95f);
        line(x+sign*.673f*r,y+.036f*r,x,y+r,A(c,.63f),1.41f);
        line(x+sign*.51f*r,y-.133f*r,x,y+.521f*r,A(c,.7f));
    }
    diamond(x,y,r*.192f,c,1.83f);
    for(int i=0;i<40;i++){
        auto pt=[&](float a){return V(x,y)+V(FMath::Cos(a)*1.336*r,FMath::Sin(a)*.238*r).GetRotated(-21);};
        auto p=pt(i*.15708f),q=pt((i+1)*.15708f);
        line(p.X,p.Y,q.X,q.Y,A(c,i<18?.816f:.267f),1.21f);
    }
}
void Frame::icon(int id,float x,float y,float r,C c)const{
    auto v=[&](float a,float b,float u,float w,float px=1.51f){line(x+a*r,y+b*r,x+u*r,y+w*r,c,px);};
    switch(id){
    case 0: // power
        v(-.11f,.99f,.19f,.12f);v(.19f,.12f,-.644f,.12f);v(-.644f,.12f,.236f,-.99f);
        v(.236f,-.99f,-.021f,-.159f);v(-.021f,-.159f,.696f,-.159f);v(.696f,-.159f,-.11f,.99f);break;
    case 1: // water
        v(0,-1,-.571f,-.051f);v(0,-1,.571f,-.051f);arc(x,y+.241f*r,r*.647f,62,298,c,1.59f,17);v(.27f,.31f,.18f,.48f);break;
    case 2: // heat
        v(0,-.74f,0,.311f,2);circle(x,y+.498f*r,.399f*r,c,1.7f,12);v(-.29f,-.71f,-.29f,.18f);v(.29f,-.71f,.29f,.18f);
        arc(x,y-.71f*r,.29f*r,270,450,c,1.5f,8);v(.46f,-.39f,.77f,-.39f);v(.46f,-.09f,.65f,-.09f);break;
    case 3: // organics
        v(-.51f,.833f,.533f,-.596f);v(-.439f,.651f,-.684f,-.099f);v(-.684f,-.099f,-.201f,-.744f);
        v(-.201f,-.744f,.739f,-.866f);v(.739f,-.866f,.711f,.096f);v(.711f,.096f,.13f,.649f);v(.13f,.649f,-.439f,.651f);v(-.031f,.127f,.391f,.086f);break;
    case 4: // ingots
        diamond(x,y-.391f*r,r*.52f,c,1.79f);diamond(x-.448f*r,y+.362f*r,r*.52f,c,1.7f);diamond(x+.448f*r,y+.362f*r,r*.52f,c,1.7f);break;
    case 5: // processor
        rim(x-.579f*r,y-.579f*r,1.158f*r,1.158f*r,c,1.417f);diamond(x,y,r*.32f,c);
        for(float f:{-.37f,0.f,.37f})for(float d:{-1.f,1.f}){v(f,d*.597f,f,d*.911f);v(d*.597f,f,d*.911f,f);}break;
    case 6: // crew
        circle(x,y-.339f*r,r*.381f,c,1.63f,16);arc(x,y+.835f*r,r*.668f,270,450,c,1.51f,16);v(-.61f,.81f,.61f,.81f);break;
    case 7: // telemetry
        for(int j=-2;j<=2;j++){float b=.851f-.218f*FMath::Abs(j);v(j*.37f,-b,j*.37f,b,2.11f);}break;
    case 8: // authority
        v(-.727f,-.621f,0,-.93f);v(.727f,-.621f,0,-.93f);v(-.727f,-.621f,-.596f,.334f);v(.727f,-.621f,.596f,.334f);
        v(.596f,.334f,0,.961f);v(-.596f,.334f,0,.961f);v(-.31f,-.021f,-.09f,.23f);v(-.09f,.23f,.358f,-.287f);break;
    case 9: // signal
        for(int j=0;j<3;j++)arc(x,y+r*.692f,r*(.389f+j*.451f),313,407,c,1.78f,12);diamond(x,y+r*.716f,.113f*r,c,1.3f);break;
    case 10: // rotor
        for(float d:{-1.f,1.f}){
            v(d*.816f,-.67f,0,0);v(d*.816f,.67f,0,0);
            for(int h:{-1,1})circle(x+d*r*.69f,y+h*r*.613f,r*.273f,c,1.34f,12);
        }circle(x,y,r*.245f,c);break;
    case 11: // compass
        v(-.77f,.733f,0,-.867f);v(.77f,.733f,0,-.867f);v(.77f,.733f,0,.394f);v(-.77f,.733f,0,.394f);break;
    default:logo(x,y,r,c);break;
    }
}
void Frame::panel(float x,float y,float w,float h,C key,float opacity)const{
    rect(x,y,w,h,A(Navy,opacity));
    rect(x+1,y+1,w-2,FMath::Min(52.f,h*.37f),A(key,.027f));
    line(x,y,x+w,y,A(key,.44f));line(x,y+h,x+w,y+h,A(Mute,.311f));
    line(x,y,x+w*.158f,y,key,1.92f);
    for(int i=0;i<3;++i)line(x+w-11-i*5.7f,y+7,x+w-15-i*5.7f,y+12,A(key,.43f));
}
void Frame::img(const TCHAR* key,float x,float y,float w,float h,float opacity,bool cover)const{
    if(auto* ptr=Q.Art.Find(FName(key));ptr&&*ptr){
        auto* image=ptr->Get();
        float u=1.f,v=1.f;
        if(cover){
            float ratio=(w/h)/(float(image->GetSizeX())/image->GetSizeY());
            u=FMath::Min(1.f,ratio);v=FMath::Min(1.f,1.f/ratio);
        }
        H.DrawTexture(image,x*K,y*K,w*K,h*K,.5f*(1-u),.5f*(1-v),u,v,C(1,1,1,opacity));
    }
}
void Frame::portrait(int i,float x,float y,float n,float opacity)const{
    rect(x,y,n,n,A(Black,.87f));
    if(i>=0&&i<3)img(i==0?TEXT("Engineer"):i==1?TEXT("Geology"):TEXT("Flight"),x,y,n,n,opacity);
    else icon(5,x+n*.5f,y+n*.5f,n*.298f,A(CrewColor(i),opacity));
    const auto c=A(CrewColor(i),opacity*.91f);
    line(x,y,x+n*.178f,y,c,1.7f);line(x,y,x,y+n*.178f,c,1.7f);
    line(x+n,y+n,x+n*.822f,y+n,c,1.7f);line(x+n,y+n,x+n,y+n*.822f,c,1.7f);
}
float Frame::label(FString text,float x,float y,float size,C c,float limit,Typeface face,int align,bool shadow)const{
    if(text.IsEmpty()||c.A<.006f)return 0;
    const float fontSize=FMath::Max(6.f,FMath::RoundToFloat(size*K*.751f));
    FInk item(FVector2D(FMath::RoundToDouble(x*K),FMath::RoundToDouble(y*K)),FText::FromString(text),FSlateFontInfo(Font(face),fontSize),c);
    item.Font=GEngine->GetMediumFont();
    const float raw=float(item.Width());
    const float ratio=limit>0&&raw>K*limit?limit*K/raw:1.f;
    item.Scale*=ratio;
    if(align)item.Position.X-=FMath::RoundToFloat(raw*ratio*(align==1?.5f:1.f));
    if(shadow)item.EnableShadow(A(Black,.87f),V(1,1.4)*K);
    Canvas->DrawItem(item);
    return raw*ratio/K;
}
float Frame::wrap(FString text,float x,float y,float w,float size,C c,float pitch)const{
    FString row;float width=0;int length=text.Len();
    auto emit=[&](){label(row.TrimEnd(),x,y,size,c,w);row.Reset();width=0;y+=size*pitch;};
    for(int i=0;i<length;){
        TCHAR ch=text[i];if(ch=='\n'){emit();++i;continue;}
        int next=i+1;
        if(ch<128&&ch!=' ')while(next<length&&text[next]<128&&text[next]!=' '&&text[next]!='\n')++next;
        FString part=text.Mid(i,next-i);
        float add=0;
        for(TCHAR t:part)add+=size*(t>=128?1.007f:t==' '?.267f:t=='i'||t=='l'||t=='.'?.29f:FChar::IsUpper(t)?.689f:.56f);
        bool punctuation=ch==TEXT('。')||ch==TEXT('，')||ch==TEXT('？')||ch==TEXT('”')||ch=='.'||ch==',';
        if(width>0&&width+add>w&&!punctuation)emit();
        if(!row.IsEmpty()||ch!=' '){row+=part;width+=add;}
        i=next;
    }
    if(!row.IsEmpty())emit();return y;
}
void Frame::track(FString text,float x,float y,float size,float spacing,C c,Typeface face)const{
    for(auto ch:text)x+=label(FString::Chr(ch),x,y,size,c,0,face)+spacing;
}
bool Frame::hit(float x,float y,float w,float h,int op,int arg,float hold,bool key,int aux)const{
    if(!op||(Q.Page&&!Modal)||Q.QuietHUD)return false;
    U::Button b{FBox2D(V(x*K,y*K),V((x+w)*K,(y+h)*K)),op,arg,aux,hold};
    Q.Buttons.Add(b);if(key)Q.KeyButton=b;
    return b==Q.Hover;
}
bool Frame::button(float x,float y,float w,float h,FString text,int op,int arg,C tone,bool on,float hold,bool key,int aux)const{
    bool hovered=hit(x,y,w,h,op,arg,hold,key,aux);
    const bool pushed=Q.Down.Op==op&&op&&Q.Down.Arg==arg&&Q.Down.Aux==aux;
    float hover=hovered?Ease(Q.HoverAge/.158f):0;
    const float amount=pushed&&hold>0?Sat(Q.HoldTime/hold):0;
    const bool main=on&&op;
    const bool bright=main||hover>.6f;
    C ink=bright?Navy:op?(on?tone:White):Mute;
    C base=main?tone:op?FMath::Lerp(A(C(.024f,.051f,.068f),.891f),tone,hover):A(C(.023f,.031f,.041f),.61f);
    if(pushed)base=FMath::Lerp(base,White,.191f);
    rect(x,y,w,h,base);
    if(!main){line(x,y+h,x+w,y+h,A(tone,op?.343f:.122f));rect(x,y,2.18f,h,A(tone,.879f));}
    if(hovered){line(x,y,x+w*hover,y,White,1.36f);rect(x,y-1,3,h+2,White);}
    if(amount>0)rect(x,y+h-4,w*amount,4,bright?Navy:tone);
    const float size=h>=54?19:h>=40?16:14;
    if(hold>0||key){
        const float r=FMath::Min(13.5f,h*.282f),sx=x+26.f,sy=y+h*.5f;
        circle(sx,sy,r,A(ink,.41f),1.45f,32);
        if(hold>0&&pushed)arc(sx,sy,r,0,360*amount,ink,2.91f);
        if(Q.Handheld){
            if(hold>0){
                circle(sx,sy,r*(.44f+.19f*amount),ink,2.02f,20);
                rect(sx-1.57f,sy-1.57f,3.14f,3.14f,ink);
            }else{
                line(sx-2.f,sy-4.33f,sx+2.21f,sy,ink,1.92f);
                line(sx+2.21f,sy,sx-2.f,sy+4.33f,ink,1.92f);
            }
        }else mid(key?TEXT("F"):TEXT("+"),sx,sy-9.f,14,ink,26,Strong);
        label(text,x+52,y+(h-size*1.38f)*.5f,size,ink,w-61.f,Strong);
    }else mid(text,x+w*.5f,y+(h-size*1.38f)*.5f,size,ink,w-16.f,op?Strong:Book);
    return hovered;
}
void Frame::bar(float x,float y,float w,float h,float f,C c,bool split)const{
    rect(x,y,w,h,A(Mute,.194f));rect(x,y,w*Sat(f),h,c);
    if(split)for(int i=1;i<10;++i)rect(x+w*i*.1f-1,y,1.63f,h,A(Navy,.831f));
}
void Frame::info(float x,float y,float w,float h,const TCHAR* key,FString value,C tone,float progress)const{
    rect(x,y,w,h,A(White,.038f));label(key,x+14,y+11,15,Mute,w*.486f);
    end(value,x+w-13,y+8,18,tone,w*.508f,Strong);if(progress>=0)bar(x+13,y+h-11,w-26,3.3f,progress,tone,true);
}
void Frame::heading(float x,float y,float w,FString name,FString sub,C key)const{
    label(sub,x,y,14,key,w-60,Mono);label(name,x-1,y+21,32,Ivory,w-50,Title);
    line(x,y+76,x+w,y+76,Border);
    if(Q.Page!=U::Crisis&&Q.Page!=U::EndConfirm&&!(Q.Page==U::Crew&&!S.Started))
        button(x+w-47,y+3,47,38,TEXT("×"),U::Close,0,Mute);
}
void Frame::logline(int j,float x,float y,float w)const{
    if(auto* item=S.Entry(j)){
        label(N::At(item->Tick),x,y,14,A(Jade,.86f),55,Mono);
        label(N::LogLine(*item),x+71,y-3,16,j?Mute:White,w-75);
    }
}
void Frame::corner(bool dark)const{
    fade(0,0,W,118,A(Black,.64f));
    C col=dark?Ivory:Jade;
    logo(53,46,16,col);
    track(TEXT("ASTERIA"),88,24,16,4.5f,White,Strong);
    label(TEXT("07    /    PRIMARY"),88,51,12,col,172,Mono);
    button(W-196,24,87,39,En?TEXT("中文"):TEXT("EN"),U::ToggleLocale,0,col);
    button(W-99,24,72,39,Q.Handheld?PP_WORD("菜单","Menu"):TEXT("ESC"),U::PickPage,U::Pause,col);
}
void Frame::paint(){
    if(Q.QuietHUD&&!Q.Page)return;
    if(Q.Page==U::EndConfirm&&Q.Coda()&&Q.CodaAge<15.f){Modal=true;coda();return;}
    if(J.PhaseId==P::Atrium)menu();
    else if(Q.InFilm())movie();
    else if(J.PhaseId==P::SelfCheck)descent();
    else if(J.PhaseId==P::Field)map();
    else if(J.PhaseId==P::Lattice||J.PhaseId==P::AwakeCore)space();
    else orbit();
    if(Q.Page)sheets();
    if(Q.ToastTime>0&&!Q.Message.IsEmpty()&&(!Q.Page||Q.ShowFailure)){
        const C hue=Q.ShowFailure?Red:Jade;
        float w=FMath::Clamp(Q.Message.Len()*(En?9.15f:17.6f)+91,296.f,924.f);
        float y=Q.Page?D-75:Q.Surface()?D-167:113;
        rect(X-w*.5f,y,w,42,A(Black,.96f));line(X-w*.5f,y,X-w*.5f+3.f,y+42,hue,3.f);
        mid(Q.Message,X,y+9,16.5f,hue,w-28,Strong);
    }
    if(Q.Ripple<.488f){
        float u=Q.Ripple/.488f;
        V p=Q.PressAt/K;
        circle(p.X,p.Y,8+Ease(u)*34,A(White,(1-u)*.871f),1.5f,40);
        arc(p.X,p.Y,7+Ease(u)*46,276*u,276*u+127,A(Jade,1-u),2.1f,18);
    }
    if(Q.LastSaveTime>0&&Time-Q.LastSaveTime<1.31f&&!Q.InFilm()&&!Q.Page){
        float u=Time-Q.LastSaveTime;
        arc(W-33,D-34,9,u*311,u*311+238,A(Jade,Sat(1.31f-u)),1.73f,18);
    }
}
} // namespace P7Draw
void APrismHUD::DrawHUD(){
    Super::DrawHUD();
    if(!GEngine||!Canvas||!PlayerOwner||Canvas->ClipX<1||Canvas->ClipY<1)return;
    auto* who=Cast<APrismPawn>(PlayerOwner->GetPawn());if(!who||!who->Ship)return;
    P7Draw::Frame(*this,*who,Canvas).paint();
}
