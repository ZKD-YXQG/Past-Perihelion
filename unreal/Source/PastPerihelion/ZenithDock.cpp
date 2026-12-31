// SPDX-License-Identifier: MIT
#include "ZenithDock.h"
#include "MeridianStage.h"

using namespace M11Art;
using namespace M11Ferry;

void FMeridianStage::BuildRecoveryKit(){
    auto* wire=Q.Mat7(TEXT("Facet"),RGB(.165f,.146f,.097f));
    for(int i=0;i<4;++i){
        const Rot face(0,i%2?0.:180.,0);
        const FString plate=FString::Printf(TEXT("ZBridge%d"),i);
        Bridge[i]=Place(Liner,*plate,Pads[i],face);
        Prop[i]=Place(Liner,TEXT("Lifter"),Pads[i],face);
        Dogs[i]=Place(Liner,TEXT("ZDogs"),Pads[i],face);
        Tender[i]=Place(Liner,TEXT("Rescue"),{},Rot::ZeroRotator,V(.528));
    }
    M11Art::CoastBatch pick;
    Models.Stamp(pick,TEXT("ZBollards"));
    for(int i=0;i<8;++i){
        auto& leg=Landing[i];
        leg.Oleo=Place(Liner,TEXT("ZStrut"));
        leg.Barrel=Place(Liner,TEXT("ZPiston"));
        leg.Rod=Place(Liner,TEXT("ZRam"));
        leg.Jack=Place(Liner,TEXT("ZLink"));
        leg.Shoe=Place(Liner,TEXT("Foot"));
        const FString eye=FString::Printf(TEXT("ZCleat%d"),i);
        Eyes[i]=Models.Socket(*eye);
        Models.Stamp(pick,*eye,Eyes[i]);
        Hooks[i]=Place(Liner,TEXT("ZCatch"));
        Ropes[i]=Q.Solid(Liner,{},V(1),wire,false);
        Slings[i]=Q.Solid(Liner,{},V(1),wire,false);
    }
    Bollards=Q.Triangles(Liner,Paint);
    pick.Send(Bollards,true);
    for(int i=0;i<2;++i){
        Splice[i]=Place(Liner,i?TEXT("ZFeed1"):TEXT("ZFeed0"));
        Tugs[i]=Place(Liner,TEXT("Rescue"),{},Rot::ZeroRotator,V(1.747));
    }
}
void FMeridianStage::Legs(int pod,V centre,float spread,bool shore,bool visible){
    const FQuat mounting=Rot(0,pod%2?0.:180.,0).Quaternion();
    for(int k=0;k<2;++k){
        const int side=k?1:-1;
        auto& leg=Landing[pod*2+k];
        for(auto* part:{leg.Oleo,leg.Barrel,leg.Rod,leg.Jack,leg.Shoe})part->SetVisibility(visible);
        if(!visible)continue;
        const V surface=Footprint(pod,side);
        const double deck=M11Landscape::Contact(shore?0:-1,surface.X,surface.Y);
        const double height=Plane+Pads[pod].Z+JournalZ-deck-ToeZ;
        const double stopped=FMath::Sqrt(height*height+OutriggerSpan*OutriggerSpan);
        const V pivot=centre+mounting.RotateVector(V(side*Shoulder,2.5,JournalZ));
        // Avoid the plume throughout the sweep. Rotate outward about the
        // shoulder before extending the three nested sleeves. Reverse on stow.
        const double unfold=Blend(spread,.021f,.697f);
        const double extension=Blend(spread,.446f,1.f);
        const double cant=FMath::Lerp(Radians(79.86),FMath::Atan2(OutriggerSpan,height),unfold);
        const FQuat arm=mounting*FQuat(V::RightVector,-side*cant);
        const V axis=arm.RotateVector(-V::UpVector);
        const double length=FMath::Lerp(25.73,stopped,extension);
        const V boot=pivot+axis*length;
        leg.Oleo->SetRelativeLocationAndRotation(pivot*100.,arm);
        leg.Barrel->SetRelativeLocationAndRotation((pivot+axis*((length-16.41)*.501))*100.,arm);
        leg.Rod->SetRelativeLocationAndRotation((boot-axis*16.41)*100.,arm);
        // A parallelogram in the rocker keeps the sole close to the slipstream
        // in the stowed pose. It seats flat before the telescopic ram loads.
        const FQuat sole=FQuat::Slerp(arm,mounting,.704+.296*Blend(spread,.278f,.76f));
        leg.Shoe->SetRelativeLocationAndRotation(boot*100.,sole);
        const V a=centre+mounting.RotateVector(V(23.93*side,6.84,-1.124));
        const V b=pivot+arm.RotateVector(V(0,3.338,-9.16));
        leg.Jack->SetRelativeLocationAndRotation(a*100.,(b-a).Rotation());
        leg.Jack->SetRelativeScale3D(V((b-a).Size(),1,1));
        leg.Stroke=length;leg.Fold=Degrees(cant);
        const auto world=Liner->GetActorTransform().TransformPosition((boot-sole.RotateVector(V(0,0,ToeZ)))*100.)*.01;
        leg.Gap=world.Z-deck;
    }
}
void FMeridianStage::RigStep(bool landed,float t,float rise){
    const auto& n=Q.J.Planet;
    const bool launch=n.Stage==M11::Transfer;
    const bool hall=n.Stage==M11::Workshop;
    const float p=Q.FittingProgress();
    const int op=hall&&p<1?Q.FitSequence:-1;
    auto progress=[&](int seat){
        if(landed||launch)return 1.f;
        return n.Build<seat?0.f:op==seat?p:1.f;
    };
    auto cable=[](UStaticMeshComponent* part,V a,V b,double radius,bool visible){
        const double length=(b-a).Size();
        const bool use=visible&&length>.24;
        part->SetVisibility(use);
        if(!use)return;
        part->SetRelativeLocationAndRotation((a+b)*50.,(b-a).Rotation());
        part->SetRelativeScale3D(V(length,radius,radius));
    };
    const bool working=hall&&op>0;
    const bool tug=!landed&&(hall||(launch&&t<4.3f)||(n.Stage==M11::Hail&&n.Page>=2));
    const double arrive=n.Stage==M11::Hail?Blend(Q.SwitchAge,.01f,2.841f):1.;
    const double lower=(hall?(op==0?Blend(p,.0f,.314f):1.f):launch?1.f-Blend(t,.04f,.91f):0.f);
    const double leave=Blend(t,.96f,4.23f);
    for(int k=0;k<2;++k){
        const double s=k?1.:-1.;
        const double bob=.471*FMath::Sin(Time*1.181+k*2.114);
        const V anchor((k?116.:-115.)+s*(leave*382.+(1.-arrive)*181.),
            s*(leave*459.+(1.-arrive)*318.),124.51-26.*rise+bob+leave*529.+(1.-arrive)*317.);
        Tugs[k]->SetVisibility(tug);
        Tugs[k]->SetRelativeLocationAndRotation(anchor*100.,Rot(.42*FMath::Sin(Time*.781),0,0));
        for(int j=0;j<4;++j){
            const int index=k*4+j;
            const V top=anchor+V((j/2?1.:-1.)*2.669,(j%2?1.:-1.)*22.824,-10.271);
            const V target=Eyes[index];
            V hook=FMath::Lerp(top-V(0,0,4.941),target,lower);
            Hooks[index]->SetVisibility(tug);
            Hooks[index]->SetRelativeLocation(hook*100.);
            cable(Ropes[index],top,hook+V(0,0,3.266),.417,tug);
        }
    }
    const float plate=progress(1),pods=progress(2),circuit=progress(3);
    const float close=Blend(pods,.471f,.631f);
    const float deployed=launch?1.f-Blend(t,2.63f,5.73f)+Blend(t,46.4f,50.26f):
        landed?1.f:Blend(pods,.626f,.974f);
    const bool shore=landed||(launch&&t>28.f);
    const bool frames=landed||launch||n.Build>=2;
    const bool rails=landed||launch||n.Build>=1;
    const bool pipes=landed||launch||n.Build>=3;
    for(int i=0;i<4;++i){
        const double s=i%2?1.:-1.;
        const double delay=i==0?0.:i==1?.022:i==2?.051:.061;
        auto inbound=[&](float time,double maxTravel,float on,float lock){
            const float u=FMath::Max(0.f,time-float(delay));
            const double high=1.-Blend(u,.04f,on);
            const double across=1.-Blend(u,.02f,lock);
            const double linear=1.-Blend(u,on*.83f,lock);
            return V(0,s*(across*(maxTravel-13.)+linear*13.),high*138.);
        };
        const V platePos=Pads[i]+inbound(plate,127.,.349f,.646f);
        const V podPos=Pads[i]+inbound(pods,73.,.289f,.419f);
        const V pipeDrift=inbound(circuit,134.,.323f,.671f);
        Bridge[i]->SetVisibility(rails);
        Bridge[i]->SetRelativeLocation(platePos*100.);
        Dogs[i]->SetVisibility(rails);
        Dogs[i]->SetRelativeLocation((platePos+V(0,0,(1.-close)*2.758))*100.);
        Prop[i]->SetVisibility(frames);
        Prop[i]->SetRelativeLocation(podPos*100.);
        Legs(i,podPos,deployed,shore,frames);
        if(i<2){
            Splice[i]->SetVisibility(pipes);
            Splice[i]->SetRelativeLocation(pipeDrift*100.);
        }
        const V work=op==1?platePos+V(0,-26.*s,9.):op==2?podPos+V(0,0,15.25):
            V(i<2?-149.:28.,53.*s,28.31)+inbound(circuit,134.,.323f,.671f);
        const double clear=Blend(p,op==2?.597f:.756f,.992f);
        const double hookOff=1.-Blend(p,op==2?.484f:.684f,op==2?.626f:.792f);
        const V tender=work+V(0,s*(5.19+clear*239.),39.418+clear*241.);
        Tender[i]->SetVisibility(working);
        Tender[i]->SetRelativeLocation(tender*100.);
        for(int j=0;j<2;++j){
            const double dir=j?1.:-1.;
            const V web=tender+V(dir*1.117,0,-3.161);
            const V tool=work+V(op==2?dir*8.693:op==1?dir*12.8:dir*4.67,op==2?s*8.69:0.,0.);
            cable(Slings[i*2+j],web,FMath::Lerp(web,tool,hookOff),.294,working);
        }
    }
}
void FMeridianStage::WorkshopView(float dt,const V& ship){
    const auto& n=Q.J.Planet;
    const bool hall=n.Stage==M11::Workshop;
    const float p=Q.FittingProgress();
    const int step=Q.Fitting()?Q.FitSequence:-1;
    const double phase=FMath::Sin(Q.PlanetAge*.104);
    V relative(302.+52.*phase,-593.,155.+33.*phase),target(0,0,22.);
    double fov=61.;
    if(hall){
        if(step==0){
            relative=V(258.-351.*p,-577.+162.*p,143.-116.*p);
            target=V(-27,0,31.);
        }else if(step==1||step==2){
            // The aerial operator is offset from the actual fitting so the
            // carried parts never approach the lens through its near plane.
            relative=V(-291.+56.*p,-291.+51.*p,76.-73.*p);
            target=V(-116,-86.-56.*(1.-Blend(p,0,.49f)),3.+45.*(1.-Blend(p,0,.51f)));
            if(step==2){relative+=V(56,0,-29);target.Z-=17.41;}
            fov=49.;
        }else if(step==3){
            relative=V(-244.+234.*p,-346.,94.-23.*p);
            target=V(-56,-64.,13.);
            fov=51.;
        }else if(n.Build<3){
            relative=V(-221.+59.*phase,-438.,79.+11.*phase);
            target=V(-66,-22.,9.);fov=51.;
        }else{
            relative=V(-496.,-497.+56.*phase,155.);target=V(0,0,28.);
        }
    }
    const V offset=V(relative.Y,-relative.X,0).GetSafeNormal();
    target+=offset*((relative-target).Size()*.187);
    if(Last!=n.Stage||ServiceEye.IsNearlyZero()){
        ServiceEye=relative;ServiceAim=target;ServiceFov=fov;
    }else{
        const double blend=1.-FMath::Exp(-dt*4.731);
        ServiceEye=FMath::Lerp(ServiceEye,relative,blend);
        ServiceAim=FMath::Lerp(ServiceAim,target,blend);
        ServiceFov=FMath::Lerp(ServiceFov,fov,blend);
    }
    View(ship+ServiceEye,ship+ServiceAim,ServiceFov);
}
