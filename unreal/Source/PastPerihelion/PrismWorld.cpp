// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "KeplerWing.h"
#include "PPIndexedSurface.h"
#include "PPShip.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/Paths.h"

namespace PrismWorld {
const FVector Space(0,0,265000);
const FVector Vault(0,0,105000);
const FName Levels[]={TEXT("P7None"),TEXT("P7Flight"),TEXT("P7Core"),TEXT("P7Landing"),TEXT("P7Backup"),TEXT("P8Clinic"),TEXT("P10Works")};
}
AActor* APrismPawn::Group(FVector where,AActor* parent){
    AActor* a=GetWorld()->SpawnActor<AActor>();
    auto* r=NewObject<USceneComponent>(a);
    a->AddInstanceComponent(r);a->SetRootComponent(r);r->SetMobility(EComponentMobility::Movable);r->RegisterComponent();
    if(parent)a->AttachToActor(parent,FAttachmentTransformRules::KeepRelativeTransform);
    a->SetActorRelativeLocation(where);a->SetActorEnableCollision(false);
    a->Tags.Add(PrismWorld::Levels[Scene]);StageObjects.Add(a);return a;
}
UMaterialInstanceDynamic* APrismPawn::Mat7(const TCHAR* key,FLinearColor color){
    const FName id(key);
    if(!Materials.Contains(id)){
        FString route=FString::Printf(TEXT("/Game/Prism/M_%s.M_%s"),key,key);
        Materials.Add(id,LoadObject<UMaterialInterface>(nullptr,*route));
    }
    auto* m=UMaterialInstanceDynamic::Create(Materials.FindRef(id).Get(),this);
    if(id==TEXT("Facet"))m->SetVectorParameterValue(TEXT("Pigment"),color);
    if(id==TEXT("Aurora"))m->SetVectorParameterValue(TEXT("Tint"),color);
    return m;
}
UStaticMeshComponent* APrismPawn::Solid(AActor* parent,FVector at,FVector size,UMaterialInterface* mat,bool sphere,FRotator turn){
    auto* c=NewObject<UStaticMeshComponent>(parent);
    parent->AddInstanceComponent(c);c->SetupAttachment(parent->GetRootComponent());
    c->SetStaticMesh(sphere?Globe.Get():Cube.Get());
    c->SetRelativeTransform(FTransform(turn,at,size/100.));
    c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    c->SetCanEverAffectNavigation(false);c->SetMaterial(0,mat);c->RegisterComponent();
    return c;
}
UPointLightComponent* APrismPawn::Lamp7(AActor* parent,FVector at,FLinearColor color,float intensity,float range){
    auto* c=NewObject<UPointLightComponent>(parent);parent->AddInstanceComponent(c);
    c->SetupAttachment(parent->GetRootComponent());c->SetRelativeLocation(at);
    c->SetCastShadows(false);c->SetLightColor(color);c->SetIntensity(intensity);c->SetAttenuationRadius(range);
    c->RegisterComponent();return c;
}
UProceduralMeshComponent* APrismPawn::Triangles(AActor* parent,UMaterialInterface* mat){
    auto* q=NewObject<UProceduralMeshComponent>(parent);parent->AddInstanceComponent(q);
    q->SetupAttachment(parent->GetRootComponent());q->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    q->SetCanEverAffectNavigation(false);q->SetCastShadow(false);if(mat)q->SetMaterial(0,mat);
    q->RegisterComponent();return q;
}
void APrismPawn::Filament(UProceduralMeshComponent* mesh,const TArray<FVector>& pts,FVector width,float radius,bool update){
    if(pts.Num()<2)return;
    TArray<FVector> points,normals;TArray<FVector2D> uv;TArray<int32> indices;
    TArray<FColor> tint;TArray<FProcMeshTangent> tangents;
    for(int32 i=0;i<pts.Num();++i){
        FVector a=pts[i],b=width*radius;
        if(width.IsNearlyZero())b=FVector::CrossProduct((pts[FMath::Min(i+1,pts.Num()-1)]-pts[FMath::Max(i-1,0)]).GetSafeNormal(),FVector::UpVector).GetSafeNormal()*radius;
        int32 j=points.Num();
        points.Add(a-b);points.Add(a+b);
        const float u=float(i)/(pts.Num()-1);
        uv.Add({u,0});uv.Add({u,1});normals.Add(FVector::UpVector);normals.Add(FVector::UpVector);
        if(i>0)indices.Append({j-2,j,j+1,j-2,j+1,j-1});
    }
    if(update&&mesh->GetNumSections()>0)mesh->UpdateMeshSection(0,points,normals,uv,tint,tangents);
    else mesh->CreateMeshSection(0,points,indices,normals,uv,tint,tangents,false);
}
void APrismPawn::Look(FVector eye,FVector target,float fov,float bank){
    FRotator rot=(target-eye).Rotation();rot.Roll=bank;
    Lens->SetWorldLocationAndRotation(eye,rot);
    Lens->SetFieldOfView(fov);
    LastEye=eye;
}
void APrismPawn::PrepareScene(int32 id){
    if(!Ship)return;
    if(Scene==id)return;
    if(Scene==6)RetireWorks();
    Scene=id;
    Lens->bOverrideAspectRatioAxisConstraint=id==4||id==5||id==6;
    if(id==4||id==5||id==6)Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    if(!Cube)Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!Globe)Globe=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Ship->SetActorTickEnabled(false);Ship->SetActorHiddenInGame(id!=3);
    if(Ship->Haze)Ship->Haze->SetVisibility(id==3);
    if(Ship->KeyLight)Ship->KeyLight->SetVisibility(id==3);
    if(Ship->RimLight)Ship->RimLight->SetVisibility(id==3);
    if(id==1&&!OrbitArt)BuildFlight();
    if(id==2&&!CoreArt)BuildCore();
    if(id==3&&!SiteArt)BuildTown();
    if(id==4&&!ReserveRoom)PrepareReserve();
    if(id==5&&!Clinic)BuildTriage();
    if(id==6)BuildWorks();
    for(AActor* a:StageObjects){
        if(!a)continue;
        const bool show=a->ActorHasTag(PrismWorld::Levels[id]);
        a->SetActorHiddenInGame(!show);
        TInlineComponentArray<UDirectionalLightComponent*> lights;
        a->GetComponents(lights);
        for(auto* light:lights)light->SetVisibility(show);
    }
    if(id==3)LastClock=-1;
    Lens->PostProcessBlendWeight=1;
    auto& pp=Lens->PostProcessSettings;
    pp.bOverride_BloomIntensity=true;pp.BloomIntensity=id==2?.71f:id==1?.41f:.19f;
    pp.bOverride_VignetteIntensity=true;pp.VignetteIntensity=id==2?.19f:.359f;
    pp.bOverride_AutoExposureBias=true;pp.AutoExposureBias=id==3?.31f:id==1?.13f:.0f;
    SceneTick(0);
}
void APrismPawn::SceneTick(float dt){
    switch(Scene){case 1:FlightTick(dt);break;case 2:CoreTick(dt);break;case 3:TownTick(dt);break;case 4:ReserveTick(dt);break;case 5:TriageTick(dt);break;case 6:WorksTick(dt);break;default:break;}
}
void APrismPawn::BuildFlight(){
    OrbitArt=Group(PrismWorld::Space);
    SpaceMat=Mat7(TEXT("Vacuum"));
    Solid(OrbitArt,{},FVector(5500000),SpaceMat,true)->SetCastShadow(false);
    auto* sun=NewObject<UDirectionalLightComponent>(OrbitArt);
    OrbitArt->AddInstanceComponent(sun);sun->SetupAttachment(OrbitArt->GetRootComponent());
    sun->SetRelativeRotation(FVector(.095,.936,-.429).Rotation());sun->SetIntensity(4.91f);
    sun->SetDynamicShadowDistanceMovableLight(127000.f);sun->SetLightColor({1,.841f,.748f});sun->RegisterComponent();
    auto* bounce=NewObject<UDirectionalLightComponent>(OrbitArt);
    OrbitArt->AddInstanceComponent(bounce);bounce->SetupAttachment(OrbitArt->GetRootComponent());
    bounce->SetRelativeRotation(FVector(-.28,-.64,.19).Rotation());bounce->SetIntensity(1.8f);
    bounce->SetLightColor({.247f,.53f,1});bounce->SetCastShadows(false);bounce->RegisterComponent();
    Satellite=Group({},OrbitArt);Disc=Mat7(TEXT("BlueMarble"));
    Solid(Satellite,{},FVector(348000),Disc,true)->SetCastShadow(false);
    GasGiant=Group(FVector(932000,600000,119000),OrbitArt);
    auto* jovian=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstLight/M_Jovian.M_Jovian"));
    auto* surface=Triangles(GasGiant,jovian);
    TArray<FVector> patch,normals;TArray<FVector2D> uv;TArray<int32> idx;
    for(int32 y=0;y<=2;++y)for(int32 x=0;x<=2;++x){
        int32 j=patch.Add({0.,(x-1.)*362000.,(1.-y)*362000.});
        normals.Add({-1.,0.,0.});uv.Add({.5*x,.5*y});
        if(x&&y)idx.Append({j-4,j-3,j,j-4,j,j-1});
    }
    surface->CreateMeshSection(0,patch,idx,normals,uv,TArray<FColor>(),{},false);
    Vessel=Group({},OrbitArt);
    VesselSkin=Ship->MountModel(Vessel,TEXT("ArkFlight"));
    PumpCover=Ship->MountModel(Vessel,TEXT("SitePumpFace"));
    PumpRupture=Ship->MountModel(Vessel,TEXT("SitePumpBreach"));
#if !PLATFORM_ANDROID && !(defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    VesselDetail=Ship->MountModel(Vessel,TEXT("SiteTrim"));
#endif
    for(int32 i=0;i<3;++i)for(int32 j=i+1;j<8;++j){
        auto* leaf=Ship->MountModel(Vessel,TEXT("SiteSail"));
        if(leaf){
            CoolingLeaves.Add(leaf);
            leaf->SetRelativeLocationAndRotation(KeplerWing::Root()+KeplerWing::FromRoot(i,j),KeplerWing::Roll(i));
        }
    }
    JetMat=Mat7(TEXT("Aurora"),FLinearColor(.034f,.391f,1.));
    TrimPods=Ship->MountModel(Vessel,TEXT("SiteRCS"));
    // A nozzle and its light share a ship-local centre and the exhaust
    // normal used by the force solver. No camera-facing offsets.
    auto flame=[&](const PP7::Prop::Socket& nozzle,UMaterialInterface* mat,bool main){
        const FVector end(nozzle.X*100.,nozzle.Y*100.,nozzle.Z*100.);
        const FVector jet(nozzle.Ex,nozzle.Ey,nozzle.Ez);
        const double r=nozzle.Radius*100.;
        const FQuat frame=jet.ToOrientationQuat();
        for(int32 k=0;k<4;++k){
            auto* ribbon=Triangles(Vessel,mat);
            if(main)Jets.Add(ribbon);else TrimJets.Add(ribbon);
            ribbon->SetRelativeLocationAndRotation(end,frame);
            const double a=k*PI*.25;
            const FVector lateral(0,FMath::Cos(a),FMath::Sin(a));
            TArray<FVector> vertices,normals;TArray<FVector2D> mapping;TArray<int32> faces;
            for(double t:{0.,.047,.154,.48,1.}){
                const double spread=(main?.97:.99)+(main?.74:1.93)*FMath::Sqrt(t);
                for(int sign:{-1,1}){
                    vertices.Add(FVector(t*r*(main?10.8:20.7),0.,0.)+lateral*(r*spread*sign));
                    normals.Add(FVector::CrossProduct(FVector::ForwardVector,lateral));
                    mapping.Add({t,sign<0?0.:1.});
                }
                int endIndex=vertices.Num()-2;
                if(endIndex)faces.Append({endIndex-2,endIndex,endIndex+1,endIndex-2,endIndex+1,endIndex-1});
            }
            ribbon->CreateMeshSection(0,vertices,faces,normals,mapping,TArray<FColor>(),{},false);
            ribbon->SetVisibility(false);
        }
    };
    for(const auto& nozzle:PP7::Prop::Main)flame(nozzle,JetMat,true);
    for(const auto& nozzle:PP7::Prop::Trim){
        auto* colour=Mat7(TEXT("Aurora"),FLinearColor(.162f,.656f,1.f));
        TrimFlame.Add(colour);flame(nozzle,colour,false);
        const FVector at(nozzle.X,nozzle.Y,nozzle.Z),axis(nozzle.Ex,nozzle.Ey,nozzle.Ez);
        auto* lamp=Lamp7(Vessel,100.*(at+axis*1.87),{.29f,.73f,1.f},0.f,1670.f);
        lamp->SetVisibility(false);TrimLamps.Add(lamp);
    }
    Backlight=Lamp7(Vessel,{-26800,0,0},{.19f,.68f,1.f},0.f,8700);
    // Each body has its own approach vector. There is no scrolling shell of painted stars.
    FRandomStream rng(762);
    for(int32 i=0;i<16;++i){
        AActor* rock=Group({},OrbitArt);
        Ship->MountModel(rock,TEXT("Bolide"));Stones.Add(rock);
        rock->SetActorScale3D(FVector(rng.FRandRange(.274f,1.39f)));
    }
}
void APrismPawn::FlightTick(float dt){
    if(!OrbitArt)return;
    const bool after=J.PhaseId==PP7::LastBurn||J.PhaseId==PP7::Safing;
    const double f=PhaseAge;
    const FVector origin=PrismWorld::Space;
    const bool checklist=J.PhaseId==PP7::Checklist;
    GasGiant->SetActorHiddenInGame(!after);
    Disc->SetScalarParameterValue(TEXT("Spin"),.0047f*float(f));
    Disc->SetScalarParameterValue(TEXT("Eos"),after?1.f:0.f);
    Satellite->SetActorRelativeLocation(after?FVector(952000,-57000,-212000):checklist?FVector(743000,546000,-242000):
        FVector(894000,276000,-193000));
    const bool dead=J.PhaseId==PP7::Safing;
    if(DriveCondition!=int32(dead)){
        // The hull film takes the port cover and the eighteen panels with
        // it. A later cockpit cut, load or chapter restart must agree.
        DriveCondition=int32(dead);
        if(PumpCover)PumpCover->SetVisibility(!dead);
        if(PumpRupture)PumpRupture->SetVisibility(dead);
        for(auto& leaf:CoolingLeaves)leaf->SetVisibility(!dead);
        for(auto& jet:Jets)jet->SetVisibility(!dead);
        if(VesselSkin)VesselSkin->SetMeshSectionVisible(7,!dead);
        if(VesselDetail)VesselDetail->SetMeshSectionVisible(7,!dead);
        UE_LOG(LogTemp,Display,TEXT("KEPLER_DRIVE open=%d leaves=%d"),DriveCondition,dead?0:CoolingLeaves.Num());
    }
    const float accel=J.IsFlight()&&!J.Attempt?J.Throttle:0.f;
    JetMat->SetScalarParameterValue(TEXT("Gain"),accel*4.31f*(.972f+.027f*FMath::Sin(PhaseAge*27.4f)));
    Backlight->SetIntensity(4.29e6f*accel);
    Backlight->SetVisibility(accel>.006f);
    for(int32 i=0;i<Jets.Num();++i){
        Jets[i]->SetVisibility(accel>.006f);
        Jets[i]->SetRelativeScale3D({.037+accel*(.96+.048*FMath::Sin(f*7.7+i/4)),1.,1.});
    }
    for(int32 i=0;i<PP7::Prop::Count;++i){
        const float duty=J.IsFlight()&&!J.Attempt?J.Rigid.Valve[i]:0.f;
        const bool lit=duty>.009f;
        const float length=FMath::Sqrt(duty);
        TrimFlame[i]->SetScalarParameterValue(TEXT("Gain"),lit?5.94f*length:0.f);
        TrimLamps[i]->SetIntensity(815000.f*duty);TrimLamps[i]->SetVisibility(lit);
        for(int32 k=0;k<4;++k){
            auto& mesh=TrimJets[i*4+k];
            mesh->SetVisibility(lit);
            if(lit)mesh->SetRelativeScale3D({.041+length*(.971+.025*FMath::Sin(f*16.4+i)),.75+.25*length,.75+.25*length});
        }
    }
    for(int32 i=0;i<Stones.Num();++i){
        auto* rock=Stones[i].Get();rock->SetActorHiddenInGame(!after||dead);
        if(!after||dead)continue;
        const double x=121000.-FMath::Fmod(6117.*f+12417.*i,169000.);
        const double y=(i%2?-1.:1.)*(10800.+FMath::Fmod(i*7717.,31500.))+.113*x;
        rock->SetActorRelativeLocation({x,y,FMath::Sin(i*1.27)*25050.});
        rock->SetActorRelativeRotation(FRotator(f*5.+i*47.,i*43.,-f*3.7));
    }
    // Track a freely translating centre of mass. Rebase distant travel
    // into the moving orbital frame rather than clamping the ship's motion.
    const FVector pivot(100.*PP7::Prop::Cog,0.,0.);
    const auto& position=J.Rigid.Position;
    const FVector travel=J.IsFlight()?FVector(position.X,position.Y,position.Z)*100.:FVector::ZeroVector;
    const FVector local=travel.SizeSquared()<1.e10?travel:travel.GetSafeNormal()*100000.;
    const FVector centre=origin+pivot+local;
    // The unpowered hulk inherits the damaged roll from the last shot.
    const FQuat pose=FRotator(J.Pitch,J.Yaw,dead?-.431f*f:J.Bank).Quaternion();
    Vessel->SetActorLocationAndRotation(centre-pose.RotateVector(pivot),pose);
    if(J.IsFlight()){
        const float toward=PilotPlan?1.f:0.f;
        if(!Page)PilotElevation+=(toward-PilotElevation)*(1.f-FMath::Exp(-3.88f*dt));
        // At 71 degrees the high aft leaves hide most of the yaw exhaust.
        // This oblique view leaves both plume axes visible through a turn.
        const double elevation=.426+PilotElevation*.545;
        const double range=89800.+32500.*PilotElevation+980.*accel;
        const FVector target=centre+FVector(-5500.+4200.*PilotElevation,0.,-1200.*(1.-PilotElevation));
        const FVector eye=centre+FVector(-range*FMath::Cos(elevation),0.,range*FMath::Sin(elevation));
        Look(eye,target,54.f+2.2f*accel);
    }else if(checklist){
        const double a=-2.146+.194*FMath::Sin(f*.129);
        Look(centre+FVector(FMath::Cos(a)*69900,FMath::Sin(a)*69900,21900+2480*FMath::Sin(.197*f)),
             centre+FVector(8200,-6840,1610),65.4f,-7.8f);
    }else{
        // Show the impact drift without any live jets.
        const double a=dead?-1.928:-2.231-.214*FMath::Sin(.071*f);
        Look(centre+FVector(FMath::Cos(a)*89600,FMath::Sin(a)*89600,18900.+(dead?0.:530.*FMath::Sin(f*.241))),
            centre+FVector(12000,-7900,-1200),64.1f,dead?7.61f:-5.2f);
    }
}


