// SPDX-License-Identifier: MIT
#pragma once
#include "PrismPawn.h"
#include "PrismLexicon.h"
#include "PrismPen.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
namespace P7Draw {
namespace U=PrismUI;
namespace P=PP7;
namespace N=EosText;
using C=FLinearColor;
using V=FVector2D;
inline const C White(.876f,.939f,.958f),Ivory(1,.925f,.771f),Mute(.395f,.522f,.571f),
    Gold(.963f,.676f,.342f),Jade(.276f,.806f,.681f),Blue(.182f,.581f,1.f),Amber(1,.532f,.147f),
    Lilac(.664f,.452f,1.f),Red(1,.209f,.119f),Green(.541f,.946f,.373f),Navy(.0039f,.011f,.016f),
    Border(.39f,.617f,.691f,.28f),Black(.001f,.0021f,.0041f);
inline C A(C c,float alpha){c.A*=FMath::Clamp(alpha,0.f,1.f);return c;}
inline float Sat(float a){return FMath::Clamp(a,0.f,1.f);}
inline float Ease(float t){return 1.f-FMath::Pow(1.f-Sat(t),3.f);}
inline const TCHAR* T(const TCHAR* zh,const TCHAR* en){return PPText::English()?en:zh;}
inline FString Int(int n){return FString::FromInt(n);}
inline FString Digits(int n){return FString::Printf(TEXT("%02d"),n);}
inline FString F(float n){return FString::Printf(TEXT("%.1f"),n);}
inline FString Flow(float n){return FString::Printf(TEXT("%+.1f"),n);}
inline FString Tiny(float n){return FString::Printf(TEXT("%+.2f"),n);}
inline C CrewColor(int i){return i==0?Blue:i==1?Jade:i==2?Amber:Lilac;}
enum Typeface {Book,Strong,Title,Mono};
struct Frame {
    APrismHUD& H;
    APrismPawn& Q;
    UCanvas* Canvas;
    mutable FChartPen Pen;
    PP7::Journey& J;
    PP7::State& S;
    float K,W,D,X,Y,Time,Tm,In,FlyIn,PixelScale;
    int32 raster(float size,Typeface face)const;
    float extent(const FString& text,float size,Typeface face)const;
    void subtitle(const FString& text,float pictureEnd)const;
    bool En,Modal=false;
    Frame(APrismHUD& hud,APrismPawn& pilot,UCanvas* canvas);
    void rect(float x,float y,float w,float h,C c)const;
    void line(float x,float y,float x1,float y1,C c,float px=1.f)const;
    void rim(float x,float y,float w,float h,C c,float px=1.f)const;
    void fade(float x,float y,float w,float h,C c,bool across=false,bool reverse=false,int strips=38)const;
    void arc(float x,float y,float r,float begin,float end,C c,float px=1.f,int steps=42)const;
    void circle(float x,float y,float r,C c,float px=1.f,int steps=48)const{arc(x,y,r,0,360,c,px,steps);}
    void plus(float x,float y,float r,C c,float size=1.f)const;
    void diamond(float x,float y,float r,C c,float size=1.f)const;
    void logo(float x,float y,float r,C c)const;
    void grain(float x,float y,float w,float h,float opacity)const;
    void rose(float x,float y,float r,C ink,C highlight,float angle)const;
    void loading(int reel)const;
    void perception()const;
    void failures()const;
    void sensors()const;
    void firstLight()const;
    void surveyOrder(float x,float y,bool breaker);
    FString contactName(int id)const;
    void icon(int code,float x,float y,float r,C c)const;
    void panel(float x,float y,float w,float h,C key=Jade,float opacity=.886f)const;
    void img(const TCHAR* key,float x,float y,float w,float h,float opacity=1.f,bool cover=false)const;
    void portrait(int i,float x,float y,float n,float opacity=1.f)const;
    float label(FString text,float x,float y,float size,C color=White,float limit=0,Typeface face=Book,int align=0,bool shadow=false)const;
    float mid(FString text,float x,float y,float size,C c=White,float limit=0,Typeface face=Book,bool shadow=false)const{
        return label(text,x,y,size,c,limit,face,1,shadow);
    }
    float end(FString text,float x,float y,float size,C c=White,float limit=0,Typeface face=Book,bool shadow=false)const{
        return label(text,x,y,size,c,limit,face,2,shadow);
    }
    float wrap(FString text,float x,float y,float maxWidth,float size,C c=White,float pitch=1.57f)const;
    void track(FString value,float x,float y,float size,float space,C c,Typeface face=Strong)const;
    bool hit(float x,float y,float w,float h,int op,int arg=0,float hold=0,bool key=false,int aux=0)const;
    bool button(float x,float y,float w,float h,FString text,int op,int arg=0,C tint=Jade,
        bool on=false,float hold=0,bool key=false,int aux=0)const;
    void bar(float x,float y,float w,float h,float fraction,C c,bool split=false)const;
    void info(float x,float y,float w,float h,const TCHAR* key,FString value,C tone, float progress=-1)const;
    void heading(float x,float y,float width,FString name,FString sub,C key=Jade)const;
    void logline(int j,float x,float y,float w)const;
    void corner(bool dark=false)const;
    void sheets();
    void menu();
    void registry();
    void works();
    void leads(FVector origin,float margin,float band);
    void movie();
    void transcript(int reel);
    void credits();
    void orbit();
    void meridian();
    void mHail();
    void mWorkshop();
    void mHop();
    void mRover();
    void mLocalChart();
    void mCourseMarker();
    void mGlobe();
    void mDocket();
    void mHelp();
    void mRibbon();
    void mStation(float x,float y,float w);
    void mCharter(float x,float y,float w);
    void mResearch(float x,float y,float w);
    void mFleet(float x,float y,float w);
    void mAtlas(float x,float y,float w);
    void mRoutes(float x,float y,float w);
    void mMission(float x,float y,float w);
    void mTraces();
    void mPin(float x,float y,float a,int i,bool select);
    void mFooter();
    bool mAction(float x,float y,float width,float height,FString text,int op,int arg=0,C ink=Jade,bool key=false,bool accent=false)const;
    void mNameplate(float x,float y,float w,FString title,FString sub,C color)const;
    void readiness();
    void scans(int row);
    void reservePower();
    void orbitNotes();
    void stationGlyph(int i,float x,float y,C ink,float a)const;
    void rail(float x,float y,float w,FString text,int op,int arg,C ink,float hold=0.f,bool keyboard=true)const;
    void system();
    void space();
    void descent();
    void map();
    void districts();
    void modules();
    void chart();
    void rig();
    void order(float x,float y);
    void agents(float x,float y);
    void links(float x,float y);
    void crew();
    void meeting();
    void reserve();
    void outlook();
    void law();
    void command();
    void companion();
    void events();
    void win();
    void coda();
    void guide();
    void pause();
    void directory();
    void settings();
    void files();
    void confirm();
    void facet();
    void paint();
};
}
