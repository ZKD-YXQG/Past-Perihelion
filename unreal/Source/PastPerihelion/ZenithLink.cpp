// SPDX-License-Identifier: MIT
#include "MeridianStage.h"

using namespace M11Art;
void FMeridianStage::ClockLink(const FTransform& xform,float dt){
    const auto& n=Q.J.Planet;
    const bool timecode=n.Stage==M11::Uplink;
    const bool archive=!timecode&&(n.Car.Contact>0?n.Task()==M11::ReturnVisit:Q.ScanKey==M11::ReturnVisit);
    const float request=timecode?1.f:n.Car.Contact>0?Blend(n.Car.Contact,0,.52f):Blend(n.Car.Flush,2.13f,3.49f);
    OpticalLink=request>=OpticalLink?request:FMath::Max(request,OpticalLink-2.93f*dt);
    const float pct=FMath::Clamp(OpticalLink,0.f,1.f);
    Reference->SetVisibility(n.Site==0);
    IndexArm->SetVisibility(n.Site==0);
    IndexArm->SetRelativeRotation(Rot(0,-Time*18.-117.*pct,0));
    const bool use=pct>.012f;
    FibreTip->SetVisibility(use);
    for(auto* wire:ServiceCable)wire->SetVisibility(use);
    if(!use)return;
    // On a cancelled hold keep the last real address through retraction.
    // Anchor the rotating ferrule rather than stringing the fibre into a wall.
    const V feed(-.73,0,5.111);
    if(request>0||LinkPoint.IsNearlyZero()){
        const V terminal=Pos(archive?M11::Geo::Cache(n.Site,0):M11::Geo::Mark(n.Site,0));
        const V lead=xform.TransformPosition(feed*100.)*.01;
        const V radial=V(lead.X-terminal.X,lead.Y-terminal.Y,0).GetSafeNormal();
        LinkPoint=terminal+radial*(archive?2.0:3.085)+V(0,0,archive?2.37:5.746);
    }
    const V target=xform.InverseTransformPosition(LinkPoint*100.)*.01;
    const V axis=V(target.X-feed.X,target.Y-feed.Y,0.).GetSafeNormal();
    const double span=FMath::Max(1.,(target-feed).Size());
    const double droop=FMath::Clamp(.078*span-.274,.0,1.08);
    auto path=[&](double u){
        const V up=feed+V(0,0,1.21);
        const V insert=target-axis*FMath::Min(span*.31,2.1);
        // The last span runs horizontally into a moving slip ring.
        const double v=1.-u;
        return (feed*v+up*(3.*u))*(v*v)+(target*u+insert*(3.*v))*(u*u)
            -V(0,0,16.*droop*u*u*v*v);
    };
    for(int i=0;i<18;++i){
        const V a=path(pct*i/18.),b=path(pct*(i+1)/18.);
        auto* wire=ServiceCable[i];
        wire->SetRelativeLocationAndRotation(a*100.,(b-a).Rotation());
        wire->SetRelativeScale3D(V((b-a).Size()+.0037,1,1));
    }
    FibreTip->SetRelativeLocationAndRotation(path(pct)*100.,(path(pct)-path(FMath::Max(0.f,pct-.017f))).Rotation());
    FibreTip->SetRelativeScale3D(V(Blend(pct,.008f,.128f)));
}
