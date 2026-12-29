// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "RelayTable.h"
#include "RelayCanopy.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

// Shared decoder for the very same decks that the player can examine in
// the shipyard viewer. Keep the flight scan separate from its orbit camera.
namespace PPWorks {bool TrayData(const TArray<uint8>& bytes,int32 tray,TArray<uint8>& raw);}
namespace Commission {
using Ink=FLinearColor;
constexpr int Hull=0,Plant=9,Pipe=17,Spine=18,Count=19;
struct Batch {
    TArray<FVector> Vertex,Normal;
    TArray<int32> Index;
    void Append(const FVector& a,const FVector& b,const FVector& c){
        const FVector n=FVector::CrossProduct(c-a,b-a).GetSafeNormal();
        if(n.IsNearlyZero())return;
        int32 j=Vertex.Num();
        Vertex.Add(a);Vertex.Add(b);Vertex.Add(c);
        Normal.Add(n);Normal.Add(n);Normal.Add(n);
        Index.Add(j);Index.Add(j+1);Index.Add(j+2);
    }
};
int Sensor(int tray,const FVector& v){
    if(tray==1){
        for(int i=0;i<8;++i)if(v.X<P10::Hull[i].B)return i;
        return 8;
    }
    if(tray==8){
        double best=22.*22.;int group=Pipe;
        for(int i=0;i<4;++i){
            const auto& p=P10::Plant[i];
            double d=(v-FVector(p.X,v.Y<0?p.Y:-p.Y,p.Z)).SizeSquared();
            if(d<best){group=Plant+i+(v.Y>0?4:0);best=d;}
        }
        return group;
    }
    return tray==14?Pipe:Spine;
}
bool Prepare(const TArray<uint8>& library,Batch* out){
    TArray<uint8> raw;
    for(int tray:{1,8,14,0}){
        if(!PPWorks::TrayData(library,tray,raw))return false;
        for(int32 off=0;off<raw.Num();off+=40){
            float v[9];FMemory::Memcpy(v,raw.GetData()+off+4,36);
            const FVector a(v[0],v[1],v[2]),b(v[3],v[4],v[5]),c(v[6],v[7],v[8]);
            out[Sensor(tray,(a+b+c)/300.)].Append(a,b,c);
        }
    }
    for(int i=0;i<Count;++i)if(out[i].Index.Num()<300)return false;
    return true;
}
static void Patch(UMaterialInstanceDynamic* m,const FVector& origin,Ink color,float opacity,float mark,float t,float x){
    m->SetVectorParameterValue(TEXT("PortOrigin"),Ink(float(origin.X),float(origin.Y),float(origin.Z),1.f));
    m->SetVectorParameterValue(TEXT("Ink"),color);
    m->SetScalarParameterValue(TEXT("Gain"),opacity);
    m->SetScalarParameterValue(TEXT("Mark"),mark);
    m->SetScalarParameterValue(TEXT("PulseTime"),t);
    m->SetScalarParameterValue(TEXT("Sweep"),x);
}
}

