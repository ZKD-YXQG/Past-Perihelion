// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>

// HUD units. Project every location before placing any text. With an oblique
// camera a site's pin can lie under a label accepted earlier in draw order.
namespace PP7::MapLayout {
struct Point {float x,y;};
struct Box {
    float l,t,r,b;
    bool touches(const Box& a,float padding=0.f)const{
        return r+padding>=a.l&&l-padding<=a.r&&b+padding>=a.t&&t-padding<=a.b;
    }
    bool contains(Point a,float padding=0.f)const{
        return a.x>=l-padding&&a.x<=r+padding&&a.y>=t-padding&&a.y<=b+padding;
    }
    Point edge(Point p)const{
        if(p.y<=t||p.y>=b)return {std::clamp(p.x,l+7.f,r-7.f),p.y<=t?t:b};
        return {p.x<l?l:r,std::clamp(p.y,t+7.f,b-7.f)};
    }
    // Parametric interval inside the rectangle. Handles axis-aligned leaders
    // and a zero-length link without division by zero.
    bool cut(Point a,Point z,float pad,float& enter,float& leave)const{
        enter=0;leave=1;
        auto slab=[&](float origin,float d,float lo,float hi){
            if(std::abs(d)<.0001f)return origin>=lo-pad&&origin<=hi+pad;
            float u=(lo-pad-origin)/d,v=(hi+pad-origin)/d;
            if(u>v)std::swap(u,v);
            enter=std::max(enter,u);leave=std::min(leave,v);
            return enter<=leave;
        };
        return slab(a.x,z.x-a.x,l,r)&&slab(a.y,z.y-a.y,t,b);
    }
};
struct Tag {
    Point from{},to{};
    Box rect{};
    bool visible=false;
};

template<int Capacity> struct Plan {
    Box area;
    Tag items[Capacity]{};
    Box reserved[12]{};
    int count=0,blocks=0;
    explicit Plan(Box bounds):area(bounds){}
    void protect(Box box){if(blocks<12)reserved[blocks++]=box;}
    void project(float x,float y){if(count<Capacity)items[count++].from={x,y};}
    bool freeBox(const Box& box) const{
        for(int i=0;i<blocks;++i)if(reserved[i].touches(box,4))return false;
        for(int i=0;i<count;++i){
            const auto& a=items[i];
            if(box.contains(a.from,10.f)||(a.visible&&box.touches(a.rect,5)))return false;
        }
        return true;
    }
    bool place(int id,float w,float h,float gap){
        if(id<0||id>=count||area.r-area.l<w||area.b-area.t<h)return false;
        auto& label=items[id];
        const Point p=label.from;
        const float ideal=p.y-h-std::max(13.f,gap);
        float best=1.e9f;
        auto tryAt=[&](float left,float top){
            left=std::clamp(left,area.l,area.r-w);
            top=std::clamp(top,area.t,area.b-h);
            float score=std::abs(left+w*.5f-p.x)+std::abs(top-ideal);
            if(score>=best)return;
            Box box{left,top,left+w,top+h};
            if(!freeBox(box))return;
            const Point tip=box.edge(p);
            float u,v;
            // Prefer an unbroken leader. In a crowded view we can leave
            // gaps behind opaque content instead of losing an entire site.
            for(int k=0;k<count;++k){
                const auto& other=items[k];
                if(!other.visible)continue;
                if(box.cut(other.from,other.to,2.f,u,v)||
                   other.rect.cut(p,tip,2.f,u,v))score+=420.f;
            }
            if(score>=best)return;
            label={p,tip,box,true};
            best=score;
        };
        tryAt(p.x-w*.5f,ideal);
        if(best<.05f)return true;
        // Move left and right as well as vertically. Keep the second row
        // close to the pin, even when a tall turbine needs extra clearance.
        for(float shift:{0.f,-.34f,.34f,-.67f,.67f}){
            const float x=p.x+w*(shift-.5f);
            tryAt(x,ideal);
            for(int row=0;row<4;++row){
                float step=13.f+row*(h+7.f);
                tryAt(x,p.y-h-step);tryAt(x,p.y+step);
            }
        }
        for(int side:{-1,1}){
            float x=side<0?p.x-w-16.f:p.x+16.f;
            for(int row=-2;row<=2;++row)tryAt(x,p.y-h*.5f+row*(h+7.f));
        }
        if(!label.visible||best>=420.f){
            // In a cluster the only open strip may be outside the first
            // column. Search outward, without changing the scale of text.
            for(int step=1;step<=4;++step)for(int side:{-1,1}){
                float x=p.x-w*.5f+side*(w*.5f+16.f+step*47.f);
                for(int row=-4;row<=4;++row)tryAt(x,p.y-h*.5f+row*(h+7.f));
            }
        }
        return label.visible;
    }
    // Clip to the visible subsegments, including the edge of any intervening
    // translucent label. Drawing order alone still lets a line show through.
    template<typename Draw> void connector(int id,Draw draw) const{
        const Tag& a=items[id];
        if(!a.visible)return;
        const Point p=a.from,z=a.to;
        auto at=[&](float t){return Point{p.x+(z.x-p.x)*t,p.y+(z.y-p.y)*t};};
        float cursor=0.f;
        while(cursor<1.f){
            float start=1.f,end=1.f;
            auto clip=[&](const Box& box){
                float lo,hi;
                if(box.cut(p,z,2.f,lo,hi)&&hi>cursor&&lo<start){start=lo;end=hi;}
            };
            for(int k=0;k<blocks;++k)clip(reserved[k]);
            for(int k=0;k<count;++k)if(k!=id&&items[k].visible)clip(items[k].rect);
            if(start>cursor)draw(at(cursor),at(start));
            cursor=end;
        }
    }
};
} // namespace PP7::MapLayout
