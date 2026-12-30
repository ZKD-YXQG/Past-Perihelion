// SPDX-License-Identifier: MIT
#include "MeridianStage.h"

using namespace M11Art;

void FMeridianStage::Occupy(int craft){
    Retire(Platform);
    Platform=Q.Group();Vehicle=craft;
    const TCHAR* bodies[]={TEXT("Badger"),TEXT("Heron"),TEXT("Petrel")};
    Frame=Place(Platform,bodies[craft]);Scope=nullptr;
    LastSpeed=BrakeLight=OpticalLink=ApproachTilt=0;
    LinkPoint=V::ZeroVector;
    if(craft==M11::Badger){
        for(int j=0;j<12;++j)Arms[j]=Place(Platform,TEXT("ZArm"));
        Scope=Place(Platform,TEXT("BadgerEye"),Models.Socket(TEXT("BadgerEye")));
        Reference=Place(Platform,TEXT("ZChrono"),V(-2.671,0,3.799));
        IndexArm=Place(Platform,TEXT("ZIndex"),V(-2.671,0,3.799));
        FibreTip=Place(Platform,TEXT("ZProbe"));
        for(auto*& lead:ServiceCable)lead=Place(Platform,TEXT("ZLine"));
        for(int i=0;i<6;++i)Wheel[i]=Place(Platform,i%2?TEXT("Wheel1"):TEXT("Wheel0"));
    }else if(craft==M11::Heron){
        for(int k=0;k<2;++k){
            const TCHAR* nacelle=k?TEXT("Duct1"):TEXT("Duct0");
            Duct[k]=Place(Platform,nacelle,Models.Socket(nacelle));
            Fan[k]=Place(Platform,k?TEXT("Fan1"):TEXT("Fan0"),Models.Socket(nacelle));
            const TCHAR* tab=k?TEXT("ZElevon1"):TEXT("ZElevon0");
            Elevon[k]=Place(Platform,tab,Models.Socket(tab));
            BoostDuct[k].Install(Q,Platform,V(-5.186,k?.357:-.357,1.797),V(-1,0,0),.32,1);
        }
    }else{
        Scope=Place(Platform,TEXT("Scanner"),Models.Socket(TEXT("Scanner")));
        for(int k=0;k<2;++k){
            FVector axis=Models.Socket(TEXT("ZWaterjet"))+V(0,k?1.571:-1.571,0);
            JetGate[k]=Place(Platform,TEXT("ZWaterjet"),axis);
            Screw[k]=Place(Platform,TEXT("ZScrew"),axis);
        }
    }
    Stream=Q.Triangles(Platform,Ring);
    Spray=Q.Triangles(Platform,Powder);
    Pulse=Q.Triangles(Platform,Signal);
    SignalAge=0;
}
void FMeridianStage::VehicleScene(float dt){
    auto& n=Q.J.Planet;
    const auto& c=n.Car;
    const int id=Region;
    const bool brake=Q.DriveKeys.Stop||FMath::Abs(LastSpeed)-FMath::Abs(c.Speed)>dt*3.77f;
    if(dt>0)LastSpeed=c.Speed;
    BrakeLight=FMath::FInterpTo(BrakeLight,brake?1.f:0.f,dt,brake?19.f:6.9f);
    Paint->SetVectorParameterValue(TEXT("Control"),RGB(FMath::Abs(c.Speed)/c.Limit(),BrakeLight,
        FMath::Max(Blend(c.Ping,0,1.8f),Blend(c.Contact,0,.811f))));
    const float yaw=c.Bearing;
    const V ahead(FMath::Cos(yaw),FMath::Sin(yaw),0);
    const V across(-ahead.Y,ahead.X,0);
    const float speed=FMath::Abs(c.Speed)/c.Limit();
    V pos(c.X,c.Y,c.Z);
    Rot pose(0,Degrees(yaw),c.Bank);
    if(c.Frame==M11::Badger){
        auto bed=[&](double x,double y){const V a=pos+ahead*x+across*y;return M11::Geo::Grade(id,float(a.X),float(a.Y));};
        const double front=(bed(2.943,-1.993)+bed(2.943,1.993))*.5;
        const double rear=(bed(-2.94,-2.025)+bed(-2.94,2.025))*.5;
        const double port=(bed(2.943,-1.993)+bed(-2.94,-2.025))*.5;
        const double starboard=(bed(2.943,1.993)+bed(-2.94,2.025))*.5;
        pose.Pitch=Degrees(FMath::Atan2(front-rear,5.883))+.28*speed*FMath::Cos(c.Run*.92);
        pose.Roll+=Degrees(FMath::Atan2(port-starboard,4.01));
        pos.Z=.32*c.Z+.34*(front+rear)+.027*speed*FMath::Cos(c.Run*1.572);
        Scope->SetRelativeRotation(Rot(0,29.5*FMath::Sin(Time*.53)+153.*Blend(c.Ping,0,2.86f),0));
        const float x[]={2.943f,-.723f,-2.929f};
        for(int j=0;j<6;++j){
            double y=(j%2?1.:-1.)*(j<2?1.993:j<4?2.021:2.015);
            V axle(x[j/2],y,.76);
            const double body=(pos+pose.RotateVector(axle)).Z;
            axle.Z+=FMath::Clamp(bed(axle.X,axle.Y)+.76-body,-.26,.161);
            // The inner wheel describes a smaller circle. Position the
            // two loaded arms at the real hub after suspension travel.
            const double turn=FMath::Tan(.528*double(c.Yoke));
            const double steer=j<2?Degrees(FMath::Atan2(5.83*turn,5.83-y*turn)):j<4?0:-4.2*c.Yoke;
            const FQuat yawHub=Rot(0,steer,0).Quaternion();
            Wheel[j]->SetRelativeLocationAndRotation(axle*100.,Rot(-Degrees(c.Roll),steer,0));
            const int out=j%2?1:-1;
            for(int k=0;k<2;++k){
                const int side=k?1:-1;
                const V clevis(axle.X+.44*side,out*1.099,1.244);
                const V hub=axle+yawHub.RotateVector(V(.218*side,-out*.351,0));
                auto* arm=Arms[j*2+k];
                arm->SetRelativeLocationAndRotation(clevis*100.,(hub-clevis).Rotation());
                arm->SetRelativeScale3D(V((hub-clevis).Size(),1,1));
            }
        }
    }else if(c.Frame==M11::Heron){
        pose.Pitch=-5.45*c.Speed/c.Limit()+1.57*FMath::Sin(Time*1.13);
        pos.Z+=.086*FMath::Sin(Time*2.12);
        for(int k=0;k<2;++k){
            const FQuat tilt=Rot(.94*pose.Pitch-11.6*c.Speed/c.Limit()+(k?1:-1)*c.TurnRate*4.63,0,0).Quaternion();
            Duct[k]->SetRelativeRotation(tilt);
            const double flap=FMath::Clamp(-.812*double(c.LiftRate)+speed*7.71+(k?1:-1)*c.Yoke*16.3,-22.,23.);
            Elevon[k]->SetRelativeRotation(Rot(flap,0,0));
            Fan[k]->SetRelativeRotation(tilt*Rot(0,(k?1.:-1.)*Degrees(c.Roll),0).Quaternion());
        }
    }else{
        pos.Z=M11::Geo::Tide(id,c.X,c.Y,Time)+.14*speed;
        pose.Pitch=2.374*c.Speed/c.Limit()+1.21*FMath::Cos(Time*1.27+c.X*.083);
        pose.Roll+=1.561*FMath::Sin(Time*.73+c.Y*.09);
        Scope->SetRelativeRotation(Rot(0,-Time*(c.Ping>0?194.:57.),0));
        for(int k=0;k<2;++k){
            auto* gate=JetGate[k];
            const FQuat hinge=Rot(0,-19.1*c.Yoke,0).Quaternion();
            gate->SetRelativeRotation(hinge);
            const V mount=Models.Socket(TEXT("ZScrew"))-Models.Socket(TEXT("ZWaterjet"));
            Screw[k]->SetRelativeLocationAndRotation(gate->GetRelativeLocation()+hinge.RotateVector(mount*100.),
                hinge*Rot(0,0,(k?1:-1)*9.*Degrees(c.Roll)).Quaternion());
        }
    }
    Position=pos;
    Earth->SetVectorParameterValue(TEXT("Cabin"),c.Frame==M11::Badger?RGB(c.X,c.Y,yaw):RGB(-8000.f,-8000.f,0));
    Platform->SetActorLocationAndRotation(pos*100.,pose);
    Ocean->SetVectorParameterValue(TEXT("Wake"),RGB(c.X,c.Y,c.Frame==M11::Petrel?speed:0));
    Ocean->SetVectorParameterValue(TEXT("WakeDir"),Color(c.Speed>=0?ahead:-ahead));
    const bool air=c.Frame==M11::Heron,boat=c.Frame==M11::Petrel;
    if(!air&&!boat)ClockLink(Platform->GetActorTransform(),dt);
    if(n.Stage==M11::Uplink){
        // The first shot is from the rover's service head, looking straight
        // back at the clock. Release the head to the shore receiver on page 2.
        V focus,eye;
        const double u=Blend(Q.PlanetAge,.011f,4.4f);
        if(n.Page==0){
            eye=V(-3.372-.113*u,.331+.07*u,5.776+.218*u);
            focus=V(-2.694,.439+.041*u,4.042);
        }else{
            const V receiver=(Platform->GetActorTransform().InverseTransformPosition(
                (Pos(M11::Geo::Mark(id,0))+V(0,0,8.31))*100.))*.01;
            const V beam=V(receiver.X,receiver.Y,0.).GetSafeNormal();
            eye=-beam*16.08+V(beam.Y,-beam.X,0.)*(11.97+u)+V(0,0,7.03);
            focus=receiver+V(-beam.Y,beam.X,0.)*9.3+V(0,0,.7);
        }
        View(pos+pose.RotateVector(eye),pos+pose.RotateVector(focus),n.Page?64.f:57.f,0);
    }else if(Q.MeridianSeat){
        // The forward optical block has a fixed mounting point. Roll and heave
        // remain visible, even with the controls at neutral.
        const V mount=air?V(2.11,0,3.71):boat?V(2.13,0,3.951):V(2.705,0,4.692);
        const V eye=pos+pose.RotateVector(mount);
        const Rot sensor(pose.Pitch*.49+Q.EyeTilt-(air?10.3:6.2),pose.Yaw+Q.EyeOffset,0);
        View(eye,eye+sensor.Vector()*210.,FMath::Clamp(87.f*Q.Dolly+speed*4.23f,48.f,103.f),float(pose.Roll)*.841f);
    }else{
        const float ready=n.Joined?0.f:1.f-Blend(Q.PlanetAge,.71f,4.1f);
        const float still=1.f-Blend(c.Run,0,9.f);
        float carry=ready*still;
        float theta=yaw+FMath::DegreesToRadians(Q.EyeOffset);
        theta-=.068f*(1.f-speed)+1.954f*carry;
        // On guided approaches, reveal both ends of the active link. A
        // mouse sample immediately returns authority to the pilot and
        // leaves their direction in place until a deliberate recenter.
        const bool trigger=c.Cruise||c.Contact>.001f;
        const float lockOn=Q.ManualView||!trigger?0.f:
            (1.f-Blend(n.Gap(),air?42.f:18.f,air?168.f:92.f));
        const float goal=lockOn*(air?.866f:1.f);
        const float speedPan=dt>0?dt:.016f;
        ApproachTilt=FMath::FInterpTo(ApproachTilt,goal,speedPan,5.8f);
        const float guide=ApproachTilt;
        float radius=air?22.63f:boat?24.7f:19.7f;
        float height=air?8.017f:boat?7.086f:6.617f;
        radius+=speed*(air?4.f:1.61f)+carry*6.38f+guide*(air?12.33f:3.73f);
        height+=guide*(air?19.63f:boat?3.27f:2.76f);
        const float vertical=FMath::DegreesToRadians(-Q.EyeTilt);
        V virtualAxis(FMath::Cos(theta),FMath::Sin(theta),0);
        radius*=Q.Dolly;
        height*=FMath::Sqrt(Q.Dolly);
        V eye=pos-virtualAxis*radius*FMath::Cos(vertical);
        eye.Z+=height+radius*FMath::Sin(vertical)+carry*4.991;
        {
            const float water=FMath::Max(.92f,float(M11::Geo::Grade(id,float(eye.X),float(eye.Y)))+1.26f);
            eye.Z=FMath::Max(eye.Z,double(water));
        }
        V aim=pos+virtualAxis*(air?7.961:boat?5.377:4.93);
        aim.Z+=air?.45:boat?.951:1.23;
        aim.Z+=FMath::Tan(Radians(pose.Pitch))*(air?4.12:2.14);
        if(guide>.0001f){
            const V toTerminal=Pos(c.Flush>0&&n.Task()!=M11::Record?M11::Geo::Mark(id,c.Frame):n.Aim())-pos;
            const V target=toTerminal.GetSafeNormal2D();
            const double away=FVector::DotProduct(ahead,target);
            if(away>-.82)aim+=target*double(guide)*(boat?3.8:air?1.1:2.55);
            aim.Z+=guide*(air?-6.22:boat?.91:1.81);
        }
        View(eye,aim,(air?68.f:boat?63.f:61.f)+speed*6.1f+guide*(air?11.3f:5.8f),float(c.Bank)*.165f);
    }
    if(air)for(int k=0;k<2;++k){
        const float power=FMath::Clamp(c.Speed/c.Limit()+(k?-.16f:.16f)*c.Yoke,0.f,1.f);
        BoostDuct[k].Fire(Q.LastEye,power*.917f,2.8+7.31*power,Time,k*1.71f);
    }
    if(n.Task()!=M11::NoTask)SignalAge+=dt;
    DriveFX();
}
void FMeridianStage::DriveFX(){
    const auto& n=Q.J.Planet;
    const auto& c=n.Car;
    const FTransform xform=Platform->GetActorTransform();
    const float speed=FMath::Abs(c.Speed)/c.Limit();
    CoastBatch wake,dust,lit;
    auto local=[&](V p){return xform.InverseTransformPosition(p*100.);};
    if(n.Driving()&&n.Task()!=M11::NoTask&&!n.NeedsEcho()){
        const V aim=Pos(n.Aim());
        const V up=V::UpVector;
        const V right=LookAt.RotateVector(V::RightVector);
        const double gap=n.Gap();
        const double r=FMath::Clamp(gap*.015,.72,8.1);
        const double height=c.Frame==M11::Heron?.3:n.Task()==M11::ReturnVisit&&c.Frame==M11::Badger?5.14:c.Frame==M11::Badger?18.39:6.74;
        const V point=aim+V(0,0,height);
        const float flash=.68f+.18f*FMath::Cos(SignalAge*2.79f);
        lit.Quad(local(point-r*right-r*up),local(point-r*right+r*up),
            local(point+r*right+r*up),local(point+r*right-r*up),flash);
        const float pulse=FMath::Frac(SignalAge*.369f);
        for(int j=0;j<96;++j){
            if(j%24>=19)continue;
            const float t0=j*UE_TWO_PI/96.f,t1=(j+1)*UE_TWO_PI/96.f;
            const double rad=(c.Frame==M11::Heron?15.4:8.4)+1.97*pulse;
            V a(FMath::Cos(t0),FMath::Sin(t0),0),b(FMath::Cos(t1),FMath::Sin(t1),0);
            const V base=aim+up*(c.Frame==M11::Heron?-7.2:c.Frame==M11::Petrel?.26:.51);
            const double wide=j%24==0?.43:.234;
            wake.Quad(local(base+a*(rad-wide)),local(base+a*(rad+wide)),local(base+b*(rad+wide)),
                local(base+b*(rad-wide)),.69f*(1.f-pulse),6.f);
        }
    }
    // The airborne scanner fans out over the dish and
    // a hull transducer draws concentric range returns on the water.
    const float install=n.Stage==M11::Uplink?1.f:c.Contact;
    if(c.Frame!=M11::Badger&&(install>.001f||c.Flush>2.27f)){
        const bool copying=(c.Contact>0?n.Task()==M11::ReturnVisit:Q.ScanKey==M11::ReturnVisit);
        V station=copying?Pos(M11::Geo::Cache(n.Site,c.Frame)):Pos(M11::Geo::Mark(n.Site,c.Frame));
        const float fill=install>0?M11::Ramp(install*1.98f):Blend(c.Flush,2.27f,3.49f);
        if(c.Frame==M11::Heron){
            V start(339,0,47);
            station.Z-=copying?52.f:n.Site==5?10.5:n.Site==1?20.:26.;
            const V mid=local(station);
            const float sweep=FMath::Sin(Time*6.4f)*1273.f;
            for(int k=-6;k<=6;++k){
                V hit=mid+V(k*157.,sweep,0.);
                const V side=V::CrossProduct((hit-start).GetSafeNormal(),(local(Q.LastEye*.01)-start).GetSafeNormal()).GetSafeNormal();
                wake.Quad(start-side*2.1,start+side*2.1,hit+side*43.,hit-side*43.,.42f*fill,7.f);
            }
        }else{
            for(int k=0;k<3;++k){
                float u=FMath::Frac(Time*.83f+k*.333f);
                const auto p=V(0,0,37.);
                const double rad=458.+u*1889.;
                for(int j=0;j<45;++j){
                    V a=Rot(0,j*8.,0).Vector(),b=Rot(0,(j+1)*8.,0).Vector();
                    wake.Quad(p+a*(rad-33.),p+a*(rad+33.),p+b*(rad+33.),p+b*(rad-33.),fill*(.94f-u*.89f),6.f);
                }
            }
        }
    }
    // A learned path is the fleet's actual recorded trace. Project it only
    // while sweeping, during instruction or when a second platform is in use.
    const int duty=n.Service(n.Site);
    if(duty>=0&&(duty!=c.Frame||c.Ping>0||n.Teaching||n.Rider)){
        const auto& path=n.Path(n.Site,duty);
        const float phase=n.Rider?FMath::Clamp(c.Run/FMath::Max(path.Travel,1.f),0.f,1.f):FMath::Frac(Time*.092f);
        for(int j=0;j<=100;++j){
            auto m=path.At(j*.01f);
            if(duty==0)m.Z=M11::Geo::Grade(n.Site,m.X,m.Y);
            const V world=Pos(m)+V(0,0,duty==1?0:.57);
            const V delta=world-Position;
            if((n.Rider||duty==c.Frame)&&FVector::DotProduct(delta,Rot(0,Degrees(c.Bearing),0).Vector())<9.)continue;
            const double depth=FVector::DotProduct(world-CameraOrigin,LookAt.Vector());
            if(depth<7.)continue;
            V pin=local(world);
            // Bound the angular diameter, including from the cab. Bright dots
            // at the bottom of the windscreen must not cover the road.
            const double pulse=1.-FMath::Min(1.f,FMath::Abs(j*.01f-phase)*24.f);
            const double radius=FMath::Min(54.+pulse*61.,depth*(.708+pulse*.56));
            const V r=xform.InverseTransformVector(LookAt.RotateVector(V::RightVector))*radius;
            const V z=xform.InverseTransformVector(LookAt.RotateVector(V::UpVector))*radius;
            wake.Quad(pin-r-z,pin-r+z,pin+r+z,pin+r-z,j%2?.513f:.833f);
        }
    }
    if(c.Ping>0){
        const float s=1.f-c.Ping/3.5f;
        const float radius=9.f+s*334.f;
        for(int i=0;i<126;++i){
            V a=Rot(0,i*360./126.,0).Vector()*radius;
            V b=Rot(0,(i+1)*360./126.,0).Vector()*radius;
            auto sonar=[&](V r){
                V p=Position+r;
                p.Z=c.Frame==M11::Petrel?.42:M11::Geo::Grade(Region,float(p.X),float(p.Y))+1.;
                return local(p);
            };
            wake.Quad(sonar(a*.976),sonar(a*1.023),sonar(b*1.023),sonar(b*.976),1.f-s,6.f);
        }
    }
    const bool boat=c.Frame==M11::Petrel;
    if(c.Frame!=M11::Heron&&speed>.01f){
        for(int i=0;i<48;++i){
            float u=FMath::Frac(Time*(boat?.62f:.834f)+i*.731f);
            double sign=i%2?1:-1;
            double side=sign*(boat?1.779:1.951)+u*sign*(boat?7.62:1.927);
            V p(100.*((boat?-4.22:-3.)-u*(boat?25.:9.)*speed),side*100.,
                (boat?48:21)+u*(boat?71:124)*(.82+FMath::Cos(i*8.69)*.33));
            V r(60+u*184.,0,0);
            V h(0,(boat?35.:27.)+u*82.,(boat?57.:35.)+u*138.);
            float amount=speed*(1.-u)*(boat?.71f:.419f);
            dust.Quad(p-r-h,p-r+h,p+r+h,p+r-h,amount,float(i)*.033f);
        }
    }
    Powder->SetVectorParameterValue(TEXT("Colour"),boat?RGB(.821f,1.03f,1.12f):RGB(.46f,.328f,.197f));
    wake.Send(Stream,false,true);lit.Send(Pulse,false,true);dust.Send(Spray,false,true);
}
