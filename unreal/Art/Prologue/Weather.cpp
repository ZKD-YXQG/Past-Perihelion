// SPDX-License-Identifier: MIT
// Static ice-water cloud banks and the advection domain behind the torn
// propellant line. Noise is sampled once per voxel, never per render ray.
#include "Flow.cpp"
EXPORT void clouds8(float* out){
    const Vec centre[]={{-2961,1141,755},{-1984,854,517},{-2202,-519,632},{-1424,541,484}};
    const Vec width[]={{1812,2461,317},{1987,1938,272},{1121,1861,231},{941,1618,337}};
    #pragma omp parallel for num_threads(threads)
    for(int i=0;i<nx;++i)for(int j=0;j<ny;++j)for(int k=0;k<nz;++k){
        Vec p=base+Vec{float(i),float(j),float(k)}*dx;
        float& h=out[index3(i,j,k)];
        float depth=0.f;
        for(int m=0;m<4;++m){
            Vec u=p-centre[m];
            float shell=sqrt(sq(u.x/width[m].x)+sq(u.y/width[m].y)+sq(u.z/width[m].z));
            depth=max(depth,1.f-shell);
        }
        if(depth<.03f){h=0.f;continue;}
        float cl=0;
        Vec w={p.x*.00184f,p.y*.00241f,p.z*.00913f};
        float strength=.324f;
        for(int q=0;q<5;++q){
            cl+=strength*noise(w);strength*=.581f;
            w=w*2.114f+Vec{.13f,.038f,.711f};
        }
        float d=curve(depth+.82f*cl,.24f,.86f)*curve(depth,.06f,.31f);
        h=d>.011f?d:0;
    }
}
EXPORT void plume8(float t,float* mass,float* glow){
    // The gas is cooling as the nozzle pressure drops. Cooling changes
    // optical depth separately from the visible combustion front.
    float demand=curve(t,2.7f,8.961f)*(1.f-.994f*curve(t,14.1f,20.6f));
    float phase=t*(4.22f-.089f*t);
    #pragma omp parallel for num_threads(threads)
    for(int i=0;i<nx;++i)for(int j=0;j<ny;++j)for(int k=0;k<nz;++k){
        int ix=index3(i,j,k);
        Vec p=base+Vec{float(i),float(j),float(k)}*dx;
        float d=-p.x;
        mass[ix]=glow[ix]=0.f;
        if(d<0.f || d>477.f || demand<.001f)continue;
        float w=3.36f+std::pow(d*.00219f,.69f)*41.f;
        if(abs(p.y)>1.651f*w || abs(p.z)>1.651f*w)continue;
        float u=phase-d*.012f;
        float a=noise(u*.91f,p.y*.0543f,p.z*.0571f);
        float b=noise(u*2.41f,p.y*.117f+a,p.z*.139f-a);
        float c=noise(u*5.31f,p.y*.313f+b,p.z*.281f+b);
        float q=clamp1(.496f+.384f*a+.259f*b+.128f*c);
        float y=p.y+w*(.243f*std::sin(u)+.14f*a);
        float z=p.z-w*(.231f*std::sin(1.634f*u)+.101f*b);
        float r=sqrt(y*y+z*z)/w;
        float falloff=(1.f-curve(d,183.f,469.f))*curve(d,0.f,9.f);
        float g=demand*curve(.379f+q-r*.694f,.114f,.717f);
        float rho=falloff*g;
        if(rho>.008f)mass[ix]=rho;
        float flame=g*falloff*curve(d,0.f,7.f)*(1.f-curve(d,38.f,152.f))*curve(q-r*.16f,.247f,.796f);
        if(flame>.008f)glow[ix]=flame;
    }
}
