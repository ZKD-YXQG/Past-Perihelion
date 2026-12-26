// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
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
const FName Levels[]={TEXT("P7None"),TEXT("P7Flight"),TEXT("P7Core"),TEXT("P7Landing"),TEXT("P7Backup")};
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
    Scene=id;
    Lens->bOverrideAspectRatioAxisConstraint=id==4;
    if(id==4)Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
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
    switch(Scene){case 1:FlightTick(dt);break;case 2:CoreTick(dt);break;case 3:TownTick(dt);break;case 4:ReserveTick(dt);break;default:break;}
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
    Ship->MountModel(Vessel,TEXT("ArkFlight"));
#if !PLATFORM_ANDROID && !(defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    Ship->MountModel(Vessel,TEXT("SiteTrim"));
#endif
    for(int32 i=0;i<3;++i)for(int32 j=i+1;j<8;++j){
        auto* leaf=Ship->MountModel(Vessel,TEXT("SiteSail"));
        if(leaf){
            leaf->SetRelativeLocation({-14920.+1850*i-675*j,-4260.-1320*j,2270.+310*j});
            leaf->SetRelativeRotation(FRotator(0,0,13.22));
        }
    }
    JetMat=Mat7(TEXT("Aurora"),FLinearColor(.034f,.391f,1.));
    struct FEngineRing {double X,Y,Z,W;};
    const FEngineRing engines[]={{-25000,0,1360,1990},{-24650,0,-1810,1460},{-24100,-3930,970,1550},
        {-24100,3930,970,1550},{-23330,-2860,-1910,1030},{-23330,2860,-1910,1030}};
    for(auto bell:engines){
        FVector base(bell.X,bell.Y,bell.Z);
        for(int32 j=0;j<4;j++){
            auto* mesh=Triangles(Vessel,JetMat);Jets.Add(mesh);
            mesh->SetRelativeLocation(base);
            double theta=j*PI*.25;
            Filament(mesh,{FVector(100,0,0),FVector(-bell.W*10.,0,0)},FVector(0,FMath::Cos(theta),FMath::Sin(theta)),float(bell.W)*1.23f,false);
        }
    }
    Backlight=Lamp7(Vessel,{-26800,0,0},{.19f,.68f,1.f},8600000,8700);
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
    float accel=J.IsFlight()?J.Throttle:checklist?.147f:dead?0.f:.624f;
    JetMat->SetScalarParameterValue(TEXT("Gain"),accel*4.31f*(.96f+.039f*FMath::Sin(PhaseAge*27.4f)));
    Backlight->SetIntensity(3.98e6f*accel);
    for(int32 i=0;i<Jets.Num();++i){
        Jets[i]->SetRelativeScale3D({.064+accel*(.96+.068*FMath::Sin(f*7.7+i/4)),1.,1.});
    }
    for(int32 i=0;i<Stones.Num();++i){
        auto* rock=Stones[i].Get();rock->SetActorHiddenInGame(!after||dead);
        if(!after||dead)continue;
        const double x=121000.-FMath::Fmod(6117.*f+12417.*i,169000.);
        const double y=(i%2?-1.:1.)*(10800.+FMath::Fmod(i*7717.,31500.))+.113*x;
        rock->SetActorRelativeLocation({x,y,FMath::Sin(i*1.27)*25050.});
        rock->SetActorRelativeRotation(FRotator(f*5.+i*47.,i*43.,-f*3.7));
    }
    const double travel=11500.*std::tanh(J.Distance*.096);
    const FVector centre=origin+FVector(travel,J.Yaw*317.,J.Pitch*221.);
    Vessel->SetActorLocationAndRotation(centre,FRotator(J.Pitch,J.Yaw,dead?11.+2.*f:J.Bank));
    if(J.IsFlight()){
        const FVector target=centre+FVector(10900,0.,3280.);
        const FVector eye=centre+FVector(-78600.-2100*accel,5260.+J.Yaw*339.,17360.-J.Pitch*211.+145*FMath::Sin(f*.343));
        Look(eye,target,57.f+4.f*accel,J.Bank*.135f);
    }else if(checklist){
        const double a=-2.146+.194*FMath::Sin(f*.129);
        Look(centre+FVector(FMath::Cos(a)*69900,FMath::Sin(a)*69900,21900+2480*FMath::Sin(.197*f)),
             centre+FVector(8200,-6840,1610),65.4f,-7.8f);
    }else{
        const double a=-2.231-.347*FMath::Sin(.071*f);
        Look(centre+FVector(FMath::Cos(a)*72400,FMath::Sin(a)*72400,9210.+490.*FMath::Sin(f*.241)),
            centre+FVector(16800,-7690,-3100),58.6f,dead?7.61f:-5.2f);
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
    Kernel=Piece(CoreArt,TEXT("Keeper"));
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
    DataChart=Group({0.,0.,188.},CoreArt);
    Beam=Mat7(TEXT("Aurora"),{.064f,.78f,1.f});Beam->SetScalarParameterValue(TEXT("Ribbon"),1.f);
    Beam->SetScalarParameterValue(TEXT("Gain"),1.42f);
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
    // The red end of the track always points to the same sector as the HUD.
    orbit(DataChart,106.f,.228f,2,Beam);
    for(int32 j=0;j<28;++j){
        const double a=.094*j;
        const double r=99.+j*1.94;
        const FVector at(r*FMath::Sin(a),-27.-7.*FMath::Sin(2.*a),r*FMath::Cos(a));
        Solid(DataChart,at,FVector(j==0?4.12:(j%5==0?2.31:.93)),Facets[j<3?9:7],false,FRotator(.0,27.,-j*5.4));
    }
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
    const bool busy=J.PhaseId==P::AwakeCore;
    const auto& s=J.S;
    const float t=PhaseAge;
    const float recovery=busy?1.f:float(P::Bits(s.Attuned))/6.f;
    SkyGlass->SetScalarParameterValue(TEXT("LightLevel"),busy?1.f:.123f+.877f*recovery);
    const float floor=Handheld?.564f:.32f;
    for(int32 i=0;i<Facets.Num();++i)Facets[i]->SetScalarParameterValue(TEXT("LightLevel"),i==9?1.f:floor+(1.f-floor)*recovery);
    Kernel->SetVisibility(busy);Avatar->SetVisibility(!busy);
    DataChart->SetActorHiddenInGame(!busy);
    if(busy){
        const FVector origin(0.,0.,188.+5.1*FMath::Sin(t*.813));
        Kernel->SetRelativeLocationAndRotation(origin,FRotator(17.f*t,2.f+9.f*FMath::Sin(.337f*t),6.f*FMath::Cos(.44f*t)));
        Crown->SetRelativeLocationAndRotation(origin,FRotator(14.f+9.f*FMath::Sin(.411f*t),-23.f*t,5.f));
        Crown->SetRelativeScale3D(FVector(1.));
        const int sector=P::RadarOrder[FMath::Clamp(J.Disarmed,0,3)];
        DataChart->SetActorRelativeLocation(origin);
        DataChart->SetActorRelativeRotation(FRotator(120.*sector,0.,4.*FMath::Cos(t)));
        const double swell=1.09+.064*FMath::Cos(3.4*t);
        DataChart->SetActorRelativeScale3D(FVector(swell));
    }
    CompanionLight->SetActorHiddenInGame(busy||!s.Lina);
    CompanionLight->SetActorRelativeRotation(FRotator(t*41,t*21,27));
    CompanionLight->SetActorRelativeLocation(FVector(-176*FMath::Cos(t*.37),117*FMath::Sin(t*.37),181+13*FMath::Cos(t*1.52)));
    Sparks->SetActorRelativeRotation(FRotator(0.,t*1.71,0.));
    Sparks->SetActorRelativeLocation({0,0,47*FMath::Sin(t*.43)});
    for(int32 i=0;i<6;++i){
        bool done=busy||s.Has(i),ready=!done&&s.LinkReady(i)==P::Accepted;
        const bool chosen=Gate==i&&!busy;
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
    if(busy){
        const double theta=-1.62+.286*FMath::Sin(t*.337);
        Look(PrismWorld::Vault+FVector(508.*FMath::Cos(theta),508.*FMath::Sin(theta),189.+21.*FMath::Cos(t*.797)),
            PrismWorld::Vault+FVector(0,0,168.),60.3f);return;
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
