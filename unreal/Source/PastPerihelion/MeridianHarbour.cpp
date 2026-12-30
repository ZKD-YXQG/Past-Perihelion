// SPDX-License-Identifier: MIT
#include "MeridianStage.h"
#include "Components/ExponentialHeightFogComponent.h"

using namespace M11Art;
namespace M11Landscape {
float Step(int i,int lo,int hi,float scale){
    const int edge=FMath::Clamp(i,lo,hi);
    const float a=float(i-edge);
    // The far mesh continues past the fog cut-off in every direction.
    // Preserve the central eight-metre lattice used for suspension contact.
    return edge*scale+a*(scale+.194f*FMath::Abs(a)+.033f*a*a);
}
float Ice(float x,float y){
    using M11::Geo;
    const float main=x+126.f,across=y+496.f;
    const float r=FMath::Sqrt(main*main+across*across);
    const float a=Geo::Relief(.0041f*x,.0041f*y);
    const float b=Geo::Relief(.011f*x,.009f*y);
    const float c=Geo::Relief(.034f*x,.051f*y);
    const float d=Geo::Relief(.0011f*x,.00177f*y);
    const float ridge=1.f-FMath::Abs(Geo::Relief((x+91.f*b)*.0035f,.0027f*y));
    const float deposit=2.7f*a+2.1f*b+1.45f*c;
    const float far=Blend(r,951.f,4677.f);
    const float spurs=Blend(r,331.f,1081.f);
    const float range=far*(282.f+118.f*d+56.f*a+54.f*ridge+13.f*b+6.f*c);
    const float relief=spurs*(28.f+33.f*a+27.f*ridge+12.f*b+5.f*c);
    const float path=FMath::Abs(across+.067f*main+6.91f*a+4.31f*b);
    const float trench=FMath::Exp(-FMath::Square(path/73.f));
    const float lip=FMath::Exp(-FMath::Square((path-96.f)/34.f));
    const float drift=Blend(main,-1059,-300)*(1.f-Blend(main,257,394));
    return 5.94f+deposit+range+relief+drift*(lip*(9.52f+b*6.142f+c*3.672f)-trench*6.99f);
}
float Terrain(int place,float x,float y){
    if(place<0)return Ice(x,y);
    const float bed=M11::Geo::Bed(place,x,y);
    if(y<=604||y>8500)return bed;
    // Broken offshore shelves, beyond the navigable sound.
    float shoal=FMath::Abs(y-3050.f-428.f*FMath::Cos(x*.00162f+place));
    float outer=1.f-Blend(shoal,48,771);
    return bed+outer*(68.f+64.f*FMath::Sin(x*.0059f+place)+34.f*FMath::Sin(y*.01f)+
        14.f*FMath::Sin(x*.033f-y*.047f));
}
void Grid(Hull& out,int k,int nx){
    const int a=k-nx-1;
    out.Faces.Append({a,k,a+1,a,k-1,k});
}
}
void FMeridianStage::Site(int id){
    Region=id;
    Retire(Port);Port=Q.Group();Order=-1;
    Beacons.Reset();Turbines.Reset();Rigging.Reset();Shoals.Reset();Shrubs.Reset();
    PlantX=PlantY=-999;
    Civic=Runner=nullptr;
    const bool cold=id==-1;
    const float weather=!cold&&(Q.J.Planet.Storm&M11::Bit(id))?.96f:cold?.81f:id==5?.47f:.074f;
    auto* mist=NewObject<UExponentialHeightFogComponent>(Port);
    Port->AddInstanceComponent(mist);mist->SetupAttachment(Port->GetRootComponent());
    mist->SetRelativeLocation(V(0,0,3326));
    mist->SetFogDensity(cold?.0191f:.0125f+.007f*weather);
    mist->SetFogInscatteringColor(cold?RGB(.406f,.527f,.692f):RGB(.387f,.568f,.727f));
    mist->SetDirectionalInscatteringColor(cold?RGB(.101f,.122f,.143f):RGB(.248f,.208f,.163f));
    mist->SetDirectionalInscatteringExponent(5.2f);
    mist->SetFogHeightFalloff(.093f);mist->SetFogMaxOpacity(.906f);mist->SetStartDistance(3639.f);
    mist->SetFogCutoffDistance(1530000.f);
    if(!Q.Handheld&&Q.Quality>=2){mist->SetVolumetricFog(true);mist->SetVolumetricFogDistance(47822.f);mist->SetVolumetricFogExtinctionScale(.669f);}
    mist->RegisterComponent();
    Shore();
    if(!cold){
        auto fixed=[&](const TCHAR* name,double x,double y,double z=0.,double yaw=0.,double scale=1.){
            const float ground=M11::Geo::Grade(id,float(x),float(y));
            return Place(Port,name,V(x,y,ground+z),Rot(0,yaw,0),V(scale));
        };
        // Reserved construction apron. Foundations and rotor share a datum
        // inside the workshop footprint, out of the path of vehicles on the quay.
        const int works=M11::Alliance(id);
        const TCHAR* facility[]={TEXT("Seaclock"),TEXT("WindHouse"),TEXT("RaftWorks")};
        const V berth(74.,-177.,M11::Geo::Grade(id,74.f,-177.f));
        Civic=Place(Port,facility[works],berth);
        Civic->SetVisibility(false);
        if(works==1){
            Runner=Place(Port,TEXT("WindRunner"),berth+Models.Socket(TEXT("WindRunner")));
            Runner->SetVisibility(false);
        }
        // The exchange stands on the seaward side of a marked service road.
        // The old launch apron remains clear under the lift units.
        fixed(TEXT("Exchange"),-142,-128);
        fixed(TEXT("Exchange"),96,-147,0,-8.,1.12);
        fixed(TEXT("Slip"),77,-218);
        fixed(TEXT("Hoist"),52,-255,.02,-148,.94);
        fixed(TEXT("Habitat"),45,-167,0,90);
        fixed(TEXT("Habitat"),114,-254,0,0);
        fixed(TEXT("Habitat"),12,-166,0,90);
        fixed(TEXT("Array"),226,-289,-2.,-25.,1.368);
        for(int s:{-1,1}){
            for(int k=0;k<5;++k){
                fixed(TEXT("LampPost"),28.+k*43,-218+s*12.51,0,-s*90.);
                fixed(TEXT("Cache"),4.+k*5,-218+s*20.237,0,s*5.193,1.524);
            }
        }
        M11Art::Hull lane;
        for(int k=-8;k<=64;k++){
            for(int side:{-1,1}){
                const float a=19.f*k;
                const float b=-218.f+9.42f*side;
                // Off-centre lay-bys are unobstructed at each service island.
                auto hub=M11::Geo::Mark(id,0);
                if(FMath::Abs(hub.X-a)<51.f||FMath::Abs(a-77.f)<5.f||a>hub.X+85.f)continue;
                Models.Stamp(lane,TEXT("Marker"),V(a,b,M11::Geo::Grade(id,a,b)),Rot::ZeroRotator,V(1.));
            }
        }
        lane.Send(Q.Triangles(Port,Paint),true);
        for(int s:{-1,1}){
            fixed(TEXT("Habitat"),-142+s*46,-128,1.89);
            fixed(TEXT("Conduit"),-142+s*23,-128,6.75);
            fixed(TEXT("Clock"),-142+s*83,-128,.1,0,.831);
            fixed(TEXT("Habitat"),-142+s*46,-82,1.89,s*90.);
        }
        Rigging.Emplace(id,fixed(TEXT("Habitat"),-142,-169,1.89,90));
        Rigging.Emplace(id,fixed(TEXT("Conduit"),-142,-145,6.73,90));
        for(int s:{-1,1}){
            for(int k=0;k<4;++k){
                fixed(TEXT("Cache"),-142+s*(29.+6*k),-166,0.,45.*k,1.49);
            }
        }
        Place(Port,TEXT("TidePier"),V(-49,26,0));
        Place(Port,TEXT("Hoist"),V(-49,35,3.91),Rot(0,24,0));
        Place(Port,TEXT("Hoist"),V(-49,-10,3.91),Rot(0,-153,0),V(.81));
        auto marker=[&](const TCHAR* key,V p,float scale=1.f){
            auto* piece=Place(Port,key,p,Rot::ZeroRotator,V(scale));
            if(p.Z<.5)Beacons.Emplace(piece,p);
        };
        for(int craft=0;craft<3;++craft){
            V mark=Pos(M11::Geo::Mark(id,craft));
            V cache=Pos(M11::Geo::Cache(id,craft));
            if(craft==0){
                marker(TEXT("Clock"),mark);
                marker(TEXT("Cache"),cache,1.47f);
            }else if(craft==1){
                mark.Z-=44.;cache.Z-=65.;
                marker(TEXT("Array"),mark);
                marker(TEXT("Array"),cache,.754f);
            }else{
                marker(TEXT("Buoy"),mark);marker(TEXT("Buoy"),cache,1.378f);
            }
        }
        // Littoral range lights lead out of the mechanical harbour.
        for(int k=0;k<6;++k){
            const double a=21.+67.*k;
            const V m=Pos(M11::Geo::Mark(id,2));
            const double b=102.+(m.Y-102.)*a/m.X;
            for(int s:{-1,1})marker(TEXT("Mooring"),V(a,b+s*(19.+3*k),0.),.8f);
        }
        Place(Port,TEXT("TidePier"),V(158,22,0),Rot(0,0,0));
        Place(Port,TEXT("Hoist"),V(158,26,3.97),Rot(0,48,0),V(1.43));
        Place(Port,TEXT("Hoist"),V(158,63,3.93),Rot(0,-138,0));
        // Each region has a different industrial footprint visible from a canopy.
        const int mills=id==1?16:id==5?3:6;
        for(int k=0;k<mills;++k){
            const float factor=(id==1?2.f:1.1f)+.15f*(k%4);
            M11::Point foot;
            if(!M11::Geo::Rotor(id,k,foot))continue;
            V a=Pos(foot);
            Place(Port,TEXT("WindPost"),a,Rot::ZeroRotator,V(factor));
            Turbines.Add(Place(Port,TEXT("Turbine"),a+Models.Socket(TEXT("Turbine"))*factor,Rot::ZeroRotator,V(factor)));
        }
        if(id==5||id==0){
            for(int i=0;i<(id?9:2);++i)fixed(TEXT("Array"),-320-i*104,-735.-236.*FMath::Cos(double(i)),-1.,-73.,id?1.606:1.);
        }
        if(id==4||id==3){
            for(int i=0;i<4;++i){
                fixed(id==4?TEXT("Hoist"):TEXT("Habitat"),482.+i*66.,-449.,-1.,i*37.,1.62);
                fixed(TEXT("Habitat"),483.+i*66.,-527.,1.,-17.,1.78);
            }
        }
        if(id==2){
            for(int i=0;i<4;++i){
                Place(Port,TEXT("TidePier"),V(-660.+i*162.,177.,0),Rot(0,-11,0));
                Place(Port,TEXT("Hoist"),V(-665.+i*162.,166.,3.88),Rot(0,47,0),V(.815));
                for(int k=0;k<5;++k)marker(TEXT("Buoy"),V(-638.+i*162.,124.+26*k,0),.724f);
            }
        }
    }
    Foliage();
    UE_LOG(LogTemp,Display,TEXT("MERIDIAN_COAST region=%d foliage=%d"),id,Shrubs.Num());
}
void FMeridianStage::Shore(){
    using namespace M11Landscape;
    const bool cold=Region<0;
    const RGB tones[]={{.829f,1.092f,.80f},{1.31f,1.15f,.722f},{.62f,1.f,.891f},
        {.771f,1.264f,.817f},{1.228f,.702f,.534f},{.748f,.944f,1.133f}};
    Earth->SetVectorParameterValue(TEXT("ZoneTint"),tones[FMath::Max(Region,0)]);
    Earth->SetScalarParameterValue(TEXT("Ground"),cold?0:1.f);
    Earth->SetScalarParameterValue(TEXT("Frost"),cold?1.f:0);
    Earth->SetVectorParameterValue(TEXT("SkyFill"),cold?RGB(.193f,.303f,.474f):RGB(.107f,.154f,.197f));
    Ocean->SetScalarParameterValue(TEXT("Wind"),float(Region));
    const RGB waters[]={{.009f,.137f,.157f},{.009f,.086f,.139f},{.024f,.167f,.116f},
        {.014f,.099f,.124f},{.023f,.071f,.093f},{.009f,.054f,.079f}};
    Ocean->SetVectorParameterValue(TEXT("Water"),waters[FMath::Max(Region,0)]);
    {
        Hull soil;
        const int w=286,h=389,nx=w*2+1;
        soil.P.Reserve(nx*h);soil.Faces.Reserve(6*nx*h);
        for(int iy=0;iy<h;++iy){
            float y=Step(iy-277,-200,12,8.f);
            for(int ix=-w;ix<=w;++ix){
                float x=Step(ix,-200,200,8.f);
                float z=Terrain(Region,x,y);
                V normal(Terrain(Region,x-4,y)-Terrain(Region,x+4,y),Terrain(Region,x,y-4)-Terrain(Region,x,y+4),8.);
                normal.Normalize();
                int k=soil.P.Emplace(x*100.,y*100.,z*100.);
                soil.N.Add(normal);soil.Tile.Emplace(x,y);
                soil.Finish.Emplace(z,cold?1220.f:M11::Geo::Beach(Region,x)-y);
                const float dust=.486f+.388f*FMath::Sin(x*.021f+y*.014f)+.34f*FMath::Sin(y*.0232f+x*.02738f);
                soil.Metal.Emplace(1.-normal.Z,Blend(dust,.536f,.991f)*(Region==4?1.03f:.724f));
                if(iy&&ix!=-w)Grid(soil,k,nx);
            }
        }
        soil.Send(Q.Triangles(Port,Earth),true);
    }
    if(cold)return;
    Hull sea;
    constexpr int w=289,h=309,nx=w*2+1;
    for(int iy=0;iy<h;++iy){
        const float y=Step(iy-16,-16,202,8.f);
        for(int ix=-w;ix<=w;++ix){
            const float x=Step(ix,-200,200,8.f);
            int k=sea.P.Emplace(x*100.,y*100.,0.);
            sea.N.Add(V::UpVector);sea.Tile.Emplace(x,y);
            sea.Finish.Emplace(y-M11::Geo::Beach(Region,x),FMath::Sqrt(x*x+y*y));
            if(iy&&ix!=-w)Grid(sea,k,nx);
        }
    }
    auto* tidal=Q.Triangles(Port,Ocean);sea.Send(tidal);
    tidal->SetBoundsScale(1.121f);
}
void FMeridianStage::Foliage(){
    if(Region>=0){Wood();return;}
    Hull rocks;
    FRandomStream rng(14263);
    for(int i=0;i<1448;++i){
        float x=rng.FRandRange(-1832.f,1814.f);
        float y=rng.FRandRange(-1666.f,642.f);
        if(i<416){
            x=rng.FRandRange(-876.f,217.f);
            y=-496.f-.07f*(x+126.f)+(i%2?-1:1)*rng.FRandRange(74.f,126.f);
        }
        float scale=rng.FRandRange(.38f,2.76f);
        V base(x,y,M11Landscape::Ice(x,y)-.163*scale);
        Models.Stamp(rocks,i%3==0?TEXT("Tor"):TEXT("Flint"),base,Rot(0,rng.FRandRange(0.f,360.f),0),
            V(scale*1.223,scale,rng.FRandRange(.49f,1.29f)*scale),rng.FRandRange(.57f,1.36f));
    }
    rocks.Send(Q.Triangles(Port,Paint),true);
}
