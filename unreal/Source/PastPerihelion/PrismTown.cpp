// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PrismSurvey.h"
#include "PrismGathering.h"
#include "RiftParticles.h"
#include "CollisionQueryParams.h"
#include "PrismClearance.h"
#include "MeridianStage.h"
#include "PPShip.h"
#include "VigilCrew.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace {
// The insulated line, support collars and the tops of the lamps are rigid
// once surveyed. Give each route one mesh with three paint sections. Hiding
// a route or following a rig still uses the original actor and path order.
struct FServiceRun8 {
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    void Box(FVector center,FVector size,FRotator align=FRotator::ZeroRotator){
        const auto axes=FRotationMatrix(align);
        const FVector dir[3]={axes.GetUnitAxis(EAxis::X),axes.GetUnitAxis(EAxis::Y),axes.GetUnitAxis(EAxis::Z)};
        const FVector radius[3]={dir[0]*(size.X*.5),dir[1]*(size.Y*.5),dir[2]*(size.Z*.5)};
        for(int axis=0;axis<3;axis++)for(double side:{-1.,1.}){
            const FVector p=center+radius[axis]*side;
            const FVector u=radius[(axis+1)%3],v=radius[(axis+2)%3]*side;
            const int start=Points.Num();
            Points.Append({p-u-v,p+u-v,p+u+v,p-u+v});
            for(int k=0;k<4;++k)Normals.Add(dir[axis]*side);
            UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
            // Winding matches the original UE cube even on the return face.
            Indices.Append({start,start+2,start+1,start,start+3,start+2});
        }
    }
    void Put(UProceduralMeshComponent* mesh,int section,UMaterialInterface* surface)const{
        check(Points.Num()==UV.Num()&&Points.Num()==Normals.Num());
        mesh->CreateMeshSection(section,Points,Indices,Normals,UV,{}, {},false);
        mesh->SetMaterial(section,surface);
    }
};
}
void APrismPawn::BuildTown(){
    namespace P=PP7;
    SiteArt=Group({});
    if(Ship->Puff)CampAir=Triangles(SiteArt,Ship->Puff);
    Ship->bOutside=true;
    if(Handheld){
        if(Materials.Contains(TEXT("SurveyIce")))SurveyIce=Mat7(TEXT("SurveyIce"));
        if(SurveyIce&&Ship->GroundCover){
            for(const auto& tile:Ship->SurveyTiles){
                tile->SetMaterial(0,SurveyIce);tile->SetCastShadow(false);
            }
            if(Materials.Contains(TEXT("SurveyFar")))BuildSurveyLOD();
            if(Ship->DriftRocks){
                Ship->DriftRocks->SetMaterial(1,SurveyIce);
                if(Ship->DriftRocks->GetNumSections()>=4)Ship->DriftRocks->SetMaterial(3,SurveyIce);
                Ship->DriftRocks->SetCastShadow(false);
            }
        }
        if(Ship->KeyLight)Ship->KeyLight->SetCastShadows(false);
    }else if(auto* landing=Materials.Find(TEXT("LandingIce"));landing&&*landing){
        // The low sun is partly hidden by the wreck. Carry the same three
        // moving contact patches into the desktop snow under the work lights.
        SurveyIce=Mat7(TEXT("LandingIce"));
        for(const auto& tile:Ship->SurveyTiles)tile->SetMaterial(0,SurveyIce);
    }
    Routes7();
    Metal=Mat7(TEXT("Facet"),{.178f,.204f,.236f});Metal->SetScalarParameterValue(TEXT("Shift"),.01f);
    Pore=Mat7(TEXT("Facet"),{.743f,.232f,.062f});Pore->SetScalarParameterValue(TEXT("Shift"),.0f);
    IceBlue=Mat7(TEXT("Facet"),{.34f,.819f,1.f});IceBlue->SetScalarParameterValue(TEXT("Radiance"),1.75f);
    int32 posts=0;
    for(int32 i=0;i<P::Sites;++i){
        const auto base=PanelPosition(i);
        AActor* block=Group(base,SiteArt);Buildings.Add(block);
        auto* expansion=i>0?Ship->MountModel(block,TEXT("SiteExpansion")):nullptr;
        Extensions.Add(expansion);
        if(i>0&&i!=P::Thermion)Ship->MountModel(block,FString::Printf(TEXT("SiteQuarter%02d"),i));
        if(i==P::Thermion){
            M11Art::Rig equipment;
            if(!equipment.Load(true)){
                UE_LOG(LogTemp,Error,TEXT("MERIDIAN_MESH_MISSING ZThermion"));return;
            }
            auto* finish=Mat7(TEXT("Z12Alloy"));
            for(const TCHAR* piece:{TEXT("ZThermion"),TEXT("ZColdSide")}){
                M11Art::CoastBatch geometry;
                equipment.Stamp(geometry,piece);
                auto* item=Triangles(block,finish);
                geometry.Send(item,true);
                item->SetRelativeLocation(equipment.Socket(piece)*100.);
                if(FCString::Strcmp(piece,TEXT("ZColdSide"))==0)Tools7.Add(item);
            }
        }
        if(i==P::Hangar){
            auto* skiff=Ship->MountModel(block,TEXT("Skiff"));
            skiff->SetRelativeLocation({0,0,384});skiff->SetRelativeScale3D(FVector(2.61));
            Tools7.Add(skiff);
        }
        auto* marker=Lamp7(block,{31,-394,461},{1,.419f,.071f},26140,1891);
        Beacons.Add(marker);
        auto* signal=Mat7(TEXT("Aurora"),FLinearColor(.149f,.797f,.938f));
        signal->SetScalarParameterValue(TEXT("Ribbon"),1.f);Pipes.Add(signal);
        auto* strand=Triangles(SiteArt,signal);Cables.Add(strand);
        if(i>0){
            TArray<FVector> pts;
            const auto src=PanelPosition(P::Map[i].Before);
            const int32 steps=FMath::Max(6,int32(FVector::Dist(src,base)/173.));
            double dx=FMath::Clamp((base.X-src.X)*.17,-1544.,1544.);
            double dy=FMath::Clamp((base.Y-src.Y)*.132,-1334.,1334.);
            for(int32 j=0;j<=steps;++j){
                double t=double(j)/steps;
                auto v=FMath::Lerp(src,base,t)+FVector(dy,-dx,0)*FMath::Sin(t*UE_DOUBLE_PI*.5);
                v.Z=Ship->GetActorLocation().Z+APPShip::Height(v.X,v.Y)+62.;
                pts.Add(v);
            }
            Filament(strand,pts,{},67.f,false);
            auto* pipes=Group({},SiteArt);Paths.Add(pipes);
            FServiceRun8 tube,collar,cap;
            const int step=FMath::Max(1,steps/12);
            for(int32 k=0;k<steps;k+=step){
                auto a=pts[k],b=pts[FMath::Min(k+step,steps)];
                const auto d=b-a;
                tube.Box((a+b)*.5-FVector(0,0,33),FVector(d.Size()+12.,38.,36.),d.Rotation());
                collar.Box(a-FVector(0,0,49),FVector(64.,81.,96.),d.Rotation());
                cap.Box(a+FVector(0,0,3),FVector(22.,61.,6.),d.Rotation());
                ++posts;
            }
            auto* mesh=Triangles(pipes,Metal);
            mesh->SetCastShadow(!Handheld);
            tube.Put(mesh,0,Metal);
            collar.Put(mesh,1,Pore);
            cap.Put(mesh,2,IceBlue);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("KEPLER_UTILITY links=%d segments=%d sections=%d"),Paths.Num(),posts,3*Paths.Num());
    for(int32 i=0;i<P::Units;++i){
        if(i<P::Rook){
            FActorSpawnParameters params;params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* human=GetWorld()->SpawnActor<AVigilCrew>(AVigilCrew::StaticClass(),AgentPosition(i)+FVector(0.,0.,88.),FRotator::ZeroRotator,params);
            human->SetActorEnableCollision(false);human->GetCharacterMovement()->DisableMovement();
            human->GetCharacterMovement()->SetComponentTickEnabled(false);human->SetActorTickEnabled(false);
            human->Fit(Ship,i+1,true);human->Tags.Add(TEXT("P7Landing"));StageObjects.Add(human);Members.Add(human);
        }else{
            AActor* rig=Group(AgentPosition(i)+FVector(0,0,37),SiteArt);
            Ship->MountModel(rig,TEXT("RollingTub"));Members.Add(rig);
            rig->SetActorScale3D(FVector(i==P::Kite?1.413:i==P::Wren?1.06:1.17));
            Park.Add(Ship->MountModel(rig,FString::Printf(TEXT("SiteBot%02d"),i-P::Rook)));
            for(int32 j=0;j<6;++j){
                int side=j<3?-1:1;
                auto* wheel=Ship->MountModel(rig,side<0?TEXT("WheelL"):TEXT("WheelR"));
                wheel->SetRelativeLocation({27.*(j%3-1),side*29.,-23.5});
                Rolling.Add(wheel);
            }
            Lamp7(rig,{69,0,61},{.51f,.843f,1},584.,317.);
        }
        auto* glow=Mat7(TEXT("Aurora"),i<P::Rook?FLinearColor(1,.556f,.165f):FLinearColor(.116f,.79f,1.));
        glow->SetScalarParameterValue(TEXT("Gain"),2.61f);glow->SetScalarParameterValue(TEXT("Ribbon"),1.f);
        if(Handheld){
            // At map distance a work light represents the unit. Preserve the
            // actual actor, pose, terrain position and all audio attachments.
            AActor* agent=Members[i].Get();
            TInlineComponentArray<UProceduralMeshComponent*> pieces;
            agent->GetComponents(pieces);
            for(auto* piece:pieces)piece->SetCullDistance(8890.f);
            auto* dot=Solid(agent,FVector(0,0,i<3?43.:37.),FVector(77,77,57),glow,true);
            dot->SetCastShadow(false);dot->SetVisibility(false);DistantCrew.Add(dot);
        }
        AgentRims.Add(Group({},SiteArt));
        WorkLights.Add(Group({},SiteArt));
        auto* effect=WorkLights.Last().Get();
        Lamp7(effect,{0,0,105},{1,.44f,.093f},1172.f,338);
        for(int32 v=0;v<8;++v){
            const FVector vector(21.*FMath::Cos(v*.931),23.*FMath::Sin(v*.931),21.+v*2.);
            Filament(Triangles(effect,glow),{FVector(0.,0.,77.),FVector(0.,0.,77.)+vector},FVector::RightVector,1.16f,false);
        }
    }
    Surveyor=Group({},SiteArt);
    Ship->MountModel(Surveyor,TEXT("SiteSurveyor"));Surveyor->SetActorScale3D(FVector(2.7));
    for(int fore:{-1,1})for(int side:{-1,1}){
        auto* fan=Ship->MountModel(Surveyor,TEXT("SiteImpeller"));
        check(fan);
        fan->SetRelativeLocation({27.*fore,34.*side,3.});
        if(fore!=side)fan->SetRelativeScale3D(FVector(1.,-1.,1.));
        fan->SetCastShadow(false);
        Impellers.Add(fan);
    }
    Lamp7(Surveyor,{33,0,-57},{.83f,.941f,1},8750,1779);
    LastClock=-1;
}
void APrismPawn::TownTick(float dt){
    if(!SiteArt||!Ship||Members.Num()!=PP7::Units)return;
    namespace P=PP7;
    auto& state=J.S;
    if(Connector)Connector->SetActorHiddenInGame(Remote<0);
    const bool meeting=Page==PrismUI::Editorial&&Slide>0;
    P::Gathering gathering;
    FVector sill=FVector::ZeroVector;
    if(meeting){
        gathering=P::Gathering(state,PageAge);
        sill=PanelPosition(P::Berths);
    }
    if(FinaleRoot)FinaleRoot->SetActorHiddenInGame(!Coda());
    const int32 clock=state.Clock;
    const auto flow=state.Flow();
    const bool cold=flow.Storm>.42f;
    const double seconds=PhaseAge;
    const bool localFocus=meeting||FlightCamera||Remote>=0||P::ValidUnit(Follow)||CamZoom<.29f;
    if(clock!=LastClock){
        for(int i=0;i<P::Sites;++i){
            const auto& d=state.D[i];
            const bool work=d.Job==P::Build;
            const double ratio=work&&d.Need>0?FMath::Clamp(d.Work/d.Need,0.f,1.f):1.;
            bool present=d.Tier||work;
            Buildings[i]->SetActorHiddenInGame(!present);
            if(Extensions[i])Extensions[i]->SetVisibility(d.Tier>=2);
            if(work)Buildings[i]->SetActorLocation(PanelPosition(i)-FVector(0,0,(1.-ratio)*(i==P::Thermion?1427.:i==P::Relay?1291.:527.)));
            else if(present)Buildings[i]->SetActorLocation(PanelPosition(i));
            if(i>0)Paths[i-1]->SetActorHiddenInGame(!present);
            Cables[i]->SetVisibility(present&&Ribbon);
            const bool live=state.On(i);
            const FLinearColor tone=live?FLinearColor(.076f,.711f,1):work?FLinearColor(1,.49f,.072f):FLinearColor(1,.078f,.01f);
            Pipes[i]->SetVectorParameterValue(TEXT("Tint"),tone);
            Beacons[i]->SetIntensity(live?132100.f:work?37413.f:4331.f);
            Beacons[i]->SetLightColor(live?FLinearColor(1,.44f,.173f):tone);
        }
        for(int i=0;i<P::Units;++i){
            auto* line=AgentRims[i]->FindComponentByClass<UProceduralMeshComponent>();
            const auto& unit=state.A[i];
            if(unit.Duty==P::Idle){AgentRims[i]->SetActorHiddenInGame(true);continue;}
            AgentRims[i]->SetActorHiddenInGame(false);
            if(!line){
                auto* m=Mat7(TEXT("Aurora"),i<3?FLinearColor(1,.583f,.116f):FLinearColor(.145f,.969f,.873f));
                m->SetScalarParameterValue(TEXT("Ribbon"),1.f);m->SetScalarParameterValue(TEXT("Gain"),3.34f);
                line=Triangles(AgentRims[i],m);
            }
            TArray<FVector> pts=Routes[unit.Target];
            for(auto& pt:pts)pt.Z+=114.;
            Filament(line,pts,{},MapZoom>1?91.f:41.f,false);
        }
        LastClock=clock;
    }
    if(Tools7.Num()==2){
        const double extension=state.On(P::Thermion)?1.-.73*FMath::SmoothStep(.58,1.,double(flow.Storm)):0.;
        Tools7[0]->SetRelativeRotation(FRotator(0,0,13.+extension*49.));
        Tools7[1]->SetVisibility(state.AirTime==0);
    }
    for(int32 i=0;i<P::Sites;++i){
        bool visible=state.D[i].Tier||state.D[i].Job==P::Build;
        Cables[i]->SetVisibility(visible&&Tactical!=1&&!localFocus);
        if(i>0)Paths[i-1]->SetActorHiddenInGame(!visible||localFocus);
        Pipes[i]->SetScalarParameterValue(TEXT("Gain"),Tactical==2?3.54f:1.46f);
    }
    for(int i=0;i<P::Units&&!Coda();++i){
        const auto& unit=state.A[i];auto* actor=Members[i].Get();
        AgentRims[i]->SetActorHiddenInGame(localFocus||unit.Duty==P::Idle||Tactical==1);
        const bool inside=i<3&&i!=state.First&&!state.Intact(P::Passage);
        const bool hide=!state.Running(i)||inside||!state.Started;
        actor->SetActorHiddenInGame(hide);
        const bool working=unit.Duty>P::Idle&&unit.Duty<P::Return&&unit.Out==0;
        WorkLights[i]->SetActorHiddenInGame(hide||!working||!Pace||Page);
        if(hide)continue;
        auto p=Remote==i?RigPoint:AgentPosition(i);
        if(meeting&&i<3){
            const auto& mark=gathering.Mark[i];
            p=sill+FVector(mark.X,mark.Y,0.);
            p.Z=APPShip::Height(p.X,p.Y)+Ship->GetActorLocation().Z;
        }else if(meeting&&FVector::DistSquared2D(sill,p)<780.*780.){
            // Idle repair rigs normally wait at the airlock. Leave the aisle
            // clear for the arriving crew without changing the order queue.
            p=sill+FVector(-931.-117.*(i-P::Rook),-161.,0.);
            p.Z=APPShip::Height(p.X,p.Y)+Ship->GetActorLocation().Z;
        }
        const double x=p.X,y=p.Y;
        const FVector normal=FVector(APPShip::Height(x-42,y)-APPShip::Height(x+42,y),
                                    APPShip::Height(x,y-42)-APPShip::Height(x,y+42),84.).GetSafeNormal();
        p.Z+=i<3?88:37.*actor->GetActorScale3D().Z;
        const FVector previous=actor->GetActorLocation();
        auto delta=p-previous;float moved=float(delta.Size2D());
        const bool going=(unit.Out>0||unit.Duty==P::Return)&&!meeting;
        FVector dir=going&&moved>.01?delta:unit.Duty&&P::ValidSite(unit.Target)?PanelPosition(unit.Target)-p:
            FVector((1-i%3)*.91,meeting?-.42:-1.,0.);
        if(meeting&&i<3)dir=FVector(gathering.Mark[i].FaceX,gathering.Mark[i].FaceY,0.);
        if(going&&moved<=.01)dir=actor->GetActorForwardVector();
        FRotator face=FRotationMatrix::MakeFromXZ(dir.GetSafeNormal2D(),normal).Rotator();
        if(i<3){face.Roll=0;face.Pitch=0;}
        if(moved<690.f&&dt>0)face=FMath::RInterpTo(actor->GetActorRotation(),face,dt,19.4f);
        if(i==Remote)face=FRotationMatrix::MakeFromXZ(FRotator(0,RigYaw,0).Vector(),normal).Rotator();
        actor->SetActorLocationAndRotation(p,face,false,nullptr,ETeleportType::TeleportPhysics);
        if(i<3){
            if(auto* person=Cast<AVigilCrew>(actor)){
                const auto& mark=gathering.Mark[i];
                const float wave=mark.WaveAt;
                if(meeting&&wave>=0&&PageAge>=wave&&PageAge<wave+dt)person->Salute=1.83f;
                person->Salute=FMath::Max(0.f,person->Salute-dt);
                AActor* partner=meeting&&mark.LookAt>=0?Members[mark.LookAt].Get():this;
                const float step=meeting?(moved>32.f?0.f:moved):going?FMath::Min(moved,17.f):0.f;
                person->Expedition(*partner,dt,step,working&&!meeting);
            }
        }else{
            const int r=i-3;
            if(Remote==i)Roll7[r]=FMath::UnwindDegrees(Roll7[r]-RigSpeed*dt*4.041f/float(actor->GetActorScale3D().Z));
            else if(going&&moved<617.)Roll7[r]=FMath::UnwindDegrees(Roll7[r]-moved*4.041f/float(actor->GetActorScale3D().Z));
            for(int j=0;j<6;++j)Rolling[r*6+j]->SetRelativeRotation(FRotator(Roll7[r]+(i==Remote?(j<3?-1.f:1.f)*RigYaw*2.13f:0.f),0.,0.));
            if(i==Remote)Park[r]->SetRelativeRotation(FRotator(-4.f*Coupling,-51.*Coupling,0.f));
            else Park[r]->SetRelativeRotation(FRotator(working?FMath::Sin(seconds*5.)*4.:0.,working?24.*FMath::Sin(seconds*1.77):5.1*FMath::Cos(.38*seconds),0.));
        }
        if(working)WorkLights[i]->SetActorLocationAndRotation(p+face.Vector()*66.-FVector(0,0,24),FRotator(0.,seconds*218.,0.));
    }
    Surveyor->SetActorHiddenInGame(!state.AirTime);
    if(state.AirTime&&P::ValidSite(state.FlyTo)){
        const auto arc=P::SurveyPath(state,SimRemainder);
        const FVector home=PanelPosition(arc.Pad)+FVector(0,-313.,411.);
        const FVector end=PanelPosition(state.FlyTo)+FVector(0.,-306.,674.);
        const FVector course=(end-home).GetSafeNormal2D();
        const double side=FMath::Sin(arc.Phase*2.*UE_DOUBLE_PI);
        const auto pos=DronePosition(SimRemainder);
        const double bank=12.*FMath::Sin(arc.Turn*UE_DOUBLE_PI);
        Surveyor->SetActorLocationAndRotation(pos,FRotator(-7.*FMath::Abs(side),course.Rotation().Yaw+180.*arc.Turn,bank+1.8*side));
    }
    const FVector base=Ship->GetActorLocation();
    // Interpolate only the residual translation. Evaluating the pivot
    // at the actual lens zoom and yaw prevents a sweep past the target.
    const bool framing=LockToSite&&P::ValidSite(Selected)&&Follow<0&&!FlightCamera&&Remote<0;
    const auto origin=framing?FrameSite(CamZoom,CamAngle):Center;
    const auto deltaCenter=FMath::Vector2DInterpTo(CameraCenter-origin,FVector2D::ZeroVector,dt,7.51f);
    CamAngle=FMath::FInterpTo(CamAngle,MapAngle,dt,5.21f);
    CamZoom=FMath::FInterpTo(CamZoom,MapZoom,dt,6.74f);
    CameraCenter=(framing?FrameSite(CamZoom,CamAngle):Center)+deltaCenter;
    FVector aim=base+FVector(CameraCenter.X,CameraCenter.Y,341.+APPShip::Height(CameraCenter.X,CameraCenter.Y));
    FVector eye;
    const bool wasDirect=DirectSource;
    DirectSource=false;
    if(!state.AirTime)FlightCamera=false;
    if(P::ValidUnit(Follow)&&(!state.Started||!state.Running(Follow)||
       (Follow<P::Rook&&Follow!=state.First&&!state.Intact(P::Passage))))Follow=-1;
    if(Remote>=P::Rook){
        DirectSource=true;
        ShowCoupling(dt);
        const FVector forward=FRotator(0,RigYaw,0).Vector();
        // A pan/tilt inspection head sits just ahead of the manipulator.
        // It pitches down as the dry break comes within reach.
        const double macro=1.-FMath::SmoothStep(161.,389.,double(RigGap()));
        eye=RigPoint+forward*48.+FVector(0,0,136.);
        aim=RigPoint+forward*(461.-305.*macro)+FVector(0,0,64.);
        const FRotator mast=(aim-eye).Rotation();
        aim=eye+FRotator(FMath::Clamp(mast.Pitch+EyeTilt,-81.,81.),mast.Yaw+EyeOffset,0).Vector()*293.;
        Members[Remote]->SetActorHiddenInGame(true);
        Look(eye,aim,FMath::Clamp(79.f*Dolly,51.f,102.f));
    }else if(FlightCamera){
        DirectSource=true;
        eye=Surveyor->GetActorLocation()-FVector(0.,0.,112.);
        const FVector target=PanelPosition(state.FlyTo);
        const FVector ahead=(target-eye).GetSafeNormal2D();
        aim=eye+ahead*FMath::Min(812.,FVector::Dist2D(eye,target))+FVector(0.,0.,-1297.);
        if((aim-eye).Size2D()<8.)aim.X+=8.;
        Look(eye,aim,73.f);
    }else if(J.PhaseId==P::SelfCheck){
        double a=FMath::Clamp(seconds*.083,0.,1.);
        eye=base+FVector(-34910.-2670*a,-36200.+2270*a,14570.+2730*a);
        aim=base+FVector(2171.,216.,1448.);
        Look(eye,aim,58.4f,-1.41f);
    }else if(meeting){
        // One chassis-mounted camera outside the return lock. Hold the
        // frame when the group has taken its marks, without a long lateral pan.
        const double move=FMath::SmoothStep(.06,3.63,double(PageAge));
        DirectSource=true;
        // Leave snow below the nearest boots for the caption and control.
        // The lens stays at shoulder height, not on a line through the faces.
        aim=sill+FVector(0,-393,0.);
        aim.Z=base.Z+APPShip::Height(aim.X-base.X,aim.Y-base.Y)+56.;
        eye=aim+FVector(-82.+48.*move,-532.-187.*(1.-move),111.-13.*move);
        Look(eye,aim,67.f);
    }else if(P::ValidUnit(Follow)&&!Members[Follow]->IsHidden()){
        auto* actor=Members[Follow].Get();
        // Use a fixed socket on the operator, with free head yaw only.
        DirectSource=true;
        const FVector head=actor->GetActorLocation()+FVector(0,0,Follow<3?65.:86.);
        // Keep the lens on the unit, even through a sharp bend in its
        // course. Pan from the last frame only when it was this close.
        const double aimYaw=actor->GetActorRotation().Yaw+CamAngle;
        double azimuth=aimYaw;
        if(wasDirect&&FVector::DistSquared(LastEye,head)<400.*400.&&dt>0.f){
            const double last=Lens->GetComponentRotation().Yaw;
            const double step=FMath::FindDeltaAngleDegrees(last,aimYaw);
            azimuth=last+FMath::Clamp(step*(1.-FMath::Exp(-dt*12.)),-114.*dt,114.*dt);
        }
        const auto facing=FRotator(Follow<3?-3.8:-4.7,azimuth,0.);
        eye=head+facing.Vector()*(Follow<3?19.:43.);
        eye.Z=FMath::Max(eye.Z,base.Z+APPShip::Height(eye.X-base.X,eye.Y-base.Y)+113.);
        aim=eye+facing.Vector()*2110.;
        actor->SetActorHiddenInGame(true);
        Look(eye,aim,74.f);
    }else{
        const double pitch=FMath::Lerp(33.,61.,FMath::SmoothStep(.12,.72,double(CamZoom)));
        FRotator angle(-pitch,90+CamAngle,0);
        eye=aim-angle.Vector()*(44210.*double(CamZoom));
        Look(eye,aim,67.4f);
    }
    if(Coda())EndScene(eye,dt);
    if(!Surveyor->IsHidden()){
        for(int32 i=0;i<Impellers.Num();++i){
            const double sign=(i==0||i==3)?1.:-1.;
            const double angle=(1967.+i*13.9)*Uptime+26.*i;
            Impellers[i]->SetRelativeRotation(FRotator(0.,sign*FMath::Fmod(angle,360.),0.));
        }
    }
    for(int i=0;i<DistantCrew.Num();++i){
        const double dist=FVector::DistSquared(eye,Members[i]->GetActorLocation());
        DistantCrew[i]->SetVisibility(dist>8770.*8770.);
    }
    Ship->Tempest=flow.Storm*.53f;
    Ship->Weather(eye-base,dt,Handheld&&eye.Z-base.Z>5520.);
    const float gust=FMath::Clamp(.129f+.813f*flow.Storm+.047f*FMath::Sin(float(seconds*.326)),.04f,.993f);
    Ship->SetAir(0, gust);
    const double hour=state.Hour()+5.+SimRemainder*P::Step;
    const float light=P::SunHeight(float(hour));
    if(CampAir)Drift(gust,light);
    if(Ship->KeyLight){
        Ship->KeyLight->SetIntensity((2.31f+4.72f*light)*(1.f-.741f*gust));
        Ship->KeyLight->SetLightColor(FMath::Lerp(FLinearColor(.46f,.63f,1),FLinearColor(1,.812f,.604f),light));
        Ship->KeyLight->SetWorldRotation(FRotator(-14.-29.*light,-44.+.742*hour,0.));
        if(SurveyIce)SurveyView(eye,base,light,gust);
    }
    if(Ship->RimLight)Ship->RimLight->SetIntensity(1.48f+gust*.51f);
    if(Ship->Haze){
        Ship->Haze->SetStartDistance(271.+4010.*CamZoom);
        Ship->Haze->SetFogDensity(.0031f+gust*gust*.0131f);
        Ship->Haze->SetSecondFogDensity(.0021f+gust*.006f);
        Ship->Haze->SetFogMaxOpacity(cold?.701f:.39f);
        Ship->Haze->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.076f,.12f,.22f),FLinearColor(.38f,.512f,.717f),light));
    }
}


