// SPDX-License-Identifier: MIT
#include "MeridianStage.h"
#include "ZenithDock.h"
#include "Components/ExponentialHeightFogComponent.h"

using namespace M11Art;
namespace M11Landscape {
float Step(int i,int lo,int hi,float scale){
    const int edge=FMath::Clamp(i,lo,hi);
    const float a=float(i-edge);
    // The far mesh continues past the fog cut-off in every direction.
    // Preserve the central eight-metre lattice used for suspension contact.
    const float r=FMath::Abs(a);
    return edge*scale+a*(scale+r*(.05f+r*(.00129f+.000021f*r)));
}
// Preserve the vehicle survey grid. Offshore, keep enough samples
// to resolve individual coves before coarsening into the haze.
float StrandY(int i){
    if(i<13)return Step(i,-200,12,8.f);
    const float u=float(i-12);
    return 96.f+u*(8.f+.0091f*u+.000463f*u*u);
}
float FirnGrid(int i){
    const int edge=FMath::Clamp(i,-100,100);
    const float u=float(i-edge);
    return 8.f*edge+u*(8.f+.052f*FMath::Abs(u)+.00138f*u*u);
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
    const float far=Blend(r,942.f,3187.f);
    const float spurs=Blend(r,331.f,1081.f);
    const float p=(x+.63f*y)*.00054f+.117f*d;
    const float q=(y-.63f*x)*.00062f;
    const float driftA=Geo::Relief(p*1.27f,q*.79f);
    const float mass=Geo::Relief(p*.62f+7.1f,q*.47f-3.8f);
    const float ridgeA=1.f-FMath::Abs(Geo::Relief(p*3.19f+.68f*driftA,q*1.98f));
    const float bank=FMath::Pow(Blend(.53f+.584f*mass+.21f*driftA,.11f,.976f),1.28f);
    const float channel=Blend(FMath::Abs(q+.536f*mass+.201f*driftA),.091f,.711f);
    const float range=far*(78.f+153.f*bank+channel*(341.f+256.f*mass+91.f*driftA+
        (88.f+118.f*bank)*ridgeA*ridgeA+31.f*d+12.f*a+33.f*ridge));
    const float relief=spurs*(18.f+18.f*a+13.f*ridge+(1.f-far)*8.f*b+3.f*c);
    const float path=FMath::Abs(across+.067f*main+6.91f*a+4.31f*b);
    const float trench=FMath::Exp(-FMath::Square(path/73.f));
    const float lip=FMath::Exp(-FMath::Square((path-96.f)/34.f));
    const float drift=Blend(main,-1059,-300)*(1.f-Blend(main,257,394));
    float h=5.94f+deposit+range+relief+drift*(lip*(9.52f+b*6.142f+c*3.672f)-trench*6.99f);
    // Eight compression zones on the trench berm are levelled by the
    // winch crew. These are baked into the same grid used for the feet.
    if(r<232.f)for(int pod=0;pod<4;++pod)for(int side:{-1,1}){
        const V footprint=M11Ferry::Footprint(pod,side);
        const float dx=float(footprint.X)-x,dy=float(footprint.Y)-y;
        const float fall=Blend(FMath::Max(FMath::Abs(dx),FMath::Abs(dy)),15.1f,23.77f);
        const float bench=11.81f+1.87f*Geo::Relief(float(footprint.X)*.0061f,float(footprint.Y)*.0102f);
        h=FMath::Lerp(bench,h,fall);
    }
    return h;
}
// The survey lattice is authoritative throughout the drive area. Beyond
// the vehicle fence use wider terrain bands instead of stretching an 8 m
// sample of trail rubble onto triangles hundreds of metres across.
float Inland(int place,float x){
    const float blend=Blend(FMath::Abs(x),1640.f,3840.f);
    if(!blend)return M11::Geo::Beach(place,x);
    const float u=x*.001f+place*3.612f;
    const float bay=413.f*M11::Geo::Relief(u*.381f,2.613f)+112.f*M11::Geo::Relief(u*.9f,1.38f);
    return FMath::Lerp(M11::Geo::Beach(place,x),bay,blend);
}
float Headland(int place,float x,float y,float coast){
    const float reach=FMath::Max(FMath::Abs(x),-y);
    const float skirt=Blend(reach,1610.f,2538.f);
    if(!skirt)return M11::Geo::Bed(place,x,y);
    if(y>coast+149.f)return -8.7f;
    using M11::Geo;
    // Scale in kilometres. Rotate every octave independently, bend the
    // valley axis and put a low apron between the ridge and the surf.
    const float u=x*.001f+place*5.61f,v=y*.001f-place*9.63f;
    const float w=Geo::Relief(.38f*u-.216f*v,.27f*u+.4f*v);
    const float f=Geo::Relief(.129f*u+.07f*v+34.f,-.069f*u+.121f*v);
    const float along=.611f*u+.692f*v+.439f*w+.237f*f;
    const float side=.77f*v-.382f*u+.34f*w;
    const float hill=Geo::Relief(.66f*along+12.433f,.637f*side);
    const float facet=Geo::Relief(.74f*u-.58f*v+hill,.51f*u+.652f*v-.671f*w);
    const float cleft=Geo::Relief(1.326f*along-.317f*facet,.892f*side+.993f);
    const float spur=FMath::Square(1.082f-FMath::Sqrt(.018f+cleft*cleft));
    const float talus=Geo::Relief(1.92f*u+2.32f*v-.681f*hill,2.53f*u-1.417f*v+facet);
    const float width=1.f-Blend(reach,4390.f,7903.f);
    const float valley=Blend(FMath::Abs(side+.588f*hill+.7f*f+3.18f),.1f,1.321f);
    const float block=192.f+155.f*hill+94.f*f+46.f*facet;
    const float strips=valley*(252.f+146.f*hill+76.f*facet+148.f*w+123.f*spur)+64.f*spur;
    const float high=FMath::Max(73.f,block+strips+52.f*width*talus);
    const float sea=coast-y;
    const float result=-8.7f+Blend(sea,-126.f,211.f)*42.f
        +Blend(sea,18.f,1740.f+389.f*facet+317.f*hill)*high;
    return skirt>=1.f?result:FMath::Lerp(Geo::Bed(place,x,y),result,skirt);
}
float Terrain(int place,float x,float y){
    if(place<0)return Ice(x,y);
    const float bed=Headland(place,x,y,Inland(place,x));
    if(y<=1710||y>12300)return bed;
    // A drowned, faulted coastline. The two outcrops are fragments of
    // one inclined ridge; their submarine shelf is outside the pilot area.
    const float seed=241.7f*place;
    const float a=(x+seed)*.001f,b=(y-620.f*place)*.001f;
    const float curl=M11::Geo::Relief(a*.71f-71.73f,b*.57f+38.15f);
    const float pocket=M11::Geo::Relief(a*2.43f+.382f*curl,b*2.79f-1.34f);
    const float fine=M11::Geo::Relief(2.42f*a+1.79f*b+.86f,b*3.06f-a*1.63f+.71f*curl);
    const float major=M11::Geo::Relief(a*.36f+.71f,b*.47f-9.71f);
    const float spine=1.f-FMath::Abs(M11::Geo::Relief(a*1.7f,b*3.04f+.411f*curl));
    const float u=FMath::Abs(y-3438.f-573.f*curl-138.f*pocket-.158f*x);
    const float v=FMath::Abs(y-5577.f+883.f*curl-256.f*pocket+.34f*x);
    const float ridge=(1.f-Blend(u,167,871))*(.63f+.39f*major+.4f*curl);
    const float opposite=(1.f-Blend(v,171,1098))*(.51f+.67f*major-.51f*curl);
    const float bank=FMath::Max(ridge,opposite);
    const float margin=Blend(y,1710,2316)*(1.f-Blend(y,8061,12053));
    const float head=bank*(174.f+161.f*spine+86.f*pocket+48.f*fine);
    const float reach=1.f-Blend(FMath::Abs(x),7124.f,10811.f);
    return bed+margin*reach*(head-86.f+59.f*pocket+21.f*fine);
}
double Contact(int place,double x,double y){
    const float x0=FMath::FloorToFloat(float(x*.125))*8.f;
    const float y0=FMath::FloorToFloat(float(y*.125))*8.f;
    const double a=(x-x0)*.125,b=(y-y0)*.125;
    // Two triangles per 8 m cell, same diagonal as Grid.
    const float sw=Terrain(place,x0,y0),ne=Terrain(place,x0+8.f,y0+8.f);
    if(a>=b)return sw*(1.-a)+ne*b+Terrain(place,x0+8.f,y0)*(a-b);
    return sw*(1.-b)+ne*a+Terrain(place,x0,y0+8.f)*(b-a);
}
void Grid(CoastBatch& out,int k,int nx){
    const int a=k-nx-1;
    out.Faces.Append({a,k,a+1,a,k-1,k});
}
}
void FMeridianStage::Site(int id){
    Region=id;
    Retire(Port);Port=Q.Group();Order=-1;
    Beacons.Reset();Collectors.Reset();Rigging.Reset();Shoals.Reset();Shrubs.Reset();
    PlantX=PlantY=-999;
    Civic=Runner=nullptr;
    const bool cold=id==-1;
    const float weather=!cold&&(Q.J.Planet.Storm&M11::Bit(id))?.96f:cold?.81f:id==5?.47f:.074f;
    auto* mist=NewObject<UExponentialHeightFogComponent>(Port);
    Port->AddInstanceComponent(mist);mist->SetupAttachment(Port->GetRootComponent());
    mist->SetRelativeLocation(V(0,0,3326));
    mist->SetFogDensity(cold?.0157f:.00793f+.0088f*weather);
    mist->SetFogInscatteringColor(cold?RGB(.406f,.527f,.692f):RGB(.387f,.568f,.727f));
    mist->SetDirectionalInscatteringColor(cold?RGB(.101f,.122f,.143f):RGB(.248f,.208f,.163f));
    mist->SetDirectionalInscatteringExponent(5.2f);
    mist->SetFogHeightFalloff(.283f);mist->SetFogMaxOpacity(.993f);mist->SetStartDistance(3639.f);
    // Cut beyond the entire coastline including the offshore banks and
    // every camera orbit. The sky is separate and never fogged a second time.
    mist->SetFogCutoffDistance(6800000.f);
    if(!Q.Handheld&&Q.Quality>=2){mist->SetVolumetricFog(true);mist->SetVolumetricFogDistance(47822.f);mist->SetVolumetricFogExtinctionScale(.669f);}
    mist->RegisterComponent();
    Shore();
    if(!cold){
        auto fixed=[&](const TCHAR* name,double x,double y,double z=0.,double yaw=0.,double scale=1.){
            const float ground=M11::Geo::Grade(id,float(x),float(y));
            return Place(Port,name,V(x,y,ground+z),Rot(0,yaw,0),V(scale));
        };
        // Reserved construction apron. Foundations and tracking head share a datum
        // inside the workshop footprint, out of the path of vehicles on the quay.
        const int works=M11::Alliance(id);
        const TCHAR* facility[]={TEXT("Seaclock"),TEXT("PhaseHall"),TEXT("RaftWorks")};
        const V berth(74.,-177.,M11::Geo::Grade(id,74.f,-177.f));
        Civic=Place(Port,facility[works],berth);
        Civic->SetVisibility(false);
        if(works==1){
            Runner=Place(Port,TEXT("PilotArray"),berth+Models.Socket(TEXT("PilotArray")));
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
        M11Art::CoastBatch lane;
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
        // These addresses are also used for ground clearance, roof limits
        // and chart footprints. A service mast stays on the open side, out of
        // the pressurised vault. Connect it to the wall by a surveyed feeder.
        const auto pad=M11::Geo::Centre(id);
        const auto anchor=M11::Geo::Mark(id,M11::Atlas[id].Pilot);
        const double padGrade=M11::Geo::Grade(id,pad.X,pad.Y);
        const V origin(pad.X,pad.Y,padGrade);
        const TCHAR* keys[]={TEXT("ZExchange"),TEXT("ZPlinth"),TEXT("ZPens"),
            TEXT("ZNursery"),TEXT("ZFoundry"),TEXT("ZObservatory")};
        if(id==2){
            const V raft(pad.X,pad.Y,0.);
            Place(Port,keys[id],raft);
        }else{
            Place(Port,keys[id],origin);
            if(id==1){
                Collectors.Add(Place(Port,TEXT("ZReceiver"),origin+Models.Socket(TEXT("ZReceiver"))));
            }
        }
        if(M11::Atlas[id].Pilot==M11::Badger){
            const double stop=pad.Y-(id==4?11.:pad.R-2.5);
            const double begin=anchor.Y+3.9;
            const int runs=FMath::Max(1,FMath::CeilToInt((stop-begin)/4.93));
            auto station=[&](int k){
                const double y=FMath::Lerp(begin,stop,double(k)/runs);
                return V(pad.X,y,M11::Geo::Grade(id,pad.X,float(y))+.051);
            };
            for(int k=0;k<runs;++k){
                V p=station(k),q=station(k+1),axis=q-p;
                Models.Stamp(lane,TEXT("ZFeed"),(p+q)*.5,axis.Rotation(),V(axis.Size(),1.,1.));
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
                Place(Port,TEXT("ZSyncDock"),mark);
                marker(TEXT("Cache"),cache,1.47f);
            }else if(craft==1){
                mark.Z-=44.;cache.Z-=65.;
                if(id!=5&&id!=1)marker(TEXT("Array"),mark);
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
        for(int k=0;k<M11::Geo::DishCount(id);++k){
            const float factor=M11::Geo::Aperture(id,k);
            M11::Point foot;
            if(!M11::Geo::Receiver(id,k,foot))continue;
            const V a=Pos(foot);
            Place(Port,TEXT("ZPlinth"),a,Rot::ZeroRotator,V(factor));
            Collectors.Add(Place(Port,TEXT("ZReceiver"),a+Models.Socket(TEXT("ZReceiver"))*factor,Rot::ZeroRotator,V(factor)));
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
    const V datum=(M11Ferry::Footprint(0,-1)+M11Ferry::Footprint(3,-1))*.5;
    const V spacing=M11Ferry::Pads[3]-M11Ferry::Pads[0];
    Earth->SetVectorParameterValue(TEXT("Berth"),RGB(float(datum.X),float(datum.Y),Region==0?1.f:0.f));
    Earth->SetVectorParameterValue(TEXT("Hardpoint"),RGB(float(.5*spacing.X),
        float(.5*spacing.Y+2.5),float(M11Ferry::Shoulder+M11Ferry::OutriggerSpan)));
    Earth->SetScalarParameterValue(TEXT("Ground"),cold?0:1.f);
    Earth->SetScalarParameterValue(TEXT("Frost"),cold?1.f:0);
    Earth->SetVectorParameterValue(TEXT("SkyFill"),cold?RGB(.193f,.303f,.474f):RGB(.107f,.154f,.197f));
    Ocean->SetScalarParameterValue(TEXT("Wind"),float(Region));
    const RGB waters[]={{.009f,.137f,.157f},{.009f,.086f,.139f},{.024f,.167f,.116f},
        {.014f,.099f,.124f},{.023f,.071f,.093f},{.009f,.054f,.079f}};
    Ocean->SetVectorParameterValue(TEXT("Water"),waters[FMath::Max(Region,0)]);
    {
        CoastBatch soil;
        const int w=cold?316:360,h=cold?549:667,nx=w*2+1;
        soil.P.Reserve(nx*h);soil.Faces.Reserve(6*nx*h);
        for(int iy=0;iy<h;++iy){
            float y=cold?FirnGrid(iy-h/2)-496.f:StrandY(iy-360);
            const float dy=cold?FMath::Clamp(.29f*(FirnGrid(iy-h/2+1)-FirnGrid(iy-h/2-1)),4.f,133.f):
                FMath::Clamp(.31f*(StrandY(iy-359)-StrandY(iy-361)),4.f,313.f);
            for(int ix=-w;ix<=w;++ix){
                float x=cold?FirnGrid(ix):Step(ix,-200,200,8.f);
                float z=Terrain(Region,x,y);
                const float dx=cold?FMath::Clamp(.29f*(FirnGrid(ix+1)-FirnGrid(ix-1)),4.f,133.f):
                    FMath::Clamp(.31f*(Step(ix+1,-200,200,8.f)-Step(ix-1,-200,200,8.f)),4.f,313.f);
                V normal((Terrain(Region,x-dx,y)-Terrain(Region,x+dx,y))/dx,
                         (Terrain(Region,x,y-dy)-Terrain(Region,x,y+dy))/dy,2.);
                normal.Normalize();
                int k=soil.P.Emplace(x*100.,y*100.,z*100.);
                soil.N.Add(normal);soil.Tile.Emplace(x,y);
                const float inland=cold?1220.f:Inland(Region,x)-y;
                soil.Finish.Emplace(z,!cold&&y>1710.f?FMath::Max(.0f,z*5.7f):inland);
                const float dust=.447f+.426f*M11::Geo::Relief(.0043f*x+.0021f*y,.0038f*y-.0019f*x)
                    +.284f*M11::Geo::Relief(.009f*x,.0075f*y);
                soil.Metal.Emplace(1.-normal.Z,Blend(dust,.536f,.991f)*(Region==4?1.03f:.724f));
                if(iy&&ix!=-w)Grid(soil,k,nx);
            }
        }
        soil.Send(Q.Triangles(Port,Earth),true);
    }
    if(cold)return;
    CoastBatch sea;
    constexpr int w=360,h=387,nx=w*2+1;
    for(int iy=0;iy<h;++iy){
        const float y=StrandY(iy-80);
        for(int ix=-w;ix<=w;++ix){
            const float x=Step(ix,-200,200,8.f);
            int k=sea.P.Emplace(x*100.,y*100.,0.);
            sea.N.Add(V::UpVector);sea.Tile.Emplace(x,y);
            // Share the exact offshore vertices and coastline with the bed.
            // The shoal shader uses signed depth, even where an islet cuts
            // across a crest. Never use the distance from the world origin.
            sea.Finish.Emplace(y-Inland(Region,x),y>1710.f?-Terrain(Region,x,y):128.f);
            if(iy&&ix!=-w)Grid(sea,k,nx);
        }
    }
    auto* tidal=Q.Triangles(Port,Ocean);sea.Send(tidal);
    tidal->SetBoundsScale(1.121f);
}
void FMeridianStage::Foliage(){
    if(Region>=0){Wood();return;}
    CoastBatch rocks;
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
