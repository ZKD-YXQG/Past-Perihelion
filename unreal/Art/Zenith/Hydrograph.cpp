// SPDX-License-Identifier: MIT
// Bake the pilot's navigational chart from the same breakwater and 8 m mesh
// as the simulation. North +X, east +Y. Origin is the dispatch mast.
#include "Meridian.h"
#include <array>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <algorithm>
namespace {
using namespace M11;
constexpr int width=1536;
struct Dye {
    float r,g,b;
    Dye operator*(float a)const{return {r*a,g*a,b*a};}
    Dye operator+(Dye v)const{return {r+v.r,g+v.g,b+v.b};}
};
Dye tint(Dye a,Dye b,float val){return a*(1-val)+b*val;}
float light(float a,float b,float v){return Ramp((v-a)/(b-a));}
float ripple(float v,float t){return .5f+.5f*std::cos(v*Tau/t);}
float border(float a,float w){return 1.-light(.18f*w,w,std::abs(a));}
float nearContour(float h,float step,float slope){
    return border(std::remainder(h,step),.415f+std::min(step*.376f,slope*1.74f));
}
constexpr int side=409;
using Field=std::array<float,side*side>;
Field ground;
float read(float x,float y){
    const float a=x*.125f+204,b=y*.125f+204;
    int i=int(a),j=int(b),k=i*side+j;
    const float u=a-i,v=b-j;
    const float lo=ground[k],hi=ground[k+side+1];
    return u>=v?lo*(1-u)+hi*v+ground[k+side]*(u-v):lo*(1-v)+hi*u+ground[k+1]*(v-u);
}
uint8_t byte(float x){return uint8_t(Bound(x+.5f,0,255));}
void paint(int id,const std::filesystem::path& folder){
    for(int i=0;i<side;++i)for(int j=0;j<side;++j)ground[i*side+j]=Geo::Bed(id,8.f*(i-204),8.f*(j-204));
    std::ofstream out(folder/("T_Z12_Chart"+std::to_string(id)+".tga"),std::ios::binary);
    std::array<uint8_t,18> header={0,0,2,0,0,0,0,0,0,0,0,0,0,width/256,0,width/256,32,40};
    out.write(reinterpret_cast<const char*>(header.data()),18);
    constexpr Dye water={10,29,49},deep={5,15,29},mint={99,173,167},foam={133,215,204};
    constexpr Dye palettes[]={{42,85,87},{67,83,87},{38,92,78},{46,88,75},{82,72,67},{61,77,98}};
    uint32_t seed=471781+id*2399;
    const auto dock=Geo::Dock(id,Badger),road=Geo::Mark(id,Badger);
    for(int j=0;j<width;++j){
        const float x=(.5f-(j+.5f)/width)*3200.f;
        const float surf=Geo::Beach(id,x);
        for(int i=0;i<width;++i){
            const float y=((i+.5f)/width-.5f)*3200.f;
            const float h=read(x,y);
            const float gx=(read(x+6,y)-read(x-6,y))/12.f;
            const float gy=(read(x,y+6)-read(x,y-6))/12.f;
            const float slope=Length(gx,gy);
            const float lightDir=(.781f-.396f*gx+.63f*gy)/std::sqrt(1+slope*slope);
            const float sun=Bound(lightDir*.91f+.42f,.36f,1.27f);
            const float grain=Geo::Relief(x*.027f,y*.012f);
            const float bay=y-surf;
            const float basin=Geo::Relief(x*.0027f+.34f,y*.0046f+id)*.073f;
            const float depth=Bound(bay*(1.f+basin)*.000961f,0,1);
            Dye panel=tint(water,deep,depth);
            panel=tint(panel,{19,62,77},(1.-light(-5.f,442.f,bay))*.793f);
            panel=panel+mint*(.079f*std::pow(ripple(bay*(1.+basin),134.f),17.f)+.049f*std::pow(ripple(y-2.f*x,19.),3.f));
            if(h>-.6f){
                Dye coast=tint(palettes[id],{132,138,132},light(38.f,581.f,h));
                coast=coast*(sun*(.87f+.093f*grain));
                coast=tint(coast,{167,162,124},.381f*border(h,4.6f));
                coast=tint(coast,{161,197,175},nearContour(h,24.f,slope)*.211f);
                coast=tint(coast,{182,216,199},nearContour(h,120.f,slope)*.329f);
                if(x>-471&&x<id*66.f+951.f&&y>-681&&y<-83){
                    const float quay=light(-486,-416,x)*(1-light(186,274,x))*light(-733,-590,y)*(1-light(-136,-72,y));
                    coast=tint(coast,{52,69,76},quay*.878f);
                    const float yy=Mix(dock.Y,road.Y-12,Bound(x/road.X,0,1));
                    if(x>-7.f&&x<=road.X+6)coast=tint(coast,{178,179,143},border(y-yy,8.4f)*.837f);
                }
                panel=tint(panel,coast,light(-.6f,.6f,h));
                panel=tint(panel,foam,border(h,.729f)*.64f);
            }
            seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
            panel=panel*(.959f+.074f*(seed&255u)/255.f);
            uint8_t px[4]={byte(panel.b),byte(panel.g),byte(panel.r),255};
            out.write(reinterpret_cast<const char*>(px),4);
        }
    }
    if(!out)throw std::runtime_error("chart output");
    std::printf("COAST_CHART %d %dx%d\n",id,width,width);
}
}
int main(int argc,char** args){
    if(argc!=2)return 2;
    std::filesystem::create_directories(args[1]);
    for(int i=0;i<M11::Sites;++i)paint(i,args[1]);
}