// The close camera already has individual snowflakes. Above it, advect
// larger gusts across the ground in world space so rotating the map cannot
// rotate the wind. Heat plumes use the same locations as Aprons.py.
void APrismPawn::Drift(float gust,float sunlight){
    namespace P=PP7;
    FPPBillboards air;
    const FVector right=Lens->GetRightVector(), up=Lens->GetUpVector(), front=Lens->GetForwardVector();
    const FVector eye=Lens->GetComponentLocation();
    const double t=Uptime;
    const FVector wind=FVector(1,-.338+.092*FMath::Sin(t*.22),0).GetSafeNormal();
    const FVector base=Ship->GetActorLocation();
    const double altitude=FMath::Max(0.,eye.Z-base.Z);
    const double wide=FMath::SmoothStep(1104.,6364.,altitude);
    auto byte=[](double a){return uint8(FMath::Clamp(a,0.,255.));};
    auto cycle=[](double a){return a-FMath::FloorToDouble(a);};
    if(wide>0.){
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
        constexpr int banks=51,streaks=133;
#else
        constexpr int banks=99,streaks=255;
#endif
        const auto hue=FColor(byte(116+91*sunlight),byte(140+92*sunlight),byte(167+88*sunlight));
        const FVector spread=(wind-front*(wind|front)).GetSafeNormal();
        const FVector vertical=(front^spread).GetSafeNormal();
        for(int i=0;i<banks;++i){
            const double lane=cycle(.35817*i+t*(.00385+.00053*(i%7)));
            const double x=(lane-.5)*89200;
            const double y=64390*(cycle(i*.62621)-.5)-11800-x*.307+913.*FMath::Sin(t*.1+i*.519);
            const double opacity=FMath::SmoothStep(0.,.118,lane)*(1.-FMath::SmoothStep(.87,1.,lane));
            const FVector p=base+FVector(x,y,APPShip::Height(x,y)+273+138*(i%6)+163.*FMath::Sin(i+t*.328));
            const double extent=2277.+552*(i%7)+1511*gust;
            FColor tint=hue;tint.A=byte((27.+84*gust)*wide*opacity);
            air.Quad(p,spread*extent,vertical*(extent*(.117+.0437*(i%6))),tint,0,i*.31);
        }
        const FVector trail=wind*1.37-FVector(0,0,.47);
        for(int i=0;i<streaks;++i){
            const double depth=784.+105.*(i%51);
            const double sweep=cycle(.362181*i+t*(.111+.018*(i%5)));
            const double level=cycle(.519217*i-t*.17321);
            const FVector p=eye+depth*(front+right*(1.76*(sweep-.5))+up*(level-.5));
            const double fade=FMath::Clamp(8.*FMath::Min(sweep,1.-sweep),0.,1.)*FMath::Clamp(9.*FMath::Min(level,1.-level),0.,1.);
            const double f=FMath::Clamp((gust-(i%9)*.088)*2.31,0.,1.);
            air.Quad(p,(front^trail).GetSafeNormal()*(depth*.00077),trail*(depth*(.00142+.00263*gust)),
                FColor(197,217,248,byte(fade*wide*f*124.)),1);
        }
    }
    for(int i=1;i<P::Sites;++i){
        if(!J.S.On(i))continue;
        const FVector a=PanelPosition(i);
        const double wid=i==P::Passage?1146.:(i==P::Thermion||i==P::Garden||i==P::Forecast)?721.:851.;
        const double back=i==P::Thermion||i==P::Forecast||i==P::Geothermal||i==P::Recorder?828.:666.;
        const bool hot=i==P::Switchyard||i==P::Melt||i==P::Garden||i==P::Geothermal||i==P::Battery;
        if(hot){
            const FVector stack=a+FVector(-wid,back-121,794);
            for(int k=0;k<11;++k){
                const double life=cycle(t*.2467+i*.211+k/11.);
                const FVector p=stack+wind*((1793.+3844.*gust)*life*life)+FVector(
                    19.*FMath::Cos(t*1.41+k),life*118.*FMath::Sin(k*.712+t),life*(1541.-546*gust));
                const double size=131+648.*life;
                const double fade=FMath::SmoothStep(0.,.085,life)*FMath::Square(1.-life);
                air.Quad(p,right*size,up*(size*1.36),FColor(206,218,237,byte(163.*fade)),0,i*1.387+k*.421);
            }
        }
        const double radiance=(.69+.31*(1.-sunlight))*(1.+.1*FMath::Sin(t*3.95+i));
        for(int side:{-1,1}){
            const FVector p=a+FVector(side*wid-151.,-113.+(back+314)/12.,189.);
            const double r=40.+119.*wide;
            air.Quad(p,right*r,up*r,FColor(255,139,40,byte(154.*radiance)),1);
            air.Quad(p,right*(.64*r),up*(.16*r),FColor(251,194,91,byte(231.*radiance)),3);
        }
        air.Quad(a+FVector(0,-332,218),right*(531.+222.*wide),up*341.,FColor(246,121,42,byte(61.*radiance)),1);
    }
    if(Remote>=P::Rook&&Coupling>.984f&&Down.Op==PrismUI::ConnectTool){
        const auto point=DockJoint-Connector->GetActorRightVector()*7.;
        const float w=13.2f+8.f*FMath::Sin(67.*t);
        air.Quad(point,right*w,up*w,FColor(140,223,255,230),3);
        for(int i=0;i<16;++i){
            double k=cycle(i*.2318+t*(2.45+.16*(i%7)));
            const auto vector=FVector(14*FMath::Sin(i*5.713),17.*FMath::Cos(i*6.973),9.4+i%7);
            const auto d=vector-FVector(0,0,45*k);
            const auto p=point+vector*k-FVector(0,0,22*k*k);
            air.Quad(p,(front^d).GetSafeNormal()*.37,d*.123,FColor(253,175,76,byte(233*(1.-k))),3);
        }
    }
    air.Flush(CampAir);
}