void APrismPawn::BuildInspection(){
    using namespace Commission;
    if(ReliefBuilt||!Vessel||!FApp::CanEverRender())return;
    TArray<uint8> library;
    Batch geometry[Count];
    if(!FFileHelper::LoadFileToArray(library,*(FPaths::ProjectContentDir()/TEXT("Geometry/SiteWorks.pmesh")))||
       !Prepare(library,geometry)){
        UE_LOG(LogTemp,Error,TEXT("Relay assembly incomplete, inspect system trays"));return;
    }
    InspectionGlass=Mat7(TEXT("RelayShell"));
    InspectionRim=Mat7(TEXT("RelayField"));
    // Four induction stations share a conformal boundary. A sphere clips
    // through the aft radiator tips before it reaches the forward field.
    ShieldGlass=Triangles(Vessel,InspectionRim);
    {
        constexpr int u=168,v=112;
        TArray<FVector> points,normals;
        TArray<FVector2D> tex;
        TArray<int32> order;
        order.Reserve(6*u*v);
        for(int i=0;i<=u;i++){
            const double x=-RelayField::Half*FMath::Cos(PI*i/u);
            for(int j=0;j<v;j++){
                const int a=i*v+j,b=i*v+(j+1)%v;
                const double theta=UE_DOUBLE_TWO_PI*j/v;
                points.Add(RelayField::Meridional(x,theta)*100.);
                tex.Add({double(i)/u,double(j)/v});
                if(i==0||i==u)normals.Add({i==0?-1.:1.,0.,0.});
                else{
                    const FVector along=RelayField::Meridional(x+.001,theta)-RelayField::Meridional(x-.001,theta);
                    const FVector radial=RelayField::Meridional(x,theta+.002)-RelayField::Meridional(x,theta-.002);
                    normals.Add(FVector::CrossProduct(along,radial).GetSafeNormal(1.e-19));
                }
                if(i<u){
                    if(i>0)order.Append({a,b,a+v});
                    if(i<u-1)order.Append({b,b+v,a+v});
                }
            }
        }
        ShieldGlass->CreateMeshSection(0,points,order,normals,tex,TArray<FColor>(),{},false);
    }
    ShieldGlass->SetVisibility(false);
    ShieldGlass->SetCastShadow(false);
    ShieldGlass->SetTranslucentSortPriority(4);
    int32 count=0;
    for(auto& batch:geometry){
        auto* mat=Mat7(TEXT("RelayCore"));
        auto* mesh=Triangles(Vessel,mat);
        mesh->SetVisibility(false);
        mesh->CreateMeshSection(0,batch.Vertex,batch.Index,batch.Normal,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        InspectionParts.Add(mesh);InspectionInks.Add(mat);
        count+=batch.Index.Num()/3;
    }
    auto remember=[this](UProceduralMeshComponent* model){
        if(!model)return;
        FlightLayers.Add(model);
        for(int32 j=0;j<model->GetNumMaterials();++j)FlightFinishes.Add(model->GetMaterial(j));
    };
    remember(VesselSkin);remember(VesselDetail);remember(PumpCover);remember(TrimPods);
    for(auto& leaf:CoolingLeaves)remember(leaf);
    for(const auto& socket:PP7::Prop::Main){
        const FVector pos(socket.X-2.,socket.Y,socket.Z);
        auto* light=Lamp7(Vessel,pos*100.,{.066f,.554f,1.f},0,3950);
        light->SetVisibility(false);InspectionLights.Add(light);
    }
    for(float x:P10::Emitters){
        auto* lamp=Lamp7(Vessel,{100.*x,-4690.,774.},{.11f,.787f,1.f},0.f,4560.f);
        lamp->SetVisibility(false);InspectionLights.Add(lamp);
    }
    ReliefBuilt=true;
    UE_LOG(LogTemp,Display,TEXT("RELAY_TRAYS groups=%d faces=%d shell=%d"),InspectionParts.Num(),count,FlightLayers.Num());
}

void APrismPawn::InspectionTick(){
    using namespace Commission;
    if(!ReliefBuilt)return;
    const auto& c=J.Console;
    const int row=J.Testing()?c.Running:-1;
    const float t=c.Time();
    const float opacity=c.Detail();
    const bool xray=(row==0||row==2)&&opacity>.025f;
    const FVector at=Vessel->GetActorLocation();
    if(xray!=GlassActive){
        int slot=0;
        for(auto& model:FlightLayers){
            for(int j=0;j<model->GetNumMaterials();++j){
                UMaterialInterface* previous=FlightFinishes[slot++].Get();
                if(previous)model->SetMaterial(j,xray?static_cast<UMaterialInterface*>(InspectionGlass.Get()):previous);
            }
            model->SetCastShadow(!xray);
        }
        ensure(slot==FlightFinishes.Num());
        GlassActive=xray;
    }
    if(xray){
        const float sweep=row==0?FMath::Lerp(-210.f,243.f,PP7::Commissioning::Limit((t-.97f)/5.027f)):
            FMath::Lerp(4.f,134.f,PP7::Commissioning::Limit((t-.71f)/5.64f));
        Patch(InspectionGlass,at,{.135f,.638f,.862f},row==0?.79f:.369f,0,t,sweep);
        const Ink cold(.052f,.175f,.257f),warm(1.f,.627f,.132f),clean(.156f,.887f,.697f);
        for(int i=0;i<Count;++i){
            const bool hull=i<Plant;
            bool visible=row==0?(hull||i==Spine):(!hull&&i!=Spine);
            auto& part=InspectionParts[i];
            if(part->IsVisible()!=visible)part->SetVisibility(visible);
            if(!visible)continue;
            const float phase=i==Pipe?0.f:i==Spine?0.f:hull?c.Seal(i):c.Air((i-Plant)%4);
            const bool measuring=phase>0.f&&phase<1.f;
            Ink tint=measuring?warm:phase>=1.f?clean:cold;
            float power=measuring?1.81f:phase>=1.f?1.11f:.81f;
            if(i==Pipe){tint=Ink(.146f,.733f,.94f);power=.515f;}
            if(i==Spine){tint=Ink(.066f,.186f,.343f);power=.53f;}
            Patch(InspectionInks[i],at,tint,power,measuring?.62f:(i==Pipe?.45f:.016f),t,sweep);
        }
    }else for(auto& mesh:InspectionParts)if(mesh->IsVisible())mesh->SetVisibility(false);
    const bool drives=row==1;
    for(int i=0;i<10;++i){
        const float power=drives?(i<6?c.Main(i):c.Field(i-6)):0.f;
        auto& lamp=InspectionLights[i];
        if(lamp->IsVisible()!=(power>.002f))lamp->SetVisibility(power>.002f);
        lamp->SetIntensity(power*(i<6?1.35e7f:1.03e7f));
    }
    const bool shield=drives&&t>6.19f&&t<8.54f;
    if(ShieldGlass->IsVisible()!=shield)ShieldGlass->SetVisibility(shield);
    if(shield)Patch(InspectionRim,at,{.145f,.635f,1.37f},
        PP7::Commissioning::Envelope(t,6.19f,8.54f,.28f,.461f),0.f,t,-312.f+335.f*(t-6.26f));

}
