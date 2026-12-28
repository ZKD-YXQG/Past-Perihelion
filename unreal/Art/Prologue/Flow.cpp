// SPDX-License-Identifier: MIT
// Kepler feature, local effects cache baker. Coordinates and time are metres
// and seconds. These are art-directed screen-space times, not CFD reference data.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>
#include <omp.h>
#if defined(_WIN32)
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C"
#endif
using std::max;
using std::min;
using std::sqrt;
using std::abs;
using std::exp;
static float clamp1(float q){return min(1.f,max(0.f,q));}
static float curve(float x,float a,float b){float f=clamp1((x-a)/(b-a));return f*f*(3.f-2.f*f);}
static float mix(float a,float b,float f){return a+(b-a)*f;}
static float sq(float a){return a*a;}
static float bell(float x){float p=max(0.f,1.f-.176f*x*x);return p*p*p*p*p*p;}
struct Vec{
    float x,y,z;
    Vec operator+(Vec v)const{return {x+v.x,y+v.y,z+v.z};}
    Vec operator-(Vec v)const{return {x-v.x,y-v.y,z-v.z};}
    Vec operator*(float w)const{return {x*w,y*w,z*w};}
};
static uint32_t seed=20731;
static float uniform(){
    seed=seed*1664525u+1013904223u;
    return float(seed>>8)*(1.f/16777216.f);
}
static float symmetric(){return 2.f*uniform()-1.f;}
static float gaussian(){return uniform()+uniform()+uniform()+uniform()-2.f;}
static float volumeNoise[64*64*64];
static float noise(float x,float y,float z){
    int i=int(std::floor(x)),j=int(std::floor(y)),k=int(std::floor(z));
    float u=x-i,v=y-j,w=z-k;
    u=u*u*(3-2*u);v=v*v*(3-2*v);w=w*w*(3-2*w);
    int i0=(i&63)*4096,j0=(j&63)*64,k0=k&63;
    int i1=((i+1)&63)*4096,j1=((j+1)&63)*64,k1=(k+1)&63;
    auto pair=[&](int base){return mix(volumeNoise[base+k0],volumeNoise[base+k1],w);};
    return mix(mix(pair(i0+j0),pair(i0+j1),v),mix(pair(i1+j0),pair(i1+j1),v),u);
}
static float noise(Vec p){return noise(p.x,p.y,p.z);}
static int nx,ny,nz,threads;
static float dx;
static Vec base;
static int index3(int x,int y,int z){return (x*ny+y)*nz+z;}
EXPORT void init(int x,int y,int z,float step,float a,float b,float c,int cores){
    nx=x;ny=y;nz=z;dx=step;base={a,b,c};threads=max(1,min(12,cores));
    seed=31837;
    for(float& f:volumeNoise)f=symmetric();
    seed=68139;
}

