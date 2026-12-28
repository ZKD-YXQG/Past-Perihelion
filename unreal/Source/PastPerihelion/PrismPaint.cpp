// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PPGlyphRun.h"
#include "ColdCinema.h"
#if WITH_EDITOR
#include "UnrealClient.h"
#endif
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "MediaTexture.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"

namespace P7Draw {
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
Frame::Frame(APrismHUD& hud,APrismPawn& pilot,UCanvas* c):H(hud),Q(pilot),Canvas(c),Pen(c),J(pilot.J),S(J.S){
    // The engine can lower world resolution without making the 2D layer
    // smaller. Canvas dimensions and its own DPI describe the composited HUD.
    K=FMath::Max(.05f,FMath::Min(c->ClipX/1600.f,c->ClipY/900.f));
    Pen.SetScale(K);
    PixelScale=K*FMath::Max(.125f,c->GetDPIScale());
    W=c->ClipX/K;D=c->ClipY/K;X=W*.5f;Y=D*.5f;Time=Q.Uptime;Tm=Q.PhaseAge;
    In=Ease(Q.PageAge/.279f);FlyIn=Ease(Tm/.604f);En=PPText::English();
    Q.Screen={c->ClipX,c->ClipY};Q.Buttons.Reset();Q.KeyButton={};
}
void Frame::line(float x,float y,float x1,float y1,C c,float px)const{
    // Only snap straight rulings. A moving needle or short tick must not
    // jump half a pixel as its bearing crosses a cardinal direction.
    if((x==x1||y==y1)&&FMath::Abs(x1-x)+FMath::Abs(y1-y)>24.f){
        const float w=FMath::Max(1.f,FMath::RoundToFloat(px*PixelScale));
        const auto edge=[&](float u){return FMath::RoundToFloat(u*PixelScale-w*.5f)/PixelScale;};
        if(x==x1)rect(edge(x),FMath::Min(y,y1),w/PixelScale,FMath::Abs(y1-y),c);
        else rect(FMath::Min(x,x1),edge(y),FMath::Abs(x1-x),w/PixelScale,c);
        return;
    }
    Pen.Line(V(x,y),V(x1,y1),c,px);
}
void Frame::rect(float x,float y,float w,float h,C c)const{
    if(w>0&&h>0&&c.A>.002f)H.DrawRect(c,x*K,y*K,w*K,h*K);
}
void Frame::rim(float x,float y,float w,float h,C c,float px)const{
    line(x,y,x+w,y,c,px);line(x+w,y,x+w,y+h,c,px);line(x+w,y+h,x,y+h,c,px);line(x,y+h,x,y,c,px);
}
void Frame::fade(float x,float y,float w,float h,C c,bool across,bool reverse,int strips)const{
    strips=FMath::Clamp(strips,2,9);
    auto tint=[&](float t){float u=reverse?1.f-t:t;return A(c,1.f-u*u*(3.f-2.f*u));};
    auto pos=[&](float t,float d){return V(x+w*(across?t:d),y+h*(across?d:t));};
    for(int j=0;j<strips;++j){
        const float t=float(j)/strips,v=float(j+1)/strips;
        Pen.Quad(pos(t,0),pos(t,1),pos(v,1),pos(v,0),tint(t),tint(t),tint(v),tint(v));
    }
    Pen.Submit();
}
void Frame::arc(float x,float y,float r,float begin,float last,C c,float px,int steps)const{
    Pen.Orbit(V(x,y),r,r,0,begin,last,c,px,steps);
}
void Frame::plus(float x,float y,float r,C c,float size)const{
    line(x-r,y,x+r,y,c,size);line(x,y-r,x,y+r,c,size);
}
void Frame::diamond(float x,float y,float r,C c,float size)const{
    line(x-r,y,x,y-r,c,size);line(x,y-r,x+r,y,c,size);line(x+r,y,x,y+r,c,size);line(x,y+r,x-r,y,c,size);
}
void Frame::logo(float x,float y,float r,C c)const{
    // A four-point transit mark. The equatorial ellipse passes behind
    // the north ray and catches light only along its near limb.
    const V center(x,y);
    const float weight=FMath::Clamp(r*.061f,1.04f,2.05f);
    Pen.Orbit(center,r*1.30f,r*.31f,-24,270,450,A(c,.42f),weight);
    for(float side:{-1.f,1.f}){
        const V top(x,y-r),bottom(x,y+r),tip(x+side*.744f*r,y);
        const V a(x+side*.201f*r,y-.202f*r),b(x+side*.201f*r,y+.202f*r);
        const C bright=A(c,side>0?.55f:.17f),dim=A(c,side<0?.55f:.17f);
        Pen.Quad(center,top,a,tip,bright,bright,bright,bright);
        Pen.Quad(center,tip,b,bottom,dim,dim,dim,dim);
        Pen.Line(top,a,c,weight);Pen.Line(a,tip,c,weight);
        Pen.Line(tip,b,c,weight);Pen.Line(b,bottom,c,weight);
    }
    Pen.Orbit(center,r*1.30f,r*.31f,-24,90,270,c,weight);
}
void Frame::rose(float x,float y,float r,C ink,C highlight,float angle)const{
    const V center(x,y);
    circle(x,y,r,A(ink,.49f));circle(x,y,.91f*r,A(ink,.23f));
    circle(x,y,.647f*r,A(highlight,.33f));
    for(int i=0;i<60;++i){
        const float a=FMath::DegreesToRadians(6.f*i);
        const V d(FMath::Sin(a),-FMath::Cos(a));
        Pen.Line(center+d*(r*(i%5?.935f:.88f)),center+d*(r*.979f),
            A(ink,i%5?.34f:.85f),i%5?1.f:1.44f);
        if(i%15==0)diamond(x+d.X*1.075*r,y+d.Y*1.075*r,.031f*r,ink);
    }
    for(float tilt:{-27.f,27.f})
        Pen.Orbit(center,1.41f*r,.445f*r,tilt,0,360,A(highlight,.52f),1.08f);
    arc(x,y,.815f*r,angle-73,angle,ink,1.86f);
    arc(x,y,.815f*r,angle+120,angle+167,A(ink,.57f),1.21f);
    const float theta=FMath::DegreesToRadians(angle);
    const V spot=center+V(FMath::Sin(theta),-FMath::Cos(theta))*(.815f*r);
    circle(spot.X,spot.Y,r*.035f,Ivory,2.1f);
    logo(x,y,.415f*r,ink);
}
void Frame::grain(float x,float y,float w,float h,float opacity)const{
    // A static, seamless sheet reused by the title, intertitles and folios.
    // It follows the physical pixel grid, independent of scene upscaling.
    static const FName name(TEXT("PrismPaper"));
    constexpr int side=256;
    UTexture2D* tile=Q.Art.FindRef(name).Get();
    if(!tile){
        TArray64<uint8> bytes;
        bytes.SetNumUninitialized(side*side*4);
        FRandomStream noise(71203);
        for(int j=0;j<side;++j){
            const int lint=noise.RandRange(0,26);
            for(int i=0;i<side;++i){
                const int k=4*(j*side+i);
                bytes[k]=bytes[k+1]=bytes[k+2]=255;
                bytes[k+3]=uint8(lint+noise.RandRange(0,228));
            }
        }
        tile=UTexture2D::CreateTransient(side,side,PF_B8G8R8A8,NAME_None,bytes);
        if(!tile)return;
        // With initial bytes provided, CreateTransient uploads the sole mip.
        Q.Art.Add(name,tile);
    }
    const float unit=PixelScale/side;
    H.DrawTexture(tile,x*K,y*K,w*K,h*K,x*unit,y*unit,w*unit,h*unit,A(Ivory,opacity));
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
    const float band=FMath::Min(86.f,h*.49f);
    rect(x+3,y+5,w,h,A(Black,.23f*opacity));
    rect(x,y,w,h,A(Navy,opacity));
    fade(x,y,w,band,A(key,.063f*opacity),false,false,4);
    fade(x,y+h-band,w,band,A(Gold,.021f*opacity),false,true,4);
    if(w>346&&h>188)grain(x,y,w,h,.027f*opacity);
    line(x,y,x+w,y,A(key,.51f));
    line(x,y+h,x+w,y+h,A(Ivory,.26f));
    line(x,y,x,y+h,A(key,.18f));line(x+w,y,x+w,y+h,A(Ivory,.11f));
    if(w>106&&h>52){
        const float tail=FMath::Min(w*.22f,112.f);
        line(x+9,y+4,x+tail,y+4,A(key,.65f));
        line(x+w-9,y+h-4,x+w-tail,y+h-4,A(Gold,.53f));
        diamond(x+5,y+4,2.6f,key);diamond(x+w-5,y+h-4,2.6f,Gold);
    }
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
int32 Frame::raster(float size,Typeface face)const{
    // Make small copy legible on 720p or a tablet without changing the
    // artboard, its pointer transforms, or the spacing of the large title.
    const float base=size*PixelScale;
    const float body=face==Mono?12.f:13.f;
    const float floor=FMath::Min(body,base*(face==Mono?1.405f:1.259f));
    const float small=FMath::Clamp((20.f-size)/6.f,0.f,1.f);
    float height=FMath::Max(floor,base);
    if(Q.InkSize==0){
        height=FMath::Max(height,base*(1.f+small*(Q.Handheld?.096f:.048f)));
    }else if(Q.InkSize==2&&size<32.f){
        height=FMath::Max(height,base*1.12f);
    }
    // Reserve at least eleven samples for secondary text on the
    // 1024-wide large setting while keeping smaller canvases proportional.
    if(Q.InkSize==2&&size>=12.f)height=FMath::Max(height,FMath::Min(11.f,17.2f*PixelScale));
    return FMath::Max(3,FMath::RoundToInt(height));
}
float Frame::extent(const FString& text,float size,Typeface face)const{
    FPPGlyphRun ruler(*Canvas,Font(face),text,raster(size,face),White);
    return ruler.Width()/K;
}
float Frame::label(FString text,float x,float y,float size,C c,float limit,Typeface face,int align,bool shadow)const{
    if(text.IsEmpty()||c.A<.006f)return 0;
    const int32 desired=raster(size,face);
    FPPGlyphRun item(*Canvas,Font(face),text,desired,c);
    const float width=item.Fit(limit*K);
    // Align on final ink dimensions. Preserve the baseline of a tightly
    // fitted value against its neighbour even if just one row shrinks.
    const float centeredY=y+.62f*(size-item.HeightPx()/PixelScale);
    item.Place(x*K,centeredY*K,width,align);
    if(shadow)item.EnableShadow(A(Black,.777f),V(item.Grid(FMath::Max(1.f,K)),item.Grid(FMath::Max(1.f,1.18f*K))));
#if WITH_EDITOR
    static const bool audit=FParse::Param(FCommandLine::Get(),TEXT("PrismInk"));
    if(audit && Q.Capture && FScreenshotRequest::IsScreenshotRequested()){
        UE_LOG(LogTemp,Display,TEXT("INK8 %d %d %d %d %d %d %.2f %.2f %.2f %.2f %s"),
            Q.TickCount,J.PhaseId,int(Modal),int(face),desired,item.HeightPx(),
            item.Position.X,item.Position.Y,width,limit*K,*text);
    }
#endif
    Canvas->DrawItem(item);
    return width/K;
}
namespace {
bool AsciiWord(TCHAR c){
    return c<128&&(FChar::IsAlnum(c)||c=='\''||c=='-'||c=='_'||c=='.'||c=='%'||c=='+'||c==0x2212||c==0xff0b);
}
bool LineCloser(TCHAR c){return FCString::Strchr(TEXT("。，、！？：；）》】」”’.,!?:;)]°％%"),c)!=nullptr;}
bool LineOpener(TCHAR c){return FCString::Strchr(TEXT("（《【「“‘(["),c)!=nullptr;}
bool ReadingBreak(const FString& text,int32 cut){
    const TCHAR a=text[cut-1],b=text[cut];
    if((AsciiWord(a)&&AsciiWord(b))||LineOpener(a)||LineCloser(b))return false;
    // Non-breaking spaces are not consistently available in every typeface
    // used by the handheld player. Keep readings together in the line fitter.
    int32 left=cut-1,right=cut;
    while(left>=0&&text[left]==' ')--left;
    while(right<text.Len()&&text[right]==' ')++right;
    if(left<0||right>=text.Len()||!FChar::IsDigit(text[left]))return true;
    if(FCString::Strchr(TEXT("秒小时分次人天℃度"),text[right]))return false;
    const FStringView tail(*text+right,text.Len()-right);
    for(const TCHAR* unit:{TEXT("kWh"),TEXT("kW"),TEXT("km"),TEXT("m/s"),TEXT("V"),
            TEXT("L"),TEXT("h"),TEXT("s"),TEXT("m"),TEXT("°C")}){
        const int32 len=FCString::Strlen(unit);
        if(tail.StartsWith(unit,ESearchCase::CaseSensitive)&&(len==tail.Len()||
            !(tail[len]<128&&FChar::IsAlpha(tail[len]))))return false;
    }
    return true;
}
}
void Frame::subtitle(const FString& text,float pictureEnd)const{
    const float size=24.5f;
    const float budget=FMath::Min(W-220.f,1050.f);
    const int32 px=raster(size,Book);
    const float step=px/PixelScale*1.48f;
    FPPGlyphRun ruler(*Canvas,Font(Book),text,px,Ivory);
    const float width=ruler.Width()/K;
    int32 cut=INDEX_NONE;
    if(width>budget){
        float score=TNumericLimits<float>::Max();
        // Keep both lines a similar length. Prefer breaks between clauses.
        for(int32 i=1;i<text.Len();++i){
            const TCHAR a=text[i-1],b=text[i];
            if(b==' '||!ReadingBreak(text,i))continue;
            const float l=ruler.Width(FStringView(*text,i))/K;
            const float r=ruler.Width(FStringView(*text+i,text.Len()-i))/K;
            const float cost=FMath::Abs(l-r)+4.f*FMath::Max(0.f,FMath::Max(l,r)-budget)
                - (LineCloser(a)||(a==' '&&i>1&&LineCloser(text[i-2]))?79.f:0.f);
            if(cost<score){score=cost;cut=i;}
        }
    }
    const float lines=cut==INDEX_NONE?1.f:2.f;
    const float top=FMath::Min(D-lines*step-20.f,pictureEnd+17.f);
    if(top<pictureEnd)fade(0,top-64,W,D-top+64,A(Black,.89f),false,true);
    if(cut==INDEX_NONE)mid(text,X,top,size,Ivory,budget,Book,true);
    else{
        mid(text.Left(cut).TrimEnd(),X,top,size,Ivory,budget,Book,true);
        mid(text.Mid(cut).TrimStart(),X,top+step,size,Ivory,budget,Book,true);
    }
}
float Frame::wrap(FString text,float x,float y,float w,float size,C c,float pitch)const{
    if(text.IsEmpty()||w<=0)return y;
    const int32 px=raster(size,Book);
    FPPGlyphRun ruler(*Canvas,Font(Book),TEXT(" "),px,c);
    const float step=FMath::Max(size*pitch,px/PixelScale*1.369f);
    int32 i=0;
    const int32 count=text.Len();
    while(i<count){
        if(text[i]=='\n'){y+=step;++i;continue;}
        if(text[i]==' '||text[i]=='\r'){++i;continue;}
        int32 right=i+1;
        while(right<count&&text[right]!='\n')++right;
        int32 low=i,high=right;
        auto fits=[&](int32 last){return ruler.Width(FStringView(*text+i,last-i))<=w*K;};
        if(fits(right))low=right;
        else while(high>low+1){
            const int32 probe=(low+high)/2;
            if(fits(probe))low=probe;
            else high=probe;
        }
        int32 next=FMath::Max(i+1,low);
        if(next<right){
            // Keep short Latin words, decimal readings and CJK brackets
            // together. An overlong token still consumes a line, never loops.
            int32 cut=next;
            while(cut>i&&!ReadingBreak(text,cut))--cut;
            if(cut>i)next=cut;
            // Avoid leaving just a number or the last word on the second
            // line of a short card. Prefer a clause break near the middle.
            if(right-next<=18&&ruler.Width(FStringView(*text+next,right-next))<.43f*w*K){
                int32 best=next;
                const int32 pivot=i+(right-i)*55/100;
                int32 distance=FMath::Abs(next-pivot);
                for(int32 q=next-1;q>i+(right-i)/3;--q){
                    if(text[q]==' '||!ReadingBreak(text,q))continue;
                    const int32 before=text[q-1]==' '&&q>i+1?q-2:q-1;
                    const int32 score=FMath::Abs(q-pivot)-(LineCloser(text[before])?7:0);
                    if(score>=distance)continue;
                    if(ruler.Width(FStringView(*text+q,right-q))>w*K)break;
                    best=q;distance=score;
                }
                next=best;
            }
        }
        label(text.Mid(i,next-i).TrimEnd(),x,y,size,c,w);
        i=next;
        if(i<count&&text[i]=='\n')++i;
        y+=step;
    }
    return y;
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
    // Printed tickets. Active vellum has dark ink, even while pressed.
    // The other states stay dark so a hover never passes through a frame
    // of pale lettering on a pale ground. Keep the existing hit boxes.
    const C ink=main?Navy:op?FMath::Lerp(White,Ivory,hover):Mute;
    const C foil=main?Navy:op?FMath::Lerp(tone,Gold,hover):Mute;
    const C stock=main?FMath::Lerp(tone,Ivory,.28f+.17f*hover):
        op?C(.013f,.033f,.038f,.92f):C(.023f,.031f,.041f,.61f);
    const bool ticket=(hold>0||key)&&w>235&&h>=42;
    if(ticket){
        // Two stocks separated at the key. Engrave the orbital track on the
        // detachable end of the long ticket, behind the printed command.
        const float stub=x+49.f,cy=y+h*.5f;
        const C left=main?FMath::Lerp(Ivory,Gold,.41f):FMath::Lerp(stock,Navy,.38f);
        const C right=main?FMath::Lerp(Ivory,stock,.36f+.11f*hover):stock;
        const C rim=main?FMath::Lerp(Gold,stock,.41f):FMath::Lerp(stock,Navy,.54f);
        Pen.Quad(V(x,y),V(x,y+h),V(stub,y+h),V(stub,y),left,left,left,left);
        Pen.Quad(V(stub,y),V(stub,y+h),V(x+w,y+h),V(x+w,y),right,right,rim,rim);
        Pen.Submit();
        grain(x,y,w,h,.076f);
        const float hub=x+w-35.f;
        for(float radius:{.26f,.35f,.42f})
            Pen.Orbit(V(hub,cy),h*radius*1.35f,h*radius,19,0,360,A(foil,.136f),.93f);
        Pen.Orbit(V(hub,cy),h*.68f,h*.149f,-23,0,360,A(foil,.27f),1.16f);
        diamond(hub,cy,3.7f,A(foil,.57f));
        const C seam=A(foil,.38f);
        for(float dy=7;dy<h-6;dy+=5.f)line(stub,y+dy,stub,y+dy+1.9f,seam);
        line(x+8,cy,x+10,cy,A(foil,.82f));
    }else{
        rect(x,y,w,h,stock);
        fade(x,y,w,h,A(main?Ivory:foil,main?.43f:op?.083f+.095f*hover:.027f),true,false,3);
    }
    if(pushed)fade(x,y,w,h,A(main?Navy:Black,.22f),false,false,3);
    const float trim=main?3.f:0.f;
    const float x0=x+trim,x1=x+w-trim,low=y+h-trim;
    line(x0,low,x1,low,A(foil,main?.56f:op?.46f:.15f));
    line(x0,y+trim,x1,y+trim,A(foil,main?.29f:op?.19f:.097f));
    if(w>=64&&h>=27){
        const float midY=y+h*.5f;
        const float r=main||hovered?2.4f:1.75f;
        const float notch=main?4.f:3.9f;
        for(float sx:{x+notch,x+w-notch}){
            const C edge=A(foil,main?.48f:op?.43f+hover*.48f:.19f);
            line(sx,y+trim,sx,midY-r-2,edge);
            line(sx,midY+r+2,sx,low,edge);
            if(main||hovered)diamond(sx,midY,r,edge);
        }
    }
    if(hovered)line(x0,y+trim,x0+(x1-x0)*hover,y+trim,foil,1.37f);
    if(amount>0)rect(x,y+h-4,w*amount,4,main?Navy:tone);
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
        label(text,x+(ticket?64.f:52.f),y+(h-size*1.38f)*.5f,size,ink,w-(ticket?84.f:61.f),ticket?Title:Strong);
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
    line(x,y+76,x+58,y+76,A(Gold,.78f),1.34f);
    diamond(x+65,y+76,3.1f,Gold);
    if(Q.Page!=U::Crisis&&Q.Page!=U::EndConfirm&&!(Q.Page==U::Crew&&!S.Started))
        button(x+w-47,y+3,47,38,TEXT("×"),U::Close,0,Mute);
}
void Frame::logline(int j,float x,float y,float w)const{
    if(auto* item=S.Entry(j)){
        label(N::At(item->Tick),x,y,14,A(Jade,.86f),55,Mono);
        label(N::LogLine(*item,J),x+71,y-3,16,j?Mute:White,w-75);
    }
}
void Frame::corner(bool dark)const{
    fade(0,0,W,118,A(Black,.64f));
    C col=dark?Ivory:Jade;
    logo(53,46,16,col);
    track(TEXT("ASTERIA"),88,24,16,4.5f,White,Strong);
    label(TEXT("07   /   PRIMARY"),88,51,12,col,172,Mono);
    button(W-196,24,87,39,En?TEXT("中文"):TEXT("EN"),U::ToggleLocale,0,col);
    button(W-99,24,72,39,Q.Handheld?PP_WORD("菜单","Menu"):TEXT("ESC"),U::PickPage,U::Pause,col);
}
void Frame::paint(){
    if(Q.QuietHUD&&!Q.Page)return;
    if(Q.Page==U::EndConfirm&&Q.Coda()&&Q.CodaAge<15.f){Modal=true;coda();return;}
#if WITH_EDITOR
    static const bool proveLoading=FParse::Param(FCommandLine::Get(),TEXT("PrismLoadingProof"));
    if(proveLoading&&Q.Capture&&J.PhaseId==P::Atrium&&!Q.Page){loading(0);return;}
#endif
    if(Q.Page==U::Works){Modal=true;works();}
    else if(J.PhaseId==P::Atrium)menu();
    else if(Q.InFilm())movie();
    else if(Q.Detecting())perception();
    else if(J.PhaseId==P::SelfCheck)descent();
    else if(J.PhaseId==P::Field)map();
    else if(J.PhaseId==P::Lattice)space();
    else orbit();
    if(!Q.Page&&(J.Emergency()||J.PhaseId==P::Safing))failures();
    if(Q.Page&&Q.Page!=U::Works)sheets();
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
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
    PPFilm::GameFrame();
#endif
}