// The map reuses the exact vertices and climate data of the walking surface.
// The near mesh keeps all collision data, even while its draw calls are culled.
void APrismPawn::BuildSurveyLOD(){
    auto* src=Ship->GroundCover->GetProcMeshSection(0);
    if(!src)return;
    const auto& v=src->ProcVertexBuffer;
    const int32 side=FMath::RoundToInt(FMath::Sqrt(double(v.Num())));
    if(side*side!=v.Num()||side<3)return;
    const int32 split=FMath::RoundToInt(FMath::Sqrt(double(Ship->SurveyTiles.Num())));
    if(split<1||split*split!=Ship->SurveyTiles.Num())return;
    const int32 edge=side-1,cells=edge*split;
    // A local patch need not have an even number of cells. Only the full
    // global sample lattice must divide evenly by the aerial stride.
    if(cells%2!=0)return;
    const int32 step=cells%4==0&&cells>=600?4:2;
    const int32 width=cells/step+1;
    TArray<FVector> pos,normals;
    TArray<FVector2D> uv;
    TArray<FColor> paint;
    TArray<int32> indices;
    const int32 count=width*width;
    pos.Reserve(count);normals.Reserve(count);uv.Reserve(count);paint.Reserve(count);
    indices.Reserve((width-1)*(width-1)*6);
    for(int32 j=0;j<=cells;j+=step)for(int32 i=0;i<=cells;i+=step){
        const int32 x=FMath::Min(i/edge,split-1),y=FMath::Min(j/edge,split-1);
        const auto* tile=Ship->SurveyTiles[y*split+x]->GetProcMeshSection(0);
        const int32 k=(j-y*edge)*side+i-x*edge;
        const FProcMeshVertex& sample=tile->ProcVertexBuffer[k];
        pos.Add(sample.Position);normals.Add(sample.Normal);uv.Add(sample.UV0);
        paint.Add(sample.Color);
        if(j&&i){
            const int32 first=pos.Num()-width-2;
            indices.Append({first,first+1,first+width,first+1,first+width+1,first+width});
        }
    }
    SurveyFar=Mat7(TEXT("SurveyFar"));
    SurveyGrid=Triangles(SiteArt,SurveyFar);
    SurveyGrid->SetWorldLocation(Ship->GetActorLocation());
    SurveyGrid->SetVisibility(false);
    SurveyGrid->CreateMeshSection(0,pos,indices,normals,uv,paint,{},false);
    UE_LOG(LogTemp,Display,TEXT("PRISM_TERRAIN %d near / %d aerial"),(cells+1)*(cells+1),pos.Num());
}