// Local stagnation zone plus a swept, detached shock. Advect a source
// field through a non-uniform plume. Time never changes the random seed.
EXPORT void interface8(float t,float *density){
    float pulse=curve(t,-.22f,3.21f)*(1-curve(t,6.04f,10.94f));
    if(pulse<.0002f){std::fill(density,density+nx*ny*nz,0.f);return;}
    float drift=t*(335.f-8.98f*t);
    #pragma omp parallel for num_threads(threads) schedule(dynamic,6)
    for(int i=0;i<nx;++i){
        float x=base.x+dx*i;
        float d=267.6f-x;
        float tail=curve(d,26.f,390.f);
        float tip=1.f-curve(d,7.f,156.f);
        float r0=55.4f*sqrt(1.f-exp(-max(d,0.f)*.0162f))+.115f*max(d,0.f);
        float axis=-7.144f+d*.068f;
        float wx=2.33f+.091f*d;
        float warp=curve(d,18.f,180.f);
        float late=curve(t,7.1f,10.4f);
        float husk=(1.f-curve(d,386.f,623.f))*curve(d,-1.14f,1.01f);
        float pressure=(.656f+.407f*tip)*(1.f-.391f*tail);
        for(int j=0;j<ny;++j){
            float y=base.y+dx*j;
            for(int k=0;k<nz;++k){
                float z=base.z+dx*k-axis;
                float& sample=density[index3(i,j,k)];
                float az=(z+(z<0?1.5f:0.f))*1.123f;
                float r=sqrt(y*y+az*az);
                float sd=r-r0;
                if(d<-.91f || husk<.01f || sd>6+wx*1.54f || sd< -9-wx*1.43f){sample=0;continue;}
                // Shared low-frequency coherent structures. Smaller modes
                // convect at two speeds to stretch the lee vortices.
                float rec=1.f/(r+.02f);
                float wind=clamp1(.52f-.491f*az*rec);
                float roll=warp*(4.4f+9.7f*tail);
                float p=noise(.009f*(x+drift),.043f*y+.34f*t,.052f*z-.57f*t);
                float h=noise(.019f*(x+1.117f*drift)-11.6f,.106f*y+p+.029f*sd,.107f*z-p*.941f);
                float g=noise(.047f*(x+drift*1.06f),.235f*y+.856f*p,.208f*z+.622f*h);
                // Skin shear stretches the fine modes downrange.
                float u=noise(.0198f*(x+drift*1.07f),.312f*y+.931f*h,.344f*z+.32f*p);
                float amplitude=.66f*p+.33f*h+.194f*g+.153f*u;
                float ripples=roll*amplitude;
                float front=sd-ripples;
                float lip=bell(front/(1.97f+d*.0176f));
                float core=bell((front+1.61f+wx*.338f)/(1.16f+wx*.483f));
                float scattered=bell((front-2.03f-.232f*wx)/(.367f*wx+1.64f));
                float streak=sq(clamp1(.47f+amplitude*.804f));
                // A hot solid leading edge dissolves downstream into
                // intermittent ribbons of separated, radiating vapour.
                float heat=lip*(.527f*tip+.062f+streak*(.285f+.56f*tip));
                heat+=core*(.124f*tip+streak*(.806f+.751f*tail));
                heat+=scattered*streak*(.544f-.39f*tip);
                heat*=pressure*(.384f+.752f*wind)*pulse*husk;
                // Detach two turbulent wakes at the upper and lower chines.
                float sidejet=curve(d,62.f,135.f)*(1.f-curve(d,271.f,577.f));
                if(sidejet>.001f){
                    float sy=(abs(y)-42.f-.035f*(d-124.f))+p*(2.41f+roll*.556f);
                    float sz=(abs(z+.011f*d)-19.73f-.041f*d)+h*6.3f;
                    float filament=bell(sqrt(sy*sy+sz*sz)/(4.1f+.024f*d));
                    heat+=filament*(.106f+.766f*streak)*sidejet*pulse;
                }
                float clumps=curve(.5f+.3f*p+.412f*h+.402f*g+.368f*u,.256f,.897f);
                float fissures=mix(.38f+1.219f*clumps,1.f,.921f*tip);
                heat*=fissures*(1.f-late*.33f)*(.886f+.254f*h+.113f*g+.172f*u);
                // Compressible sheets roll downstream from the actual lip
                // and feed the long lower wake. No time-dependent random IDs.
                float jet=sq(clamp1(.521f+.41f*h+.57f*u+.33f*g))*wind;
                float skin=bell((sd+4.37f+wx*.803f-ripples*.641f)/(2.871f+.238f*wx));
                heat+=.661f*skin*jet*curve(d,18.f,111.f)*pulse*husk;
                sample=heat>.012f?heat:0.f;
            }
        }
    }
}

