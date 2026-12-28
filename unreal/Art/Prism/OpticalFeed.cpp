// SPDX-License-Identifier: MIT
// Static irradiance for the two optical feeds. This little offline baker uses
// the exported triangle soup directly, so its samples line up with runtime
// joints, seals and lamp covers. It has no graphics driver dependency.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
namespace fs=std::filesystem;
using namespace std;
struct Vec {
    float x=0,y=0,z=0;
    float operator[](int i)const{return i==0?x:i==1?y:z;}
    Vec operator+(Vec v)const{return {x+v.x,y+v.y,z+v.z};}
    Vec operator-(Vec v)const{return {x-v.x,y-v.y,z-v.z};}
    Vec operator*(float t)const{return {x*t,y*t,z*t};}
    float dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
    Vec cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    Vec unit()const{return *this*(1.f/sqrtf(max(1.e-20f,dot(*this))));}
};
struct Face{uint32_t slot;Vec p[3];};
static_assert(sizeof(Face)==40,"UE mesh format");
struct Tri{Vec a,u,v,mid;};
struct Cell{
    Vec lo{1e6f,1e6f,1e6f},hi{-1e6f,-1e6f,-1e6f};
    int begin=0,end=0,next=0;
    void add(Vec p){
        lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
        hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
    }
    bool hits(Vec p,Vec inv,float distance)const{
        const Vec a=lo-p,b=hi-p;
        float x0=a.x*inv.x,x1=b.x*inv.x,y0=a.y*inv.y,y1=b.y*inv.y,z0=a.z*inv.z,z1=b.z*inv.z;
        return max(0.f,max(min(x0,x1),max(min(y0,y1),min(z0,z1))))<=
               min(distance,min(max(x0,x1),min(max(y0,y1),max(z0,z1))));
    }
};
struct Room{
    vector<Tri> tris;
    vector<Cell> cells;
    void construct(int first,int last){
        Cell c,centres;
        for(int i=first;i<last;++i){
            const auto& t=tris[i];centres.add(t.mid);
            c.add(t.a);c.add(t.a+t.u);c.add(t.a+t.v);
        }
        const size_t here=cells.size();
        cells.push_back(c);
        if(last-first>6){
            const Vec d=centres.hi-centres.lo;
            const int ax=d.z>max(d.x,d.y)?2:d.x>d.y?0:1;
            const int half=(first+last)/2;
            nth_element(tris.begin()+first,tris.begin()+half,tris.begin()+last,
                [=](const Tri& a,const Tri& b){return a.mid[ax]<b.mid[ax];});
            construct(first,half);construct(half,last);
        }else{
            cells[here].begin=first;cells[here].end=last;
        }
        cells[here].next=int(cells.size());
    }
    static float inverse(float v){return fabsf(v)<1.e-10f?copysignf(1.e10f,v):1.f/v;}
    float trace(Vec p,Vec d,float limit,bool any)const{
        const Vec inv{inverse(d.x),inverse(d.y),inverse(d.z)};
        for(int k=0;k<int(cells.size());){
            const auto& c=cells[k];
            if(!c.hits(p,inv,limit)){k=c.next;continue;}
            ++k;
            for(int i=c.begin;i<c.end;++i){
                const auto& t=tris[i];
                const Vec q=d.cross(t.v),w=p-t.a;
                const float a=t.u.dot(q);
                if(fabsf(a)<1.e-8f)continue;
                const float u=w.dot(q)/a;
                if(u<0.f||u>1.f)continue;
                const Vec r=w.cross(t.u);
                const float v=d.dot(r)/a;
                if(v<0.f||v+u>1.f)continue;
                const float z=t.v.dot(r)/a;
                if(z>.011f&&z<limit){if(any)return 0.f;limit=z;}
            }
        }
        return limit;
    }
};
struct Item{
    string label;
    Vec offset;
    float angle;
    vector<Face> faces;
    uint32_t stamp=2166136261u;
    Item(const string& tag,Vec origin={},float yaw=0):label("Site"+tag),offset(origin),angle(yaw){
        auto src=fs::path(label+".meshbin");
        const size_t bytes=fs::file_size(src);
        if(bytes%40||!bytes||bytes>40000000)throw runtime_error(label);
        faces.resize(bytes/40);
        auto* data=reinterpret_cast<char*>(faces.data());
        if(!ifstream(src,ios::binary).read(data,streamsize(bytes)))throw runtime_error("mesh input");
        for(size_t k=0;k<bytes;++k)stamp=(stamp^uint8_t(data[k]))*16777619u;
        const float sn=sinf(angle*.01745329252f),cs=cosf(angle*.01745329252f);
        for(auto& f:faces)for(auto& p:f.p)
            p=offset+Vec{p.x*cs-p.y*sn,p.x*sn+p.y*cs,p.z};
    }
    void insert(Room& room)const{
        for(const auto& f:faces){
            if(f.slot==4||f.slot==7||f.slot==10)continue;
            const auto& p=f.p;
            room.tris.push_back({p[0],p[2]-p[0],p[1]-p[0],(p[0]+p[1]+p[2])*(1.f/3.f)});
        }
    }
};
struct Emitter{Vec centre,u,v;};
struct Rig{Emitter cool,warm;};
constexpr Rig hospital{{{-142,-116,294},{41,0,0},{0,52,0}},{{-51,157,266},{29,0,0},{0,47,0}}};
constexpr Rig electrical{{{-126,-118,275},{49,0,0},{0,0,31}},{{146,-102,248},{34,0,0},{0,0,42}}};
constexpr int sky=56,area=19;
struct Samples{
    array<Vec,sky> rays{};
    array<Vec,area> disc{};
    Samples(){
        for(int j=0;j<sky;++j){
            const float q=(float(j)+.5f)/sky,r=sqrtf(q),t=float(j)*2.39996323f;
            rays[j]={r*cosf(t),r*sinf(t),sqrtf(1.f-q)};
        }
        for(int j=0;j<area;++j){
            const float r=sqrtf((float(j)+.5f)/area),t=float(j)*2.39996323f;
            disc[j]={r*cosf(t),r*sinf(t),0};
        }
    }
};
static const Samples taps;
float irradiance(Vec p,Vec n,const Room& region,const Emitter& lamp){
    float energy=0;
    for(Vec uv:taps.disc){
        const Vec ray=lamp.centre+lamp.u*uv.x+lamp.v*uv.y-p;
        const float dist2=ray.dot(ray);
        const float distance=sqrtf(dist2);
        if(distance<.5f)continue;
        const Vec path=ray*(1.f/distance);
        const float incident=n.dot(path);
        if(incident<=0.f||!region.trace(p,path,distance-.1f,true))continue;
        energy+=incident*min(1.26f,1.65f/(1.f+dist2/36000.f));
    }
    return min(1.f,energy/area);
}
using Triple=array<uint8_t,3>;
uint8_t pack(float v){return uint8_t(max(0.f,min(255.f,255.f*v+.5f)));}
Triple sample(Vec p,Vec n,const Room& room,const Rig& rig){
    const Vec a=n.cross(fabsf(n.z)>.9f?Vec{1,0,0}:Vec{0,0,1}).unit(),b=n.cross(a);
    float skyLight=0;
    for(const auto& r:taps.rays){
        const Vec d=a*r.x+b*r.y+n*r.z;
        const float h=room.trace(p,d,66.f,false);
        // Distinct weighting near rubber lips and on the opposite wall.
        skyLight+=h*1.146f/(h+9.64f);
    }
    return {pack(skyLight/sky),pack(irradiance(p,n,room,rig.cool)),pack(irradiance(p,n,room,rig.warm))};
}
void bake(const Item& model,const Room& room,const Rig& rig){
    const int count=int(model.faces.size());
    vector<Triple> colour(size_t(count)*3);
    #pragma omp parallel for schedule(dynamic,32)
    for(int i=0;i<count;++i){
        const Face& f=model.faces[i];
        const auto& p=f.p;
        const Vec mid=(p[0]+p[1]+p[2])*(1.f/3.f);
        const Vec n=(p[2]-p[0]).cross(p[1]-p[0]).unit();
        for(int j=0;j<3;++j){
            const Vec v=p[j]+n*.121f+(mid-p[j])*.016f;
            colour[i*3+j]=(f.slot==4||f.slot==7||f.slot==10)?Triple{255,0,0}:sample(v,n,room,rig);
        }
    }
    const string name=model.label+"Light.topo";
    ofstream stream(name,ios::binary);
    stream.write("PPLIGHT1",8);
    stream.write(reinterpret_cast<const char*>(&model.stamp),4);
    stream.write(reinterpret_cast<const char*>(colour.data()),streamsize(3*colour.size()));
    stream.close();
    if(!stream.good())throw runtime_error(name);
    cout<<"LIGHT "<<name<<" triangles="<<count<<" rays="<<size_t(count)*3*(sky+2*area)<<endl;
}
void feed(vector<Item> fixed,const Rig& rig,vector<Item> additions={}){
    Room room;
    for(auto& p:fixed)p.insert(room);
    room.construct(0,int(room.tris.size()));
    for(const auto& p:fixed)bake(p,room,rig);
    // The three sets of personal equipment are mutually exclusive.
    // Never let a hidden oxygen bottle cast a shadow across another feed.
    for(const auto& p:additions){
        Room local;local.tris=room.tris;
        p.insert(local);
        local.construct(0,int(local.tris.size()));
        bake(p,local,rig);
    }
}
int main(){
    try{
        feed({Item("Cabin"),Item("Cradle")},hospital,
             {Item("Bay065"),Item("Bay069"),Item("Bay073"),Item("Cleaner",{-38,177,.3f},178)});
        // With the privacy film clear, the liner only occludes itself.
        // Use the two much smaller inspection lights inside the return hood.
        const Rig inside{{{-30,-16,227},{5,0,0},{0,9,0}},{{-32,28,174},{0,5,0},{0,0,11}}};
        feed({Item("Recline")},inside);
        feed({Item("TerminalWall"),Item("Switchboard"),Item("RailGate",{-290,0,0})},electrical);
        // Articulated parts are shaded at runtime. They must not leave a
        // static double shadow at the old latch or cut-out position.
        cout<<"KEPLER_LIGHT_OK"<<endl;
    }catch(const exception& why){cerr<<why.what()<<endl;return 1;}
}
