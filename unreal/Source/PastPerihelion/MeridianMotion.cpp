// SPDX-License-Identifier: MIT
#include "Meridian.h"

namespace M11 {
namespace {
float EaseValue(float a,float b,float rate,float dt){
    return a+(b-a)*(1.f-std::exp(-rate*dt));
}
float Tent(float x,float y){
    const float f=Bound(1.f-x*x-y*y,0,1);
    return f*f*(3.f-2.f*f);
}
float Lapse(float x,float lo,float hi){return Ramp((x-lo)/(hi-lo));}
}
float Geo::Relief(float x,float y){
    // Stationary, smooth terrain noise. Integer arithmetic keeps the same
    // stratigraphy on the CPU, irrespective of camera or frame rate.
    const auto ix=I(std::floor(x)),iy=I(std::floor(y));
    auto corner=[](I a,I b){
        auto h=std::uint32_t(a)*0x73815491u+std::uint32_t(b)*0x1d47c865u+0x874213adu;
        h^=h>>13;h*=0x87aa5b29u;h^=h>>16;
        return float(h&65535u)/32767.5f-1.f;
    };
    const float a=Ramp(x-ix),b=Ramp(y-iy);
    return Mix(Mix(corner(ix,iy),corner(ix+1,iy),a),Mix(corner(ix,iy+1),corner(ix+1,iy+1),a),b);
}
float Geo::Beach(I site,float x){
    const float s=float(site);
    return 42.f*std::sin(x*.0056f+s)*Lapse(std::abs(x),64,277)
        +18.f*std::sin(x*.0131f)-11.f+13.f*std::cos(x*.0034f+s*.726f);
}
Facility Geo::Centre(I site){
    constexpr Facility pads[]={
        {311,-147,21,44}, {755,-739,18,36}, {753,444,24,16},
        {731,-129,33,21}, {798,-129,42,68}, {1083,-863,19,37}
    };
    return pads[site];
}
float Geo::Bed(I site,float x,float y){
    const float z=Unbuilt(site,x,y);
    if(site==2)return z;
    const auto pad=Centre(site);
    const float r=Length(x-pad.X,y-pad.Y);
    if(r>pad.R+63.f)return z;
    const float h=Unbuilt(site,pad.X,pad.Y);
    return Mix(h,z,Lapse(r,pad.R+11.36f,pad.R+63.f));
}
float Geo::Unbuilt(I site,float x,float y){
    const float s=float(site),inland=Beach(site,x)-y;
    if(inland<-54.f)return -8.7f;
    const float shelf=Ramp((inland+58.f)/131.f);
    float a=x+s*2515.f,b=y+s*1386.f;
    float micro=Relief(a*.026f,b*.026f),detail=Relief(a*.012f,b*.012f);
    float shelfShape=Relief(a*.0027f,b*.0027f);
    float warp=Relief(a*.005f+43.f,b*.005f)*47.f;
    const float apron=(1.f-Lapse(std::abs(x+120.f),317.f,492.f))
            *Lapse(y,-794.f,-606.f)*(1.f-Lapse(y,-89.f,-53.f));
    float split=Lapse(inland,302.f,1137.f);
    // A broad valley, then a broken escarpment and distinct ridge lines.
    float mass=Relief((a+warp)*.00151f,b*.00184f);
    float ridge=1.f-std::abs(Relief((a+warp)*.00631f,b*.0032f));
    float hill=141.f+85.f*mass+81.f*shelfShape+94.f*ridge+35.f*detail+16.f*micro;
    float cuts=(1.f-std::abs(Relief(a*.019f,b*.009f)))*19.f;
    float far=Lapse(inland,1286.f,3185.f);
    float escarp=260.f*far*(1.f+mass+.33f*ridge+.15f*detail);
    float apronValley=(1.f-Lapse(std::abs(x+227.f),391.f,933.f))*
        Lapse(inland,186.f,412.f)*(1.f-Lapse(inland,646.f,1051.f));
    float z=15.4f*shelf-8.7f+(hill+cuts)*split*(1.f-.83f*apronValley)+escarp+
        Lapse(inland,33.f,160.f)*(micro*.75f+detail*1.592f+5.77f*shelfShape);
    z+=38.f*Tent((x-802.f-38.f*s)/342.f,(y+508.f)/161.f);
    // A permanent causeway and a flat, drained landing apron. No coincident meshes.
    const float strip=1.f-Lapse(std::abs(y+218.f),8.f,82.f);
    z=Mix(z,6.45f+1.75f*std::sin(x*.013f+s)+.81f*std::sin(x*.023f),strip);
    return Mix(z,6.8f,apron);
}
float Geo::Grade(I site,float x,float y){
    // Match the diagonal used by the render mesh. Between vertices even a
    // high frequency ripple has a predictable contact patch for the wheels.
    constexpr float step=8.f;
    float a=std::floor(x/step)*step,b=std::floor(y/step)*step;
    const float u=(x-a)/step,v=(y-b)/step;
    if(u>=v)return (1.f-u)*Bed(site,a,b)+(u-v)*Bed(site,a+step,b)+v*Bed(site,a+step,b+step);
    return (1.f-v)*Bed(site,a,b)+(v-u)*Bed(site,a,b+step)+u*Bed(site,a+step,b+step);
}
Point Geo::Dock(I site,I vehicle){
    if(vehicle==Badger)return {0,-218,Grade(site,0,-218)};
    if(vehicle==Heron)return {269,-341,Grade(site,269,-341)+25.f};
    return {0,102,0};
}
Point Geo::Mark(I site,I vehicle){
    const float s=float(site);
    if(vehicle==Badger){
        float x=site==0?311.f:530.f+67.f*s;
        float y=-218.f+34.f*std::sin(s);
        return {x,y,Grade(site,x,y)};
    }
    if(vehicle==Heron){
        float x=673.f+82.f*s,y=-708.f-31.f*s;
        return {x,y,Grade(site,x,y)+44.f};
    }
    return {535.f+75.f*s,257.f+64.f*s,0};
}
Point Geo::Cache(I site,I vehicle){
    const float s=float(site);
    if(vehicle==Badger){
        float x=1060.f+58.f*s,y=-135.f-24.f*s;
        return {x,y,Grade(site,x,y)};
    }
    if(vehicle==Heron){
        float x=-622.f-106.f*s,y=-888.f+45.f*s;
        return {x,y,Grade(site,x,y)+65.f};
    }
    return {-821.f-93.f*s,479.f+87.f*s,0.f};
}
float Geo::Tide(I site,float x,float y,float t){
    return .16f*std::sin(x*.098f+y*.031f+t*1.19f+site)
            +.072f*std::sin(y*.263f-x*.152f+t*2.02f);
}
Scatter Geo::CoverAt(I site,I col,I row){
    std::uint32_t h=std::uint32_t(col+site*619)*0xb1283f49u+std::uint32_t(row)*0x310ca61bu;
    auto sample=[&](){
        h^=h<<13;h^=h>>17;h^=h<<5;
        return float(h&65535u)/65536.f;
    };
    sample();
    float x=Interval*(col+.1f+sample()*.8f),y=Interval*(row+.1f+sample()*.8f);
    Scatter t={x,y,.61f+.79f*sample(),sample()*360.f};
    if(std::abs(x)>1930.f||y<-1930.f||y>73.f||y>Beach(site,x)-21.f)return t;
    if(x>-411&&x<266&&y>-647)return t;
    const auto centre=Centre(site);
    if(Length(centre.X-x,centre.Y-y)<centre.R+12.f)return t;
    if(y<-553.f){
        const I index=I(std::round((x+1143.f)/136.f));
        Point foot;
        if(Receiver(site,index,foot)&&Length(foot.X-x,foot.Y-y)<18.6f*Aperture(site,index)+6.47f)return t;
    }
    if(std::abs(y+218)<22)return t;
    if(x>45&&y>-280&&y<-93){
        const auto s=Mark(site,0),u=Cache(site,0);
        if(Length(s.X-x,s.Y-y)<102||Length(u.X-x,u.Y-y)<35)return t;
        if(x<s.X&&std::abs(y-Mix(-218.f,s.Y-12.f,x/s.X))<26)return t;
        if(x>=s.X-20&&x<u.X+21&&std::abs(y-Mix(s.Y-12.f,u.Y,(x-s.X)/(u.X-s.X)))<27)return t;
    }
    float grove=Relief(x*.008f+site*37.7f,y*.006f)*.47f+.54f;
    if(sample()>.42f+grove*.53f)return t;
    const bool giant=y<-921.f||std::abs(x)>1582.f;
    if(sample()<(site==4?.62f:.34f)-.14f*grove||grove<.342f){
        t.Scale*=giant?1.6f+sample()*3.6f:.962f+sample()*1.47f;
        t.Type=site==4&&sample()<.34f?Needles:Rock;
    }else{
        t.Scale*=giant?1.59f:1.19f;
        t.Type=site==5||sample()<(site==2||site==3?.19f:.49f)?Firs:Birch;
    }
    return t;
}
bool Geo::Receiver(I site,I index,Point& bottom){
    if(index<0||index>=DishCount(site))return false;
    const float u=-1143.f+136.f*index;
    const float v=-713.f-98.f*std::cos(index*.83f+site)-55.f*(index%3);
    if(site==0&&v>-657&&u>-471&&u<209)return false;
    const auto mast=Mark(site,Heron),ridge=Cache(site,Heron);
    if(Length(u-mast.X,v-mast.Y)<114.f||Length(u-ridge.X,v-ridge.Y)<114.f)return false;
    if((site==0||site==5)&&u<-263.f&&(site==5||u>-519.f))return false;
    // A tiny foundation on the ridge, with a grade-aware energy apron.
    const float z=Grade(site,u,v);
    bottom={u,v,z-.894f};
    return true;
}
float Geo::Roof(I site,float x,float y){
    float z=Grade(site,x,y);
    float high=std::max(1.f,z)+6.4f;
    const auto pad=Centre(site);
    if(Length(x-pad.X,y-pad.Y)<pad.R+6.f)
        high=std::max(high,(site==2?0.f:Grade(site,pad.X,pad.Y))+pad.H+5.4f);
    if(x>-7.f&&x<137.f&&y>-193.f&&y<-108.f)high=std::max(high,69.f);
    if(x>31.f&&x<138.f&&y>-272.f&&y<-232.f)high=std::max(high,56.f);
    if(x>122.f&&x<193.f&&y>-63.f&&y<108.f)high=std::max(high,64.f);
    if(Length(x-226.f,y+289.f)<40.f)high=std::max(high,Grade(site,226,-289)+71.f);
    if((site==3||site==4)&&x>440.f&&x<718.f&&y>-573.f&&y<-408.f)high=std::max(high,z+60.f);
    if(x<-25.f&&x>-268.f&&y>-198.f&&y<-47.f)high=std::max(high,68.f);
    if(x>-99.f&&x<-11.f&&y>-75.f&&y<115.f)high=std::max(high,53.f);
    if(site==0&&x>-404.f&&x<133.f&&y>-593.f&&y<-333.f)high=std::max(high,163.f);
    if(y<-324.f){
        int pick=I(std::round((x+1143.f)/136.f));
        Point foot;
        if(Receiver(site,pick,foot)&&Length(foot.X-x,foot.Y-y)<17.681f*Aperture(site,pick)+6.31f)
            high=std::max(high,foot.Z+37.14f*Aperture(site,pick)+5.3f);
    }
    auto mark=Mark(site,Heron),second=Cache(site,Heron);
    if(Length(x-mark.X,y-mark.Y)<23.f)high=std::max(high,mark.Z-1.17f);
    if(Length(x-second.X,y-second.Y)<23.f)high=std::max(high,second.Z-26.f);
    const auto k=CoverAt(site,I(std::floor(x/Interval)),I(std::floor(y/Interval)));
    if(k.Type!=OpenField&&Length(x-k.X,y-k.Y)<12.f)
        high=std::max(high,Grade(site,k.X,k.Y)+(k.Type==Firs?16.f:k.Type==Birch?11.f:4.f)*k.Scale+4.f);
    return high;
}
bool Geo::Clear(I site,I vehicle,float x,float y,float z){
    if(std::abs(x)>Reach||std::abs(y)>Reach)return false;
    const auto pad=Centre(site);
    if(Length(x-pad.X,y-pad.Y)<pad.R+(vehicle==Badger?2.52f:5.28f)&&
        (vehicle!=Heron||z<Roof(site,x,y)))return false;
    if(vehicle==Petrel){
        if(y<Beach(site,x)+18.f)return false;
        if((x>-98.f&&x<-9.f&&y<119.f)||(x>123.f&&x<191.f&&y<107.f))return false;
        if(site==2&&y>91.f&&y<267.f)for(int i=0;i<4;++i)
            if(std::abs(x+660.f-i*162.f)<39.f)return false;
        auto m=Mark(site,Petrel),other=Cache(site,Petrel);
        for(I k=0;k<6;++k){
            const float a=21.f+67.f*k,b=102.f+(m.Y-102.f)*a/m.X;
            if(Length(x-a,std::abs(y-b)-(19.f+3.f*k))<5.13f)return false;
        }
        if(Length(x-m.X,y-m.Y)<7.4f||Length(x-other.X,y-other.Y)<8.2f)return false;
        return true;
    }
    if(y<-509.f){
        const I station=I(std::round((x+1143.f)/136.f));
        Point base;
        if(Receiver(site,station,base)&&Length(x-base.X,y-base.Y)<10.8f*Aperture(site,station)+2.7f&&
           (vehicle==Badger||z<Roof(site,x,y)))return false;
    }
    // pads, port, the grounded liner and radio antennae all have physical footprints
    const bool ground=vehicle==Badger;
    if(ground&&(y>Beach(site,x)-19.f||Grade(site,x,y)<1.32f))return false;
    if(ground){
        int a=I(std::floor(x/Interval)),b=I(std::floor(y/Interval));
        for(int i=a-1;i<=a+1;++i)for(int j=b-1;j<=b+1;++j){
            const auto plant=CoverAt(site,i,j);
            float radius=plant.Type==Rock?1.34f:plant.Type==Needles?2.33f:.41f;
            if(plant.Type!=OpenField&&Length(plant.X-x,plant.Y-y)<radius*plant.Scale+2.3f)return false;
        }
        const auto sample=Cache(site,0);
        if(Length(sample.X-x,sample.Y-y)<5.45f)return false;
        for(int i=0;i<5;++i)
            if(std::abs(x-(28+43*i))<2.95f&&std::abs(std::abs(y+218.f)-12.51f)<2.87f)return false;
        if(x>0&&x<28&&std::abs(std::abs(y+218.f)-20.24f)<4.64f)return false;
        if(y<-331&&Roof(site,x,y)>Grade(site,x,y)+69.f)return false;
    }
    if(x>-7.f&&x<137.f&&y>-193.f&&y<-108.f&&z<65.f)return false;
    if(x>33.f&&x<136.f&&y>-271.f&&y<-232.f&&z<50.f)return false;
    if(x>122.f&&x<193.f&&y>-63.f&&y<108.f&&z<56.f)return false;
    if(std::abs(x-77.f)<4.f&&std::abs(std::abs(y+218.f)-10.6f)<3.6f&&z<24.f)return false;
    if(Length(x-226.f,y+289.f)<22.f&&z<Grade(site,x,y)+62.f)return false;
    if((site==3||site==4)&&x>440.f&&x<718.f&&y>-573.f&&y<-408.f&&z<Grade(site,x,y)+52.f)return false;
    if(x<-25.f&&x>-268.f&&y>-198.f&&y<-47.f&&z<64.f)return false;
    if(x>-99.f&&x<-11.f&&y>-75.f&&y<115.f&&z<46.f)return false;
    if(site==0&&x>-396.f&&x<126.f&&y>-583.f&&y<-344.f&&z<157.f)return false;
    for(int k=0;k<Fleet;++k){
        const Point aim=Mark(site,k);
        if(k!=Petrel&&Length(x-aim.X,y-aim.Y)<(k==Heron?9.f:4.8f)&&z<aim.Z+(k==Heron?-8.f:18.f))return false;
    }
    return true;
}
Point Journey::Guide(float time)const{
    // Pitch and heading corrections through three patches of shearing wind.
    constexpr Point fix[5]={{0,0,0},{-.59f,.42f,0},{.56f,.62f,0},{.32f,-.43f,0},{0,0,0}};
    constexpr float cue[5]={3.f,10.5f,23.5f,37.5f,49.f};
    for(I i=1;i<5;++i){
        if(time<=cue[i]){
            const float v=Ramp((time-cue[i-1])/(cue[i]-cue[i-1]));
            return {Mix(fix[i-1].X,fix[i].X,v),Mix(fix[i-1].Y,fix[i].Y,v),0};
        }
    }
    return {};
}
Point Journey::Error()const{
    auto g=Guide(Seconds);
    return {g.X-Deviation,g.Y-Vertical,0};
}
float Journey::Height()const{
    // Metres. Coast under acceleration, clear the atmosphere, then re-enter.
    const float t=Seconds;
    // Keep several real seconds in each cloud crossing. Most of the time
    // compression belongs above the weather, not in the first few km.
    auto climb=[](float u){return Ramp(std::pow(Bound(u,0,1),2.38f));};
    const float up=climb((t-2.6f)/21.8f),down=climb((50.1f-t)/23.3f);
    const float slow=Ramp((t-.73f)/8.2f)*Ramp((52.92f-t)/11.2f);
    return (t<24.4f?up:down)*267600.f*(1.f+.055f*Vertical)+400.f*slow;
}
GroundTrack Journey::Track(double arcKm)const{
    // A single ground track for instruments, geodetic projection and the local
    // model. Distances on either side are measured from the surveyed berths, not
    // as a percentage of the (random) length of the orbit. Parameter t is the
    // simulation clock. Divide dS/dt by the indicated clock factor for m/s.
    const double metres=std::max(1.,arcKm*1000.);
    const double t=Seconds;
    struct Sample {double distance,slope;};
    auto shore=[](double elapsed,double a,double b)->Sample{
        const double u=std::max(0.,elapsed);
        const double cube=u*u*u;
        const double rise=b*cube*cube;
        return {u*(a*u+rise),2.*a*u+7.*rise};
    };
    auto departure=[&](double x){return shore(x-2.3,23.6,.002317);};
    auto arrival=[&](double x){return shore(51.64-x,12.97,.000617);};
    constexpr double first=13.74,last=37.73,span=last-first;
    const auto a=departure(first),b=arrival(last);
    // One short hop is possible for development sites at Morrow itself.
    // Limit both end tangents together, preserving monotonicity even there.
    const double m=std::min(1.,metres/(a.distance+b.distance+(a.slope+b.slope)*span/3.));
    double along,rate;
    if(t<first){
        const auto x=departure(t);along=m*x.distance;rate=m*x.slope;
    }else if(t>last){
        const auto x=arrival(t);along=metres-m*x.distance;rate=m*x.slope;
    }else{
        const double u=(t-first)/span,v=1.-u;
        const double extent=metres-m*(a.distance+b.distance);
        const double left=m*span*a.slope,right=m*span*b.slope;
        along=m*a.distance+extent*u*u*(3.-2.*u)+u*v*(left*v-right*u);
        rate=(6.*extent*u*v+left*v*(1.-3.*u)+right*u*(1.-3.*v))/span;
    }
    const double toGo=std::max(0.,metres-along);
    const double baseline=1.+19.41*Ramp((Seconds-1.73f)/13.8f)*Ramp((53.1f-Seconds)/15.06f);
    const double scale=std::sqrt(baseline*baseline+(rate/7410.)*(rate/7410.));
    // Limit the floating origin offset only above the altitude where local
    // terrain gives way to the globe. Shoreline geometry stays in real metres.
    double local=t<=28.?along:-toGo;
    if(std::abs(local)>8400.)
        local=std::copysign(8400.+1050.*std::tanh((std::abs(local)-8400.)/1050.),local);
    return {along/metres,toGo,std::max(0.,rate)/scale,scale,local};
}
void Journey::Advance(float dt,Control cmd,bool aided){
    const float t=Seconds;
    const Point g=Guide(t+.31f);
    if(std::abs(cmd.Turn)+std::abs(cmd.Gas)>.08f)Auto=0;
    const bool servo=Auto||t>41.f||t<3.f;
    const float gain=servo?1.55f:.46f;
    float a=servo?(g.X-Deviation)*gain:cmd.Turn*gain;
    float b=servo?(g.Y-Vertical)*gain:cmd.Gas*gain;
    if(!servo){
        a+=std::sin(t*.66f)*.049f;
        b+=std::sin(t*.41f)*.033f;
    }
    Drift=EaseValue(Drift,Bound(a,-.62f,.62f),2.9f,dt);
    Sink=EaseValue(Sink,Bound(b,-.62f,.62f),2.9f,dt);
    Deviation=Bound(Deviation+dt*Drift,-1.f,1.f);
    Vertical=Bound(Vertical+dt*Sink,-1.f,1.f);
    Roll=EaseValue(Roll,Drift*34.f,2.1f,dt);
    Engine=EaseValue(Engine,Bound(.87f-.63f*Lapse(t,16,23)+.52f*Lapse(t,38,43),0,1)
        *(1-Lapse(t,50.f,53.4f)),2.65f,dt);
    Seconds=Bound(t+dt,0.f,Duration);
    const I id=Next();
    if(id<3&&Seconds>=Gates[id]){
        const Point error=Error();
        Samples|=Bit(id);
        if(Length(error.X,error.Y)<(aided?.355f:.248f))Cleared|=Bit(id);
    }
}
bool Journey::Valid()const{
    return Seconds>=0&&Seconds<=Duration&&std::abs(Deviation)<=1&&std::abs(Vertical)<=1&&
        std::abs(Drift)<1&&std::abs(Sink)<1&&Engine>=0&&Engine<=1&&std::abs(Roll)<32.f&&
        (Auto==0||Auto==1)&&Cleared>=0&&(Cleared&~Samples)==0&&
        Samples==(Seconds>=Gates[2]?7:Seconds>=Gates[1]?3:Seconds>=Gates[0]?1:0);
}
void Rover::Reset(I site,I frame){
    *this={};Frame=frame;
    Point p=Geo::Dock(site,frame);
    X=p.X;Y=p.Y;Z=p.Z;Bearing=To(Geo::Mark(site,Frame));
    if(frame==Badger)Bearing=0;
}
bool Rover::Valid()const{
    return Frame>=0&&Frame<Fleet&&(Cruise==0||Cruise==1)&&Bump>=0&&Bump<=2
        &&std::abs(X)<=Geo::Reach&&std::abs(Y)<=Geo::Reach&&Z>=-2.5f&&Z<=650.f&&
        std::abs(Bearing)<3.15f&&std::abs(Speed)<60.f&&std::abs(TurnRate)<2.f&&
        std::abs(LiftRate)<41.f&&std::abs(Bank)<=38.f&&std::abs(Yoke)<=1.1f&&
        std::abs(Roll)<6.3f&&Run>=0&&Run<=1.e8f&&Age>=0&&Age<=1.e7f&&
        Contact>=0&&Contact<=1.001f&&Ping>=0&&Ping<=9.f&&Flush>=0&&Flush<=9.f;
}
void Rover::Advance(I site,float dt,Control cmd,Point aim,bool agile){
    const bool wheel=Frame==Badger,air=Frame==Heron;
    Age=std::fmod(Age+dt,3600.f);
    Ping=Bound(Ping-dt,0,9);Flush=Bound(Flush-dt,0,9);
    if(std::abs(cmd.Turn)+std::abs(cmd.Gas)+std::abs(cmd.Climb)>.06f||cmd.Stop)Cruise=0;
    const Point platform=Geo::Mark(site,Badger);
    const bool layBy=wheel&&Cruise&&aim.X==platform.X;
    if(layBy)aim.Y-=12.f;
    const float vmax=Limit(),gap=Distance(aim);
    float delta=To(aim);
    if(wheel&&Cruise){
        // When the sample lies beyond the repeater, go round its service
        // island. A straight pursuit target would drive through the mast.
        const Point mast=Geo::Mark(site,Badger);
        if(layBy&&X>=-4.f&&X<mast.X-97.f&&std::abs(Y+218.f)<34.f)
            delta=To({X+54.f,-218.f,0});
        if(aim.X>mast.X+40.f&&X<mast.X+7.f&&std::abs(Y-mast.Y)<30.f){
            const float side=Y>mast.Y+3.f?1.f:-1.f;
            delta=To({mast.X+12.f,mast.Y+side*16.f,0.f});
        }
    }
    bool forward=cmd.Gas>0;
    if(Cruise){
        const float remaining=gap-(layBy?1.4f:wheel?10.f:14.f);
        const float target=Bound(remaining*.69f,0,vmax*.94f);
        cmd.Gas=gap<(layBy?2.f:wheel?10.f:14.f)?0.f:std::abs(delta)>.80f?(wheel?.22f:.055f):target/vmax;
        cmd.Turn=Bound(delta*1.7f,-1,1);
        // A gentle climb on the way out keeps the nose clear of mountain spurs.
        float ground=Geo::Grade(site,X+std::cos(Bearing)*85.f,Y+std::sin(Bearing)*85.f);
        float desired=Mix(aim.Z,Bound(ground+94.f,106,419),Ramp((gap-18.f)/115.f));
        cmd.Climb=Bound((desired-Z)*.035f,-1.f,1.f);
        forward=cmd.Gas>0;
    }
    const float acceleration=wheel?8.3f:air?17.f:8.8f;
    const float braking=wheel?15.7f:air?24.f:12.7f;
    float demand=cmd.Gas*(forward?vmax:vmax*.37f);
    if(cmd.Stop)demand=0;
    float limit=(std::abs(demand)<std::abs(Speed)||demand*Speed<0.f)?braking:acceleration;
    if(!Cruise&&cmd.Gas==0.f&&!cmd.Stop)limit*=air?.69f:wheel?.28f:.38f;
    Speed+=Bound(demand-Speed,-limit*dt,limit*dt);
    const float climb=cmd.Climb*(agile?34.f:29.f);
    LiftRate=EaseValue(LiftRate,air?climb:0.f,4.15f,dt);
    Yoke=EaseValue(Yoke,Bound(cmd.Turn,-1,1),wheel?6.9f:3.9f,dt);
    // Bicycle model, vector jets and the differential ducted fan have different yaw dynamics.
    const float omega=wheel?Speed/4.16f*std::tan(.55f*Yoke)/(1.f+.0037f*Speed*Speed):
        air?Yoke*1.16f:Yoke*Bound(Speed*.089f,-.61f,1.01f);
    TurnRate=EaseValue(TurnRate,omega,wheel?7.2f:air?3.2f:1.96f,dt);
    Bearing=Wrap(Bearing+TurnRate*dt);
    Bank=EaseValue(Bank,Bound(TurnRate*Speed*(air?.51f:wheel?-.093f:-.27f),-31,31),3.93f,dt);
    if(air)Z=Bound(Z+LiftRate*dt,9.f,461.f);
    const float x=X+std::cos(Bearing)*Speed*dt,y=Y+std::sin(Bearing)*Speed*dt;
    const float ground=Geo::Grade(site,x,y);
    if(air){
        float floor=Geo::Roof(site,x,y);
        // Probe ahead. The aircraft climbs before reaching an obstacle rather
        // than teleporting its chassis vertically at a volume boundary.
        float vx=std::cos(Bearing)*Speed,vy=std::sin(Bearing)*Speed;
        float clearance=floor;
        if(std::abs(Speed)>2.f)for(int i=1;i<=8;++i){
            float lead=i*.336f;
            clearance=std::max(clearance,Geo::Roof(site,x+vx*lead,y+vy*lead)-16.f*lead);
        }
        if(Z<clearance){
            Z=std::min(clearance,Z+dt*38.f);
            LiftRate=std::max(LiftRate,0.f);
        }
        if(Z+.1f<floor){
            Speed=EaseValue(Speed,0.f,12.f,dt);
            Bump=1;return;
        }
        Z=std::max(Z,floor);
    }
    if(!Geo::Clear(site,Frame,x,y,Z)){
        Speed=0;Cruise=0;Bump=(std::abs(x)>Geo::Reach||std::abs(y)>Geo::Reach)?2:1;
    }else{
        if(std::abs(Speed)>.2f)Bump=0;
        Run=Bound(Run+std::abs(Speed)*dt,0,1.e8f);
        Roll=std::fmod(Roll+dt*(air?28.73f+12.4f*std::abs(Speed)/vmax+Bound(LiftRate*.315f,-6.f,9.f):Speed/.76f),Tau);
        X=x;Y=y;
        if(!air)Z=wheel?ground:Geo::Tide(site,x,y,Age);
    }
}
} // namespace M11