struct Particle{
    Vec p,v;
    float life,ttl,rho,silt,drag;
};
static std::vector<Particle> particles;
static std::vector<float> terrain,scratch;
static int last_frame;
static float bed(float x,float y){
    x=max(.0f,min((x-base.x)/dx,nx-1.001f));y=max(.0f,min((y-base.y)/dx,ny-1.001f));
    int i=int(x),j=int(y),s=i*ny+j;
    return mix(mix(terrain[s],terrain[s+ny],x-i),mix(terrain[s+1],terrain[s+ny+1],x-i),y-j);
}
EXPORT void shelf8(const float *data){
    particles.clear();particles.reserve(760000);
    scratch.resize(nx*ny*nz);
    terrain.assign(data,data+nx*ny);
    last_frame=0;
}
static void scatter(float* arr,Vec p,float value){
    p=(p-base)*(1.f/dx);
    if(p.x<0 || p.y<0 || p.z<0 || p.x>=nx-1 || p.y>=ny-1 || p.z>=nz-1)return;
    int i=int(p.x),j=int(p.y),k=int(p.z);
    for(int a=0;a<2;++a){
        float facet=value*(a?p.x-i:1.f-p.x+i);
        for(int b=0;b<2;++b){
            float w=facet*(b?p.y-j:1.f-p.y+j);
            int n=index3(i+a,j+b,k);
            arr[n]+=w*(1.f-p.z+k);
            arr[n+1]+=w*(p.z-k);
        }
    }
}
static void blur(float *d){
    // C2-like low-pass on mass, not opacity. It does not depend on camera
    // position. A bounded two-cell support keeps the VDB sequence sparse.
    int count=nx*ny*nz;
    float *a=d,*b=scratch.data();
    for(int pass=0;pass<3;++pass){
        int stride=pass==0?ny*nz:pass==1?nz:1;
        #pragma omp parallel for num_threads(threads)
        for(int i=0;i<nx;++i)for(int j=0;j<ny;++j){
            int off=index3(i,j,0);
            bool good=i>=2 && i<nx-2 && j>=2 && j<ny-2;
            if(!good){std::fill(b+off,b+off+nz,0.f);continue;}
            b[off]=b[off+1]=b[off+nz-1]=b[off+nz-2]=0;
            for(int k=off+2;k<off+nz-2;++k)b[k]=a[k]*.38f+.244f*(a[k+stride]+a[k-stride])+.066f*(a[k+2*stride]+a[k-2*stride]);
        }
        std::swap(a,b);
    }
    #pragma omp parallel for num_threads(threads)
    for(int i=0;i<count;++i)d[i]=a[i]>.003f?a[i]:0.f;
}
// Articulated weathering front. Solids are drawn as independently deforming
// prisms in IceBreak.py. This is the pressure-driven airborne fraction.
static void inject(float t,Vec port,Vec keel,float speed,float depth){
    if(t<=0.f || t>=5.48f)return;
    float jet=clamp1(speed/88.69f);
    float pressure=(.21f+.79f*jet)*curve(t,0.f,.061f)*(1-curve(t,4.43f,5.48f));
    int n=int((3491.f+2261.f*bell((t-.613f)*1.23f))*pressure);
    // Discrete pressure ridges fail in bursts, with lower-energy fines
    // entrained BETWEEN the tongues of rapidly expanding surface frost.
    int pulse=int(t*7.1f);
    float ridge=t*7.1f-pulse;
    for(int j=0;j<n;++j){
        float family=uniform();
        float leverage=uniform();
        bool spray=family>.48f;
        bool central=family<.195f;
        bool grind=!spray && !central;
        float side=central && uniform()<.677f?1.f:-1.f;
        Vec p=central?keel:port;
        float scraping=grind?min(315.f,78.f*t)*leverage:0.f;
        int lane=j%9;
        float phase0=lane*3.883222f+pulse*2.399963f;
        bool finger=family>.514f && ridge<.837f;
        float x=p.x+gaussian()*(finger?1.679f:4.f+min(9.f,depth*.28f))-scraping;
        if(finger)x+=11.06f*std::sin(phase0*.83f);
        float y=p.y+gaussian()*(finger?1.421f:3.2f+min(8.4f,depth*.142f));
        if(finger)y-=3.f+6.73f*std::cos(phase0);
        if(grind)y=max(-7.4f,y+(scraping*.09f-7.29f)*uniform());
        float h=bed(x,y);
        float opening=curve(t,0.f,.416f);
        float z=h+uniform()*(1.35f+opening*4.53f);
        float phase=std::floor((t+.05f)/.21f);
        float wash=.68f+.312f*std::sin(t*9.12f+phase*.41f);
        float grit=(!spray && !central)?uniform()*.97f:.01f+sq(uniform())*.29f;
        float mag=(.274f+.894f*jet)*(.71f+.51f*uniform());
        float jetup=wash*(spray?39.f:central?47.f:27.f);
        float vx=(central?58.f:spray?26.f:-4.6f)+21.f*gaussian();
        float vy=side*((spray?59.f:central?21.f:33.f)+gaussian()*27.f);
        float vz=5.f+(spray?jetup:jetup*1.46f)*leverage+gaussian()*16.3f;
        if(finger){
            float bulge=.474f+.74f*bell((ridge-.4f)*2.47f);
            vx=(44.f*std::sin(phase0)+16.f*gaussian()+25.f)*bulge;
            vy=-(37.f+32.f*std::cos(phase0*1.337f)+8.31f*gaussian())*bulge;
            vz=(44.f+31.f*std::sin(phase0*.645f)+11.81f*gaussian())*bulge;
        }else if(spray){
            vy*=1.37f;vz*=.496f;
        }
        // Secondary ground-hugging plume from compression of the ice layer.
        if(j%13==0){
            x=port.x+gaussian()*19.f;
            y=port.y-6.7f+7.f*symmetric();
            z=bed(x,y)+1.58f*uniform();
            vx=23.12f+16.f*gaussian();vy=-95.f-58.f*uniform();vz=4.8f+3.1f*gaussian();
        }
        float ttl=2.79f+3.8f*uniform()+.946f*wash;
        float rho=(.133f+.31f*uniform())*(finger?2.763f:spray?.562f:1.075f);
        if(j%13==0)rho*=2.71f;
        float drag=.217f+.32f*uniform()+grit*.22f;
        particles.push_back({{x,y,z},Vec{vx,vy,max(vz,4.f)}*mag,0,ttl,rho,grit,drag});
    }
}
EXPORT int advance8(int frame,float t,float *density,float *silt,const float *src){
    if(frame!=last_frame+1)return -1;
    last_frame=frame;
    int count=nx*ny*nz;
    std::fill(density,density+count,0.f);std::fill(silt,silt+count,0.f);
    if(t<=0)return 0;
    inject(t,{src[0],src[1],src[2]},{src[3],src[4],src[5]},src[6],src[7]);
    int n=int(particles.size());
    #pragma omp parallel for num_threads(threads)
    for(int j=0;j<n;++j){
        auto &p=particles[j];
        float dt=1.f/60.f;
        if(p.life>=p.ttl)continue;
        Vec u=p.p;
        float dz=max(0.f,u.z-bed(u.x,u.y));
        Vec w=u*.026f;
        w=w+Vec{.233f*t,.161f*t,-.287f*t};
        // Curl of a convected vector potential. The large vortices roll
        // over a layer of much smaller eddies. Never randomise per frame.
        Vec ax={.295f,0,0},ay={0,.295f,0},az={0,0,.295f};
        Vec g={noise(w+ax)-noise(w-ax),noise(w+ay)-noise(w-ay),noise(w+az)-noise(w-az)};
        // A = (.52, -.72, .67) N, so curl(A) = grad N cross (.52, -.72, .67).
        Vec e={.67f*g.y+.72f*g.z,.52f*g.z-.67f*g.x,-.72f*g.x-.52f*g.y};
        Vec f=Vec{noise(w*3.1f),noise(w*3.1f+Vec{12.41f,14.76f,0}),noise(w*3.1f+Vec{0,39.7f,0})};
        Vec wind=Vec{-14.1f,5.92f,2.72f}+e*22.31f+f*8.9f;
        float roll=bell((dz-21.f)/20.f)*bell((u.y+38.f)/36.f);
        wind.z+=roll*(12.f+4.7f*e.z);
        wind.y+=roll*(dz-13.f)*.87f;
        p.v=p.v+(wind-p.v)*(p.drag*dt);
        p.v.z+=dt*((4.74f+3.81f*e.z)*(1.f-curve(p.life,.13f,1.57f))-3.46f-3.71f*p.silt);
        p.p=p.p+p.v*dt;
        float z0=bed(p.p.x,p.p.y);
        if(p.p.z<z0){p.p.z=z0+.182f;p.v.z=abs(p.v.z)*.124f;p.rho*=.971f;}
        p.life+=dt;
    }
    // Deposition is serial and stable in emission order, even when changing
    // the OpenMP worker count or resuming a partial sequence.
    for(auto& p:particles){
        if(p.life>=p.ttl)continue;
        float q=p.rho*(1.f-curve(p.life/p.ttl,.41f,1.f));
        scatter(density,p.p,q);
        scatter(silt,p.p,q*p.silt);
    }
    blur(density);blur(silt);
    #pragma omp parallel for num_threads(threads)
    for(int j=0;j<count;++j){
        if(density[j]<=.003f){density[j]=silt[j]=0;continue;}
        silt[j]=min(1.f,silt[j]/density[j]);
        // Resolve the smaller frost curls after the trajectory integration.
        int i=j/(ny*nz),iy=(j/nz)%ny,iz=j%nz;
        Vec v={.118f*i+.432f*t,.113f*iy-.236f*t,.108f*iz-.51f*t};
        float a=noise(v),b=noise(v*2.117f+Vec{.23f*t,.41f*t,0});
        float c=noise(v*3.91f+Vec{0,0,.871f*t});
        density[j]=min(2.23f,density[j])*(.046f+1.164f*curve(.986f*a+.72f*b+.493f*c,-.53f,.627f));
        if(density[j]<.005f)silt[j]=density[j]=0.f;
    }
    return n;
}