void APrismPawn::SurveyView(FVector eye,FVector base,float light,float gust){
    if(SurveyGrid){
        const bool overhead=eye.Z-base.Z>(SurveyGrid->IsVisible()?7360.:8940.);
        if(SurveyGrid->IsVisible()!=overhead){
            SurveyGrid->SetVisibility(overhead);
            for(const auto& tile:Ship->SurveyTiles)tile->SetVisibility(!overhead);
        }
        if(auto* rocks=Ship->DriftRocks.Get();rocks&&rocks->GetNumSections()>=4){
            const auto* cap=rocks->GetProcMeshSection(0);
            const bool nearView=!overhead||eye.Z-base.Z<(cap->bSectionVisible?19700.:17700.);
            if(cap->bSectionVisible!=nearView){
                for(int j=0;j<4;++j)rocks->SetMeshSectionVisible(j,j<2?nearView:!nearView);
            }
        }
        // The map has reached its 61-degree pitch before any building
        // loses its low side faces. Preserve the wind rotor, upgrade kit
        // and lighting when crossing this band in either direction.
        for(auto& block:Ship->SurveyBlocks){
            const auto* detail=block->GetProcMeshSection(1);
            if(!detail||detail->ProcIndexBuffer.IsEmpty())continue;
            const bool visible=!overhead||eye.Z-base.Z<(detail->bSectionVisible?30400.:28100.);
            if(detail->bSectionVisible!=visible)block->SetMeshSectionVisible(1,visible);
        }
        // The tallest part of the tilted wreck is 110.2 m above the datum.
        // Only use the exterior set above it. All sections stay in collision.
        if(auto* skin=Ship->WreckSkin.Get();skin&&skin->GetNumSections()>12){
            const double altitude=eye.Z-base.Z;
            for(int32 i=12;i<skin->GetNumSections();i++){
                const auto* part=skin->GetProcMeshSection(i);
                if(!part||part->ProcIndexBuffer.IsEmpty())continue;
                const bool nearView=!overhead||altitude<(part->bSectionVisible?12900.:11600.);
                if(part->bSectionVisible!=nearView)skin->SetMeshSectionVisible(i,nearView);
            }
        }
    }
    const FVector sun=-Ship->KeyLight->GetForwardVector();
    for(auto* mat:{SurveyIce.Get(),SurveyFar.Get()}){
        if(!mat)continue;
        if(Handheld){
            mat->SetScalarParameterValue(TEXT("Daylight"),light);
            mat->SetScalarParameterValue(TEXT("Storm"),gust);
        }
        mat->SetVectorParameterValue(TEXT("KeyVector"),FLinearColor(sun.X,sun.Y,sun.Z));
    }
    const FLinearColor none(3000.f,3000.f,1.f);
    FLinearColor a=none,b=none,third=none;
    const bool gathering=Page==PrismUI::Editorial&&Slide>0;
    double first=DBL_MAX,second=DBL_MAX;
    auto anchor=[&](FVector p,float size){
        return FLinearColor((p.X-base.X)*.01,(p.Y-base.Y)*.01,1.f/size);
    };
    if(!SurveyGrid||!SurveyGrid->IsVisible()){
        for(int32 i=0;i<Members.Num();++i){
            const auto* agent=Members[i].Get();
            if(agent->IsHidden()||(gathering&&i>=3))continue;
            const auto p=agent->GetActorLocation();
            const auto d=FVector::DistSquared(eye,p);
            const auto foot=anchor(p,i<3?.584f:float(.714*agent->GetActorScale3D().Z));
            if(d<first){third=b;second=first;b=a;first=d;a=foot;}
            else if(d<second){third=b;second=d;b=foot;}
            else if(gathering)third=foot;
        }
    }
    SurveyIce->SetVectorParameterValue(TEXT("FootA"),a);
    SurveyIce->SetVectorParameterValue(TEXT("FootB"),b);
    SurveyIce->SetVectorParameterValue(TEXT("FootC"),Remote>=0?anchor(Pad,.811f):gathering?third:none);
}
