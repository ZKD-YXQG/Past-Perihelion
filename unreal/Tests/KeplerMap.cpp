// SPDX-License-Identifier: MIT
#include "PrismMapLayout.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace PP7::MapLayout;
using Board=Plan<17>;
void require(bool result,int ln){
    if(!result){
        std::fprintf(stderr,"Site label check failed at line %d\n",ln);
        std::exit(1);
    }
}
#define EXPECT(a) require(bool(a),__LINE__)
int segments=0,labels=0,compact=0;
void validate(const Board& plan){
    for(int i=0;i<plan.count;++i){
        const Tag& t=plan.items[i];
        EXPECT(t.visible);
        ++labels;
        const Box box=t.rect;
        EXPECT(plan.area.contains({box.l,box.t})&&plan.area.contains({box.r,box.b}));
        for(int k=0;k<plan.count;++k){
            EXPECT(!box.contains(plan.items[k].from,9.8f));
            if(i!=k&&plan.items[k].visible)EXPECT(!box.touches(plan.items[k].rect,4.9f));
        }
        for(int k=0;k<plan.blocks;++k)EXPECT(!box.touches(plan.reserved[k],3.9f));
        plan.connector(i,[&](Point p,Point z){
            ++segments;
            float u,v;
            for(int k=0;k<plan.count;++k)if(i!=k&&plan.items[k].visible)
                EXPECT(!plan.items[k].rect.cut(p,z,1.9f,u,v));
            for(int k=0;k<plan.blocks;++k)EXPECT(!plan.reserved[k].cut(p,z,1.9f,u,v));
        });
    }
}
void forecast(){
    // Day three at maximum zoom-out. A new object used to hide the "m"
    // of Weather mast in the English version. Coordinates in a scaled capture.
    Board screen({12,95,1338,712});
    screen.project(604,494);
    screen.project(635,584);
    EXPECT(!screen.freeBox({534,568,674,604}));
    EXPECT(screen.place(0,140,36,50));
    EXPECT(screen.place(1,137,36,50));
    validate(screen);
    // This leader reaches the card on the right through two other cards.
    // It must be clipped twice without hiding its endpoints.
    Board crowded({0,0,600,250});
    crowded.count=3;
    crowded.items[0]={{32,58},{412,58},{412,32,490,74},true};
    crowded.items[1]={{130,97},{130,74},{108,30,192,74},true};
    crowded.items[2]={{257,97},{257,74},{221,30,302,74},true};
    int parts=0;
    crowded.connector(0,[&](Point,Point){++parts;});
    EXPECT(parts==3);
    validate(crowded);
}
int scenes(){
    // Exercise both text widths and the compact fallback over rotations,
    // widescreen, tablet and the narrower space beside the order panel.
    constexpr Point sites[]={{0,-162},{-109,-103},{-198,-39},{-90,-43},{-268,-117},
        {136,-72},{-191,11},{-307,9},{-82,34},{22,92},{-147,124},{236,96},
        {-109,232},{333,-98},{126,186},{308,196},{-242,207}};
    constexpr float names[]={177,152,135,126,129,164,165,127,158,163,166,132,165,152,161,126,144};
    int count=0;
    for(bool english:{false,true})for(bool detail:{false,true})for(int grid:{0,1,2,3})
    for(int angle=0;angle<24;angle++){
        const float w=grid==1?2112.f:1600.f;
        const float h=grid==2?1048.f:grid==3?1200.f:900.f;
        const float r=w-(detail?446.f:12.f);
        Board b({12,107,r,h-144});
        b.protect({28,102,314,233});
        b.protect({27,h*.5f-207,110,h*.5f+212});
        b.protect({r-108,h*.5f-65,r-10,h*.5f+141});
        const float rot=angle*.261799388f,c=std::cos(rot),s=std::sin(rot);
        for(auto p:sites){
            const float x=r*.5f+(.74f*p.x*c-.74f*p.y*s);
            const float y=h*.5f+.66f*(p.y*c+p.x*s);
            b.project(x,y);
        }
        for(int k=0;k<b.count;++k){
            const bool ok=b.place(k,english?names[k]:119.f,43,k%3==0?86.f:53.f);
            if(!ok){++compact;EXPECT(b.place(k,42,38,15));}
        }
        validate(b);
        ++count;
    }
    return count;
}
}
int main(){
    forecast();
    const int count=scenes();
    EXPECT(count==384&&labels==6533&&compact==0);
    std::printf("SITE_LABELS_OK %d layouts, %d labels (%d compact), %d line segments\n",count,labels,compact,segments);
}
