// SPDX-License-Identifier: MIT
// Offline upper-hemisphere occlusion study for the wreck. Keep a superset
// of the exterior triangles, without re-meshing or moving any vertices.
// Production data is only a draw list. Physics and close cameras use every
// original triangle. No engine binaries, input photographs or GPU required.
#include <array>
#include <string>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <vector>
#include <cmath>
#include <stdexcept>
#include <iostream>
#include <iomanip>
#include <numeric>
#include <omp.h>
using namespace std;
struct P{
    float x,y,z;
    P operator-(P a)const{return {x-a.x,y-a.y,z-a.z};}
    P operator+(P a)const{return {x+a.x,y+a.y,z+a.z};}
    P operator*(float f)const{return {x*f,y*f,z*f};}
    float dot(P q)const{return x*q.x+y*q.y+z*q.z;}
    P cross(P q)const{return {y*q.z-z*q.y,z*q.x-x*q.z,x*q.y-y*q.x};}
    float length2()const{return dot(*this);}
};
struct Face{uint32_t id;P v[3];};
static_assert(sizeof(Face)==40);
constexpr double rad=3.14159265358979323846/180.;
struct Basis{
    P x,y,z;
    Basis(double a,double e){
        x={float(-sin(a*rad)),float(cos(a*rad)),0.f};
        z={float(cos(e*rad)*cos(a*rad)),float(cos(e*rad)*sin(a*rad)),float(sin(e*rad))};
        y=z.cross(x);
    }
    P project(P p)const{return {x.dot(p),y.dot(p),z.dot(p)};}
};
using Flags=vector<uint8_t>;
struct Shape{
    vector<Face> faces;
    Flags draw;
    uint32_t stamp=2166136261u;
    bool district;
    // Preserve the original survey grid for small pieces. Larger articles
    // (especially the deployed three-bank wing) expand it before workers run.
    P lo{},hi{};
    explicit Shape(string name="ArkGround"):district(name!="ArkGround"){
        lo=district?P{-3600.f,-3600.f,-1400.f}:P{-26000.f,-4500.f,-5000.f};
        hi=district?P{3600.f,3600.f,3800.f}:P{26000.f,18500.f,12000.f};
        ifstream in(name+".meshbin",ios::binary|ios::ate);
        if(!in)throw runtime_error(name);
        const auto n=size_t(in.tellg());
        if(!n||n>50000000||n%40)throw runtime_error("bad input");
        in.seekg(0);faces.resize(n/40);draw.resize(faces.size());
        char* bytes=reinterpret_cast<char*>(faces.data());
        if(!in.read(bytes,streamsize(n)))throw runtime_error("read failed");
        for(size_t k=0;k<n;k++)stamp=(stamp^uint8_t(bytes[k]))*16777619u;
        for(size_t i=0;i<faces.size();i++){
            const auto& face=faces[i];
            for(const auto& p:face.v){
                if(!isfinite(p.x)||!isfinite(p.y)||!isfinite(p.z) ||
                   max({fabsf(p.x),fabsf(p.y),fabsf(p.z)})>50000.f)throw runtime_error("invalid point");
                lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
                hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
            }
            if(face.id>=12)throw runtime_error("bad material");
            // Include every transparent sheet, running light and decal, the
            // complete hatch and the fragile upper aerials. Large faces span
            // many possible perspective directions and are always preserved.
            bool keep=permeable(face.id);
            if(district){
                draw[i]=uint8_t(keep);
                continue;
            }
            for(int j=0;j<3;j++){
                const P q=face.v[j];
                keep|=q.z>6600.f;
                keep|=fabsf(q.x-1160)<2880&&fabsf(q.y)<1980&&q.z>-570&&q.z<1800;
                keep|=(q-face.v[(j+1)%3]).length2()>2400.f*2400.f;
                // Both registry plates are reflected by the UE importer.
                keep|=(face.id==1||face.id==3)&&fabsf(q.x-1600.f)<2200.f&&q.z>1550;
            }
            draw[i]=uint8_t(keep);
        }
    }
    static bool permeable(uint32_t slot){
        return slot==4||slot==5||slot==7||slot==10;
    }
};
struct Pixel{float z=-1.e9f;int face=-1;};
struct View{double az,el;float pitch;};
void photograph(const Shape& ship,const View& view,Flags& visible){
    const Basis b(view.az,view.el);
    const float scale=1.f/view.pitch;
    // Allocate the exact projection of the bounding box, plus a guard pixel.
    float l=1.e8f,r=-l,d=l,u=-d;
    for(float x:{ship.lo.x,ship.hi.x})for(float y:{ship.lo.y,ship.hi.y})for(float z:{ship.lo.z,ship.hi.z}){
        const auto p=b.project({x,y,z});
        l=min(l,p.x);r=max(r,p.x);d=min(d,p.y);u=max(u,p.y);
    }
    const int w=int(ceil((r-l)*scale))+3,h=int(ceil((u-d)*scale))+3;
    vector<Pixel> image(size_t(w)*h);
    for(int i=0;i<int(ship.faces.size());i++){
        const Face& f=ship.faces[i];
        if(Shape::permeable(f.id))continue;
        const P a=b.project(f.v[0]);
        const P s=b.project(f.v[2]-f.v[0]),t=b.project(f.v[1]-f.v[0]);
        const float area=s.x*t.y-s.y*t.x;
        if(area<.0001f)continue;
        const float x0=(a.x-l)*scale+1.f,y0=(a.y-d)*scale+1.f;
        const int left=int(ceil(x0+min(0.f,min(s.x,t.x))*scale));
        const int right=int(floor(x0+max(0.f,max(s.x,t.x))*scale));
        const int bottom=int(ceil(y0+min(0.f,min(s.y,t.y))*scale));
        const int top=int(floor(y0+max(0.f,max(s.y,t.y))*scale));
        if(left<0||right>=w||bottom<0||top>=h)throw runtime_error("hull envelope");
        const float dx=t.y*view.pitch/area,dy=-t.x*view.pitch/area;
        const float ex=-s.y*view.pitch/area,ey=s.x*view.pitch/area;
        for(int y=bottom;y<=top;y++){
            const float a0=(float(y)-y0)*dy,b0=(float(y)-y0)*ey;
            Pixel* row=image.data()+size_t(y)*w;
            for(int x=left;x<=right;x++){
                const float h0=float(x)-x0;
                const float v=a0+h0*dx,m=b0+h0*ex;
                if(v>=0&&m>=0&&v+m<=1.f){
                    const float z=a.z+s.z*v+t.z*m;
                    if(z>row[x].z)row[x]={z,i};
                }
            }
        }
    }
    for(const auto& p:image)if(p.face>=0)visible[p.face]=1;
}
Flags sweep(const Shape& hull,const vector<View>& cameras){
    const int workers=max(1,min(8,omp_get_max_threads()));
    vector<Flags> seen(workers,Flags(hull.faces.size(),0));
    const int count=int(cameras.size());
    #pragma omp parallel for schedule(dynamic,1) num_threads(workers)
    for(int i=0;i<count;i++){
        photograph(hull,cameras[i],seen[omp_get_thread_num()]);
    }
    for(int k=1;k<workers;k++)for(size_t i=0;i<hull.faces.size();i++)seen[0][i]|=seen[k][i];
    return seen.front();
}
// The district camera is pitched down by 61 degrees before the wide
// set is enabled. Sample a much wider cone for off-axis and tablet views.
// Keep the original material boundaries and every exterior detail visible
// in any view. A changed source mesh invalidates only its own sidecar.
static void districts(){
    vector<View> scan,test;
    for(int a=0;a<360;a+=15)for(int h:{12,26,38,56,72,87})
        scan.push_back({double(a),double(h),11.49f});
    scan.push_back({0.,90.,7.03f});
    for(int k=0;k<29;k++)test.push_back({fmod(17.9+k*137.508,360.),20.01+fmod(51.34*k,69.77),8.043f});
    int nearTotal=0,farTotal=0;
    for(int i=1;i<=16;i++){
        const string name=string("SiteQuarter")+(i<10?"0":"")+to_string(i);
        Shape block(name);
        const auto seen=sweep(block,scan);
        const auto audit=sweep(block,test);
        int extra=0;
        for(int j=0;j<int(block.faces.size());++j){
            auto& flag=block.draw[j];flag|=seen[j];
            if(!flag&&audit[j]){flag=1;extra++;}
        }
        const int shown=accumulate(block.draw.begin(),block.draw.end(),0);
        if(!shown||extra>300)throw runtime_error("inspect district "+name);
        cout<<name<<" visible="<<shown<<" detail="<<block.faces.size()-shown<<" restored="<<extra<<endl;
        ofstream file(name+"Roof.topo",ios::binary);
        file.write("PPROOF08",8);
        file.write(reinterpret_cast<char*>(&block.stamp),4);
        file.write(reinterpret_cast<char*>(block.draw.data()),streamsize(block.draw.size()));
        file.close();
        if(!file.good())throw runtime_error("roof output");
        nearTotal+=int(block.faces.size());farTotal+=shown;
    }
    cout<<"KEPLER_ROOFS_OK "<<farTotal<<" visible / "<<nearTotal<<" near"<<endl;
}
int main(int argc,char** argv){
    try{
        if(argc==2&&string(argv[1])=="--districts"){districts();return 0;}
        if(argc!=1)throw runtime_error("unexpected arguments");
        Shape hull;
        vector<View> training,validation;
        for(int angle=0;angle<360;angle+=12){
            for(int h:{-10,0,5,11,17,23,30,38,45,52,59,66,73,81})
                training.push_back({double(angle),double(h),19.f});
        }
        training.push_back({0,90,12.f});
        for(int k=0;k<64;k++)validation.push_back({fmod(k*137.5077+4.63,360.),2.45+fmod(k*49.839,85.61),15.613f});
        auto seen=sweep(hull,training);
        const size_t n=hull.faces.size();
        cout<<"HEMISPHERE primary="<<training.size()<<" visible="<<accumulate(seen.begin(),seen.end(),0)<<endl;
        auto exposed=sweep(hull,validation);
        int extras=0;
        for(size_t i=0;i<n;i++){
            hull.draw[i]|=seen[i];
            if(exposed[i]&&!hull.draw[i]){hull.draw[i]=1;extras++;}
        }
        cout<<"HEMISPHERE extra="<<validation.size()<<" added="<<extras<<endl;
        // Keep triangles whose three corners are shared by visible faces near a
        // silhouette between two bearings. Do not use rounded coordinates.
        struct V{P p;int face;};
        vector<V> verts;verts.reserve(n*3);
        for(int i=0;i<int(n);i++)for(const auto& p:hull.faces[i].v)verts.push_back({p,i});
        sort(verts.begin(),verts.end(),[](const auto& a,const auto& b){
            if(a.p.x!=b.p.x)return a.p.x<b.p.x;
            if(a.p.y!=b.p.y)return a.p.y<b.p.y;
            return a.p.z<b.p.z;});
        vector<int> edges(n,0);
        for(size_t j=0;j<verts.size();){
            size_t k=j;
            bool any=false;
            while(k<verts.size()&&(verts[k].p-verts[j].p).length2()==0.f){any|=seen[verts[k].face]>0||exposed[verts[k].face]>0;k++;}
            if(any)for(size_t id=j;id<k;id++)edges[verts[id].face]++;
            j=k;
        }
        for(size_t i=0;i<n;i++)if(edges[i]==3)hull.draw[i]=1;
        // Independent audit at different elevations, bearings and pixel pitch.
        vector<View> holdout;
        for(int k=0;k<37;k++)holdout.push_back({fmod(25.01+k*89.273,360.),1.43+fmod(k*21.789,84.432),17.369f});
        auto audit=sweep(hull,holdout);
        int missed=0;
        for(size_t i=0;i<n;i++)if(audit[i]&&!hull.draw[i]){missed++;hull.draw[i]=1;}
        const int shown=accumulate(hull.draw.begin(),hull.draw.end(),0);
        cout<<"HEMISPHERE audit="<<holdout.size()<<" gaps restored="<<missed<<" shown="<<shown<<" original="<<n<<endl;
        if(!shown||size_t(shown)>=n||missed>400)throw runtime_error("review coverage");
        ofstream file("SiteHorizon.topo",ios::binary);
        file.write("PPAIR008",8);
        file.write(reinterpret_cast<char*>(&hull.stamp),4);
        file.write(reinterpret_cast<char*>(hull.draw.data()),streamsize(n));
        file.close();
        if(!file.good())throw runtime_error("output");
        cout<<"KEPLER_HORIZON_OK"<<endl;
    }catch(const exception& e){cerr<<e.what()<<endl;return 1;}
}
