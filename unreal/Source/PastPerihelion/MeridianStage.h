// SPDX-License-Identifier: MIT
#pragma once
#include "PrismPawn.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "MeridianText.h"

namespace M11Art {
using Proc=UProceduralMeshComponent;
using Ink=UMaterialInstanceDynamic;
using V=FVector;
using UV=FVector2D;
using Rot=FRotator;
using RGB=FLinearColor;
inline V Pos(M11::Point p){return {p.X,p.Y,p.Z};}
inline double Radians(double degrees){return degrees*(UE_DOUBLE_PI/180.);}
inline double Degrees(double angle){return angle*(180./UE_DOUBLE_PI);}
inline V Normal(double lat,double lon){
    const double a=Radians(lat),b=Radians(lon);
    return {FMath::Cos(a)*FMath::Cos(b),-FMath::Cos(a)*FMath::Sin(b),FMath::Sin(a)};
}
inline V Normal(int i){return Normal(M11::Atlas[i].Latitude,M11::Atlas[i].Longitude);}
inline float Blend(float x,float a,float b){return M11::Ramp((x-a)/(b-a));}
inline RGB Color(V v){return RGB(float(v.X),float(v.Y),float(v.Z));}
struct Part {
    int First=0,Num=0,Begin=0,Faces=0;
    V Origin=V::ZeroVector;
};
struct Hull {
    TArray<V> P,N;
    TArray<int32> Faces;
    TArray<UV> Tile,Finish,Metal;
    TArray<FColor> Pigment;
    void Send(Proc* mesh,bool shadows=false,bool update=false);
    void Quad(V a,V b,V c,V d,float strength=1.f,float phase=0.f);
};
struct Rig {
    TArray<V> Points,Normals;
    TArray<UV> Tile,Coat,Metal;
    TArray<FColor> Tint;
    TArray<int32> Indices;
    TMap<FName,Part> Library;
    bool Load();
    void Stamp(Hull& out,const TCHAR* key,V at=V::ZeroVector,Rot face=Rot::ZeroRotator,V scale=V::OneVector,float shade=1.f)const;
    V Socket(const TCHAR* key)const;
};
struct Loc {
    V P;
    float Size;
    int Family;
};
}
struct FMeridianStage {
    using V=FVector;
    using UV=FVector2D;
    using Proc=UProceduralMeshComponent;
    using Ink=UMaterialInstanceDynamic;
    using Rot=FRotator;
    using RGB=FLinearColor;
    APrismPawn& Q;
    M11Art::Rig Models;
    AActor *Sky=nullptr,*Liner=nullptr,*Port=nullptr,*Platform=nullptr;
    UStaticMeshComponent *Heaven=nullptr,*Cirrus=nullptr;
    Ink* CloudDeck=nullptr;
    UDirectionalLightComponent *Key=nullptr,*SkyLight=nullptr;
    Ink *Evergreen=nullptr,*Leaf=nullptr,*Rush=nullptr;
    Ink *Firmament=nullptr,*Survey=nullptr,*Paint=nullptr,*Earth=nullptr,*Ocean=nullptr;
    Ink *Exhaust=nullptr,*Lift=nullptr,*Cloud=nullptr,*Signal=nullptr,*Powder=nullptr,*Ring=nullptr;
    Proc *Scope=nullptr,*Frame=nullptr,*Civic=nullptr,*Runner=nullptr;
    Proc *Duct[2]={},*Fan[2]={},*Wheel[6]={};
    Proc *SkyPlumes=nullptr,*Flare=nullptr,*Rime=nullptr,*Stream=nullptr,*Spray=nullptr,*Pulse=nullptr;
    Proc *Stand[4]={},*Prop[4]={},*Splice[2]={},*Heat[2]={};
    Proc* Tugs[2]={};
    UStaticMeshComponent* Ropes[8]={};
    TArray<TPair<Proc*,V>> Beacons;
    TArray<Proc*> Turbines;
    TArray<TPair<int,Proc*>> Rigging;
    TArray<M11Art::Loc> Shrubs;
    TArray<Proc*> Shoals;
    int32 Region=-9,Vehicle=-1,Last=-1,PlantX=-99,PlantY=-99,Order=-1;
    float Time=0,SignalAge=0;
    bool Ready=false;
    double Fov=69.;
    V CameraOrigin=V::ZeroVector,Skylight=V::ZeroVector,Position=V::ZeroVector;
    Rot LookAt=Rot::ZeroRotator;
    explicit FMeridianStage(APrismPawn& pawn):Q(pawn){}
    void Setup();
    void Destroy();
    void Retire(AActor*& root);
    Ink* Make(const TCHAR* key);
    Proc* Place(AActor* parent,const TCHAR* key,V at=V::ZeroVector,Rot orientation=Rot::ZeroRotator,
        V scale=V::OneVector,bool shadow=true);
    void Drawing(float dt);
    void Site(int id);
    void Shore();
    void Foliage();
    void Wood();
    void Occupy(int craft);
    void VehicleScene(float dt);
    void DriveFX();
    void ResetClock();
    void Flight();
    void Transport(float dt);
    void LiftFX(float burn,float density);
    void Globe(float dt);
    void Project();
    void View(V eye,V aim,double fov,float roll=0.f);
    void Lighting(V sun,float strength,const RGB& hue,bool space=false);
};