namespace PrismWorld{
struct FacetBatch{
    TArray<FVector> Vertices,Normals;TArray<int32> Tri;
    TArray<FVector2D> UV;
};
}
UProceduralMeshComponent* APrismPawn::Piece(AActor* parent,const FString& name,FVector offset,float angle){
    auto* q=Triangles(parent);
    q->SetRelativeLocationAndRotation(offset,FRotator(0,angle,0));
    TArray<uint8> data;
    const FString path=FPaths::ProjectContentDir()/TEXT("Geometry")/(TEXT("Prism")+name+TEXT(".pmesh"));
    if(!FFileHelper::LoadFileToArray(data,*path)||data.Num()<8||FMemory::Memcmp(data.GetData(),"PPX7",4)!=0){
        UE_LOG(LogTemp,Error,TEXT("PRISM_MESH missing %s"),*name);return q;
    }
    uint32 count=0;FMemory::Memcpy(&count,data.GetData()+4,4);
    if(count>190000||(8+count*46)!=uint32(data.Num()))return q;
    PrismWorld::FacetBatch batch[14];FPPIndexedSurface cache(int32(count)+1);
    for(int32 j=8;j<data.Num();j+=46){
        uint8 key=data[j];
        if(key>=14)continue;
        auto& b=batch[key];
        for(int32 k=0;k<3;k++){
            const uint8* u=data.GetData()+j+1+k*15;
            float xyz[3];FMemory::Memcpy(xyz,u,12);
            FVector p(xyz[0],xyz[1],xyz[2]);
            const auto normal=FVector(int8(u[12]),int8(u[13]),int8(u[14])).GetSafeNormal();
            if(cache.Emit(key,p,normal,b.Vertices,b.Normals,b.Tri))b.UV.Add({p.X/100.,p.Z/100.});
        }
    }
    cache.Report(*name);
    int32 section=0;
    for(int32 k=0;k<14;k++)if(!batch[k].Vertices.IsEmpty()){
        auto& b=batch[k];
        q->CreateMeshSection(section,b.Vertices,b.Tri,b.Normals,b.UV,TArray<FColor>(),{},false);
        q->SetMaterial(section++,Facets[k]);
    }
    return q;
}
FVector APrismPawn::PortalPosition(int32 i)const{
    return FRotator(0.,30.+60.*i,0.).RotateVector({0,1330,0});
}
bool APrismPawn::AtGate()const{
    if(!PP7::ValidGate(Gate)||Body.SizeSquared()<1100.*1100.)return false;
    auto v=PortalPosition(Gate);
    return (Body-FVector2D(v.X,v.Y)).SizeSquared()<251.*251.;
}
void APrismPawn::BuildCore(){
    CoreArt=Group(PrismWorld::Vault);
    SkyGlass=Mat7(TEXT("Vacuum"));SkyGlass->SetScalarParameterValue(TEXT("Domain"),1);
    Solid(CoreArt,{},FVector(140000),SkyGlass,true)->SetCastShadow(false);
    static const FLinearColor pigment[]={
        {.857f,.92f,.976f},{.024f,.036f,.065f},{.83f,.861f,.93f},{.91f,.468f,.149f},{.806f,.914f,.973f},
        {.479f,.19f,1},{.027f,.762f,1},{1,.343f,.067f},{.92f,.99f,1},{1,.071f,.019f},{.027f,.057f,.136f},
        {.31f,.516f,.791f},{.682f,.728f,.888f},{.173f,.203f,.267f}};
    for(int32 i=0;i<14;++i){
        auto* mat=Mat7(TEXT("Facet"),pigment[i]);
        const bool coated=i==4||i>=11;
        mat->SetScalarParameterValue(TEXT("Metal"),i==2||i==3?.78f:i==0?.074f:.267f);
        mat->SetScalarParameterValue(TEXT("Rough"),i==0?.292f:i==13?.49f:.19f);
        mat->SetScalarParameterValue(TEXT("Shift"),coated?(i==4?.287f:i==13?.138f:.876f):i==2?.166f:.0f);
        mat->SetScalarParameterValue(TEXT("Radiance"),i>=5&&i<=9?2.6f:i==0?.154f:.016f);
        if(Handheld){
            const bool white=i==0||i==2||i==4||i>=11;
            if(white){
                mat->SetScalarParameterValue(TEXT("Shift"),coated?.31f:.061f);
                mat->SetScalarParameterValue(TEXT("Radiance"),i==13?.39f:i==4?.59f:.53f);
            }else if(i==1||i==10)mat->SetScalarParameterValue(TEXT("Radiance"),.71f);
        }
        Facets.Add(mat);
    }
    Piece(CoreArt,TEXT("Dais"));
    Piece(CoreArt,TEXT("Throne"));
    Crown=Piece(CoreArt,TEXT("Diadem"));
    Avatar=Piece(CoreArt,TEXT("Emissary"));
    Avatar->SetRelativeScale3D(FVector(.582));
    for(int32 i=0;i<6;++i){
        FVector at=PortalPosition(i);float yaw=30.f+i*60.f;
        Bridges.Add(Piece(CoreArt,TEXT("Path"),{},yaw));
        Doors.Add(Piece(CoreArt,TEXT("Portal"),at,yaw));
        Hearts.Add(Piece(CoreArt,TEXT("Gateheart"),at,yaw));
        GuideLights.Add(Lamp7(CoreArt,at*.843+FVector(0,0,261),{.193f,.57f,1},9710,730));
    }
    for(int32 i=0;i<23;++i){
        float angle=360.f*i/23.f;
        FVector pos=FRotator(0,angle,0).RotateVector({0,2590.+FMath::Cos(angle)*364.,418.*FMath::Sin(3.64*i)});
        auto* crystal=Piece(CoreArt,TEXT("Pylon"),pos,angle*.81f);
        crystal->SetRelativeScale3D({.917,1.,1.3+.714*FMath::Cos(i*.471)});
        Crystals.Add(crystal);
    }
    auto* sun=NewObject<UDirectionalLightComponent>(CoreArt);
    CoreArt->AddInstanceComponent(sun);sun->SetupAttachment(CoreArt->GetRootComponent());
    sun->SetRelativeRotation(FRotator(-48.,44.,0.));sun->SetIntensity(2.98f);sun->SetCastShadows(false);
    sun->SetLightColor({1.,.928f,.859f});sun->RegisterComponent();
    Lamp7(CoreArt,{124,42,246},{.247f,.761f,1.f},9711,1690);
    Lamp7(CoreArt,{-175,-43,178},{.963f,.38f,.46f},4872,1290);
    auto orbit=[&](AActor* group,float radius,float width,int32 n,UMaterialInterface* m){
        for(int32 i=0;i<n;++i){
            const auto rot=FRotator(0,360.f*i/n,180.f*i/n).Quaternion();
            TArray<FVector> arc;
            for(int32 j=0;j<=64;++j){
                const double a=UE_DOUBLE_PI*j/32.;
                arc.Add(rot.RotateVector(radius*FVector(FMath::Cos(a),FMath::Sin(a),0.)));
            }
            Filament(Triangles(group,m),arc,rot.RotateVector(FVector::UpVector),width,false);
        }
    };
    Sparks=Group({},CoreArt);
    FRandomStream stream(931);
    for(int32 i=0;i<137;++i){
        auto* point=Solid(Sparks,{stream.FRandRange(-1170,1170),stream.FRandRange(-1120,1120),stream.FRandRange(41,714)},
            FVector(.781,.781,stream.FRandRange(1.63f,14.2f)),Facets[i%3?8:6]);
        point->SetCastShadow(false);
    }
    CompanionLight=Group({-176.,-20.,173.},CoreArt);
    auto* glow=Mat7(TEXT("Aurora"),FLinearColor(1,.419f,.127f));
    glow->SetScalarParameterValue(TEXT("Gain"),3.27f);glow->SetScalarParameterValue(TEXT("Ribbon"),1.f);
    orbit(CompanionLight,25,1.19f,5,glow);
    Solid(CompanionLight,{},FVector(15.,15.,34.),Facets[7],false,FRotator(31,47,38));
    Lamp7(CompanionLight,{},FLinearColor(1,.463f,.18f),1070.f,312.f);
    CompanionLight->SetActorHiddenInGame(true);
}
void APrismPawn::CoreTick(float dt){
    namespace P=PP7;
    const auto& s=J.S;
    const float t=PhaseAge;
    const float recovery=float(P::Bits(s.Attuned))/6.f;
    SkyGlass->SetScalarParameterValue(TEXT("LightLevel"),.123f+.877f*recovery);
    const float floor=Handheld?.564f:.32f;
    for(int32 i=0;i<Facets.Num();++i)Facets[i]->SetScalarParameterValue(TEXT("LightLevel"),i==9?1.f:floor+(1.f-floor)*recovery);
    CompanionLight->SetActorHiddenInGame(!s.Lina);
    CompanionLight->SetActorRelativeRotation(FRotator(t*41,t*21,27));
    CompanionLight->SetActorRelativeLocation(FVector(-176*FMath::Cos(t*.37),117*FMath::Sin(t*.37),181+13*FMath::Cos(t*1.52)));
    Sparks->SetActorRelativeRotation(FRotator(0.,t*1.71,0.));
    Sparks->SetActorRelativeLocation({0,0,47*FMath::Sin(t*.43)});
    for(int32 i=0;i<6;++i){
        bool done=s.Has(i),ready=!done&&s.LinkReady(i)==P::Accepted;
        const bool chosen=Gate==i;
        const float energy=done?1.f:ready?.79f:.34f;
        const double height=done?0.:(ready?-.4:-62.)+(chosen?2.9:1.2)*FMath::Sin(t*.9+i);
        const FVector place=PortalPosition(i);
        auto* door=Doors[i].Get();auto* iris=Hearts[i].Get();
        const int32 bound=done?6:ready?7:9;
        if(iris->GetNumMaterials()>0){
            for(int32 j=0;j<iris->GetNumMaterials();++j){
                UMaterialInterface* paint=Facets[bound];
                if(iris->GetMaterial(j)!=paint)iris->SetMaterial(j,paint);
            }
        }
        Bridges[i]->SetRelativeLocation({0.,0.,height*.171});
        door->SetRelativeLocation(place+FVector(0.,0.,height));
        iris->SetRelativeLocation(place+FVector(0.,0.,height+9.*FMath::Sin(2.*t+i)));
        iris->SetRelativeScale3D({.976,1.,energy});
        auto* lamp=GuideLights[i].Get();
        lamp->SetLightColor(done?FLinearColor(.12f,.62f,1.f):ready?FLinearColor(1.f,.518f,.099f):FLinearColor(1.f,.048f,.013f));
        lamp->SetIntensity((chosen?53700.f:25810.f)*(1.f+.193f*FMath::Sin(4.f*t+i)));
    }
    auto p=PortalPosition(Gate);const FVector2D dir=FVector2D(p.X,p.Y).GetSafeNormal();
    bool controlled=!Page&&ControlAxis.SizeSquared()>.003;
    if(!Page&&PathPhase<0){
        PathPhase+=dt;
        if(PathPhase>=0){Go(PP7::Field);Selected=-1;Pace=0;MapZoom=1;CameraCenter=Center=FVector2D(0,-8200);Stamp();return;}
    }
    FVector2D before=Body;
    if(controlled){
        MoveToGate=false;ReachGate=false;
        const FVector2D right(-FMath::Sin(ViewYaw),FMath::Cos(ViewYaw)),front(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw));
        Body+=(right*ControlAxis.X+front*ControlAxis.Y).GetSafeNormal()*dt*428.;
    }else if(MoveToGate&&!Page&&PathPhase>=0){
        const double dist=Body.Size(),dot=dir|Body.GetSafeNormal();
        if(dist>320&&dot<.962)Body=Body.GetSafeNormal()*FMath::Max(238.,dist-dt*539.);
        else if(dot<.992){
            const double desired=FMath::Atan2(dir.Y,dir.X)*180./UE_DOUBLE_PI;
            const double current=FMath::Atan2(Body.Y,Body.X)*180./UE_DOUBLE_PI;
            const double a=FMath::FixedTurn(current,desired,dt*144.);
            Body=FVector2D(236,0).GetRotated(a);
        }else{
            Body=FMath::Vector2DInterpConstantTo(Body,dir*1194.,dt,548.f);
        }
    }
    if(Body.Size()<143.)Body=(Body.IsNearlyZero()?FVector2D(0,-1):Body.GetSafeNormal())*144.;
    double far=0;int32 nearest=0;FVector2D beam(0,1);
    for(int32 i=0;i<6;++i){
        auto pp=PortalPosition(i);
        FVector2D v=FVector2D(pp.X,pp.Y).GetSafeNormal();
        double dot=v|Body.GetSafeNormal();
        if(dot>far){far=dot;nearest=i;beam=v;}
    }
    if(Body.Size()>426.){
        FVector2D side(-beam.Y,beam.X);
        Body=beam*FMath::Clamp(beam|Body,409.,1231.)+side*FMath::Clamp(side|Body,-76.,76.);
        if(controlled)Gate=nearest;
    }
    auto travel=Body-before;
    if(travel.SizeSquared()>.02){
        StepClock+=float(travel.Size())*.0234f;
        AvatarYaw=FMath::FixedTurn(AvatarYaw,float(FMath::RadiansToDegrees(FMath::Atan2(travel.Y,travel.X)))+90.f,dt*294.f);
    }
    const bool near=AtGate();
    if(near&&!Page&&!ReachGate&&MoveToGate&&PathPhase>=0){
        ReachGate=true;MoveToGate=false;
        if(s.LinkReady(Gate)==P::Accepted)Open(PrismUI::Router);
        else if(s.Has(Gate))Tell(PP_WORD("该通道已上线","Link online"));
        else Feedback(s.LinkReady(Gate));
    }else if(!near)ReachGate=false;
    const float glide=21.f+3.1f*FMath::Sin(t*1.823f)+2.f*FMath::Sin(StepClock);
    const double goalYaw=FMath::Atan2(dir.Y,dir.X);
    if(MoveToGate||Body.Size()>421||ReachGate){
        ViewYaw+=float(FMath::UnwindRadians(goalYaw-ViewYaw))*FMath::Min(dt*4.7f,1.f);
    }
    const FVector direction(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw),0);
    const FVector center=FVector(Body.X,Body.Y,glide+118.);
    const double view=FMath::RadiansToDegrees(ViewYaw)+90.;
    const double lean=FMath::Clamp(FMath::UnwindDegrees(double(AvatarYaw)-view),-10.,10.);
    Avatar->SetRelativeLocationAndRotation(center,FRotator(21.*t+StepClock*.63,view+.7*lean,6.*FMath::Sin(1.42*t)));
    Crown->SetRelativeLocationAndRotation(center,FRotator(21.,-37.*t-StepClock*1.47,9.*FMath::Cos(t)));
    Crown->SetRelativeScale3D(FVector(.582));
    const FVector focus=PrismWorld::Vault+center;
    FVector eye=focus-direction*(Body.Size()<416?412.:361.)+FVector(0,0,Body.Size()<416?179.:128.);
    if(FVector::Dist2D(eye,PrismWorld::Vault)<157.)eye.Z+=264.;
    Look(eye,focus+direction*196.+FVector(0,0,31.),76.7f);
}
