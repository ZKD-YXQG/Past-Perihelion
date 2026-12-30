// SPDX-License-Identifier: MIT
// Each grove uses the same deterministic obstacle cells as the movement solver.
// Polygons stay attached to their branch axes; none of the cards face the camera.
#include "MeridianStage.h"
using namespace M11Art;
namespace M11Grove {
struct Sheet {float U,V,X,Y;};
constexpr Sheet Spruce[]={{.295f,.437f,.653f,.813f},{.635f,.419f,.965f,.836f},{.34f,.038f,.56f,.384f}};
constexpr Sheet Ash[]={{.445f,.075f,.838f,.653f},{.023f,.11f,.424f,.382f}};
constexpr Sheet Sedge[]={{.139f,.137f,.284f,.879f},{.473f,.09f,.624f,.743f},{.789f,.124f,.855f,.856f}};
struct Screen {
    CoastBatch data;
    void Branch(V root,V tip,V side,const Sheet& uv,float phase,float bend,FColor c){
        const int i=data.P.Num();
        const V normal=FVector::CrossProduct(tip-root,side).GetSafeNormal();
        data.P.Append({(root-side)*100.,(root+side)*100.,(tip+side)*100.,(tip-side)*100.});
        data.N.Append({normal,normal,normal,normal});
        data.Faces.Append({i,i+1,i+2,i,i+2,i+3});
        data.Tile.Append({UV(uv.U,uv.Y),UV(uv.X,uv.Y),UV(uv.X,uv.V),UV(uv.U,uv.V)});
        data.Finish.Append({UV(phase,0),UV(phase,0),UV(phase,bend),UV(phase,bend)});
        data.Pigment.Append({c,c,c,c});
    }
    void Stem(V a,V b,double base,double top){
        const int first=data.P.Num();
        for(int j=0;j<6;++j){
            const double t=j*UE_DOUBLE_PI/3.;
            V n(FMath::Cos(t),FMath::Sin(t),0);
            data.P.Add((a+n*base)*100.);data.P.Add((b+n*top)*100.);
            data.N.Append({n,n});data.Tile.Append({UV(j*.28,0),UV(j*.28,.37*(b-a).Size())});
            data.Finish.Append({UV(7.,.899),UV(7.,.844)});
            data.Metal.Append({UV(0.,0.),UV(0.,0.)});
            data.Pigment.Append({FColor(83,69,46),FColor(136,118,92)});
            const int l=first+2*j,r=first+2*((j+1)%6);
            data.Faces.Append({l,r+1,r,l,l+1,r+1});
        }
    }
};
}
void FMeridianStage::Wood(){
    using namespace M11Grove;
    const bool light=Q.Handheld||Q.Quality<1;
    const int site=Region;
    FRandomStream seed(189513+Region*418);
    auto rnd=[&](double a=0.,double b=1.){return double(seed.FRandRange(float(a),float(b)));};
    Screen pine,ash,roots,brush;
    CoastBatch stones;
    auto upload=[&](CoastBatch& m,Ink* material,bool shadow){
        if(m.P.Num()){
            auto* instance=Q.Triangles(Port,material);
            m.Send(instance,shadow);instance->SetBoundsScale(1.07f);
            m={};
        }
    };
    // Rows of tiles cull whole stands behind ridges without a CPU tick.
    for(int row=-62;row<4;++row){
        for(int col=-62;col<=62;++col){
            const auto loc=M11::Geo::CoverAt(site,col,row);
            if(loc.Type==M11::OpenField)continue;
            double scale=loc.Scale;
            const float x=loc.X,y=loc.Y;
            float h=M11::Geo::Grade(site,x,y);
            V point(x,y,h);
            if(loc.Type==M11::Rock||loc.Type==M11::Needles){
                const TCHAR* key=loc.Type==M11::Needles?TEXT("Spire"):row%4==0?TEXT("Tor"):
                    col%3?TEXT("Flint"):TEXT("Sandstone");
                Models.Stamp(stones,key,point-V(0,0,scale*.16),Rot(rnd(-16,16),loc.Angle,rnd(-16,16)),V(scale*rnd(.8,1.432),scale,scale*rnd(.48,1.13)),float(rnd(.56,1.073)));
                continue;
            }
            const double theta=Radians(loc.Angle);
            const float phase=float(rnd(0,6.283));
            const bool fir=loc.Type==M11::Firs;
            const double height=(fir?11.274:8.371)*scale;
            V shift=V(FMath::Cos(theta),FMath::Sin(theta),0)*(.084*height);
            roots.Stem(point-V(0,0,.64),point+shift+V(0,0,height*(fir?.94:.86)),scale*.314,.061*scale);
            const int count=fir?(light?14:31):(light?10:24);
            for(int k=0;k<count;++k){
                const double t=double(k)/count;
                const double rad=theta+k*2.39996323;
                V dir(FMath::Cos(rad),FMath::Sin(rad),0);
                V right(-dir.Y,dir.X,0);
                if(fir){
                    const double reach=height*(.293-.219*t)*rnd(.721,1.14);
                    const V piece=point+shift*(.153+.811*t)+V::UpVector*height*(.153+.811*t);
                    V tip=piece+dir*reach+V::UpVector*height*rnd(.047,.197);
                    V width=right*(.56*reach)+V::UpVector*(.629*reach);
                    const int value=FMath::Clamp(int(197+44*t+rnd(-14,14)),121,255);
                    pine.Branch(piece-dir*(reach*.173),tip,width,Spruce[k%3],phase,float(.792*reach),
                        FColor(value,value,221));
                }else{
                    const double reach=height*(.389-.12*t)*rnd(.66,1.19);
                    V p=point+V::UpVector*height*(.247+.522*t)+shift*t;
                    V tip=p+dir*reach+V::UpVector*height*rnd(.143,.43);
                    if(k%4==0&&!light)roots.Stem(p,tip,.107*scale,.035*scale);
                    V across=right*(reach*.71)+V::UpVector*(reach*.394);
                    FColor tint=site==4?FColor(253,154,56):site==3?FColor(212,244,143):FColor(247,227,176);
                    ash.Branch(p-dir*(reach*.199),tip,across,Ash[k%2],phase,float(1.14*reach),tint);
                }
            }
        }
        if(row%8==0||row==3){
            upload(pine.data,Evergreen,!light);
            upload(ash.data,Leaf,!light);
            upload(roots.data,Paint,!light);
            upload(stones,Paint,true);
        }
    }
    // Several spatial scales of detail separate the runway from the strand.
    for(int i=0;i<(light?5280:19364);++i){
        float x=float(rnd(-1413,1500));
        float y=i<9812?-218.f+float(rnd(-55,55)):float(rnd(-659,12));
        if(x>-412&&x<173&&y<-70&&y>-618)continue;
        if(FMath::Abs(y+218)<7.5f||M11::Geo::Beach(site,x)-y<14.f)continue;
        const float z=M11::Geo::Grade(site,x,y);
        if(z<1.8f)continue;
        const float height=float(rnd(.312,.942))*(1.06f+.34f*M11::Geo::Relief(x*.075f,y*.075f));
        Shrubs.Add({V(x,y,z),height,0});
        if(i%24==0){
            auto key=i%156==0?TEXT("Sprig"):i%96==0?TEXT("Agave"):i%72==0?TEXT("Firegrass"):TEXT("Rush");
            Models.Stamp(stones,key,V(x,y,z-.083),Rot(0,rnd(-180,180),0),V(.68*height));
        }
        for(int j=0;j<(light?5:13);++j){
            const double t=rnd(0,2*UE_DOUBLE_PI);
            V r(FMath::Cos(t),FMath::Sin(t),0);
            V p=V(x,y,z-.104)+r*rnd(.16,1.04);
            const V tip=p+r*rnd(.03,.52)+V(0,0,height*rnd(.7,1.34));
            V lateral(-r.Y*.157,r.X*.157,0);
            brush.Branch(p,tip,lateral,Sedge[j%3],float(t),height*13.1f,(i%17<6||site==4)?FColor(247,201,121):FColor(212,237,147));
        }
        if(brush.data.P.Num()>91652)upload(brush.data,Rush,false);
    }
    upload(brush.data,Rush,false);upload(stones,Paint,!light);
}
