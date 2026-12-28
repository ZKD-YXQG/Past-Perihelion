// SPDX-License-Identifier: MIT
#pragma once
#include "Engine/Canvas.h"
#include "CanvasItem.h"

namespace P7Draw {
// Canvas hairlines do not get the 3D scene's AA pass. Lay down the whole
// stroke as one ribbon, with two alpha fringes measured in output pixels.
// Adjacent sections share edges so the joins never double their opacity.
class FChartPen {
    using Point=FVector2D;
    using Color=FLinearColor;
    UCanvas* Surface;
    FCanvasTriangleItem Mesh;
    float Scale=1,Pixels=1;
    struct Section {
        Point Left,MidL,MidR,Right;
        Section(Point p,Point n,double inner,double outer):
            Left(p-n*outer),MidL(p-n*inner),MidR(p+n*inner),Right(p+n*outer){}
    };
    struct Nib {
        double Inner,Outer;
        Color Ink;
        Nib(float weight,float pixels,Color tint):Ink(tint){
            const double half=.5*FMath::Max(1.f,weight*pixels);
            Inner=FMath::Max(0.,half-.62);Outer=half+.62;
            Ink.A*=float((half*2.)/(Inner+Outer));
            Inner/=pixels;Outer/=pixels;
        }
    };
    void Triangle(Point a,Point b,Point c,Color ca,Color cb,Color cc){
        auto& v=Mesh.TriangleList.AddDefaulted_GetRef();
        v.V0_Pos=a*Scale;v.V1_Pos=b*Scale;v.V2_Pos=c*Scale;
        v.V0_Color=ca;v.V1_Color=cb;v.V2_Color=cc;
    }
    void Join(const Section& a,const Section& b,const Nib& nib){
        const auto ink=nib.Ink;
        auto clear=ink;clear.A=0;
        Quad(a.Left,b.Left,b.MidL,a.MidL,clear,clear,ink,ink);
        if(nib.Inner>0)Quad(a.MidL,b.MidL,b.MidR,a.MidR,ink,ink,ink,ink);
        Quad(a.MidR,b.MidR,b.Right,a.Right,ink,ink,clear,clear);
    }
    void Cap(const Section& s,Point v,const Nib& nib){
        const auto ink=nib.Ink;
        auto clear=ink;clear.A=0;
        Triangle(s.Left,s.MidL,s.MidL+v,clear,ink,clear);
        if(nib.Inner>0)Quad(s.MidL,s.MidR,s.MidR+v,s.MidL+v,ink,ink,clear,clear);
        Triangle(s.MidR,s.Right,s.MidR+v,ink,clear,clear);
    }
public:
    explicit FChartPen(UCanvas* surface):Surface(surface),
        Mesh(FCanvasUVTri{},FCanvasTileItem(Point::ZeroVector,Point(1.,1.),Color::White).Texture){
        Mesh.BlendMode=SE_BLEND_Translucent;
        Mesh.TriangleList.Reset();
        SetScale(1);
    }
    void SetScale(float value){
        Scale=value;Pixels=Scale*FMath::Max(.125f,Surface->GetDPIScale());
    }
    void Quad(Point a,Point b,Point c,Point d,Color ca,Color cb,Color cc,Color cd){
        Triangle(a,b,c,ca,cb,cc);Triangle(a,c,d,ca,cc,cd);
    }
    void Submit(){
        if(Mesh.TriangleList.Num())Surface->DrawItem(Mesh);
        Mesh.TriangleList.Reset(); // reuse storage, preserve Canvas painter order
    }
    void Line(Point a,Point b,Color c,float weight){
        if(c.A<.002f||weight<=0)return;
        const double len=(b-a).Size();
        if(len*Pixels<.03)return;
        const Point u=(b-a)/len,n(-u.Y,u.X);
        const Nib nib(weight,Pixels,c);
        const Section first(a,n,nib.Inner,nib.Outer),last(b,n,nib.Inner,nib.Outer);
        Join(first,last,nib);
        Cap(first,-u*nib.Outer,nib);Cap(last,u*nib.Outer,nib);
        Submit();
    }
    void Orbit(Point center,float rx,float ry,float tilt,float begin,float end,Color c,float weight,int steps=0){
        if(c.A<.002f||weight<=0||rx<=0||ry<=0||end-begin<.021f)return;
        const Nib nib(weight,Pixels,c);
        const double start=FMath::DegreesToRadians(double(begin));
        const double span=FMath::DegreesToRadians(double(end-begin));
        const bool loop=FMath::IsNearlyEqual(end-begin,360.f,.001f);
        // Sagitta <= 0.13 output px. The longest axis also bounds an ellipse.
        const double size=(FMath::Max(rx,ry)+nib.Outer)*Pixels;
        const int count=FMath::Clamp(FMath::Max(FMath::Min(steps,24),
            FMath::CeilToInt(span*FMath::Sqrt(size/1.04))),3,768);
        Mesh.TriangleList.Reserve(count*(nib.Inner>0?6:4)+8);
        double sr,cr;
        FMath::SinCos(&sr,&cr,FMath::DegreesToRadians(double(tilt)));
        const Point ex(cr,sr),ey(-sr,cr);
        auto point=[&](double t,Point& tangent){
            double s,k;FMath::SinCos(&s,&k,t);
            const Point normal=rx==ry?ex*s-ey*k:(ex*(ry*s)-ey*(rx*k)).GetSafeNormal();
            tangent=Point(-normal.Y,normal.X);
            return Section(center+ex*(rx*s)-ey*(ry*k),normal,nib.Inner,nib.Outer);
        };
        Point tangent;
        const Section first=point(start,tangent);
        auto prev=first;
        if(!loop)Cap(first,-tangent*nib.Outer,nib);
        for(int i=1;i<=count;++i){
            const auto now=i==count&&loop?first:point(start+span*i/count,tangent);
            Join(prev,now,nib);prev=now;
        }
        if(!loop)Cap(prev,tangent*nib.Outer,nib);
        Submit();
    }
};
}
