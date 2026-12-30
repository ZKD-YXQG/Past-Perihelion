// SPDX-License-Identifier: MIT
#include "ZenithJet.h"
#include "PrismPawn.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace ZenithJet {
Mesh* Jacket(APrismPawn& owner,AActor* root,Ink* optical,FVector nozzle,FVector axis,
             double radius,int first,int count){
    auto* body=owner.Triangles(root,optical);
    body->SetRelativeLocationAndRotation(nozzle*100.,axis.ToOrientationQuat());
    body->SetCastShadow(false);body->SetTranslucentSortPriority(1);
    TArray<FVector> points,normals;
    TArray<int32> faces;
    TArray<FVector2D> uv,lid;
    auto add=[&](double u,FVector rad,int edge){
        points.Add((FVector(u,0,0)+rad)*(100.*radius));
        normals.Add(edge?FVector(edge,0,0):rad.GetSafeNormal());
        uv.Add({u,rad.Y});lid.Add({rad.Z,double(edge)});
    };
    auto spoke=[](int step){
        const double a=UE_DOUBLE_TWO_PI*(step%32)/32.;
        return FVector(0.,1.64*FMath::Cos(a),1.64*FMath::Sin(a));
    };
    for(int j=first;j<first+count;++j){
        const FVector a=spoke(j),b=spoke(j+1);
        int i=points.Num();
        add(0.,a,0);add(1.,a,0);add(1.,b,0);add(0.,b,0);
        add(0.,FVector::ZeroVector,-1);add(0.,a,-1);add(0.,b,-1);
        add(1.,FVector::ZeroVector,1);add(1.,b,1);add(1.,a,1);
        faces.Append({i,i+1,i+2,i,i+2,i+3,i+4,i+5,i+6,i+7,i+8,i+9});
    }
    body->CreateMeshSection(0,points,faces,normals,uv,lid,{},{},TArray<FColor>(),{},false);
    body->SetVisibility(false);
    return body;
}
void Power(Mesh* jacket,Ink* optical,FVector eyeCM,double radius,float power,
           double lengthRadii,float seconds,float phase){
    const auto& ref=jacket->GetComponentTransform();
    const FVector pupil=ref.InverseTransformPositionNoScale(eyeCM)/(.01+radius*100.);
    optical->SetVectorParameterValue(TEXT("Observer"),FLinearColor(float(pupil.X),float(pupil.Y),float(pupil.Z)));
    optical->SetVectorParameterValue(TEXT("Column"),FLinearColor(float(lengthRadii),power,seconds+phase));
}
void Thruster::Install(APrismPawn& owner,AActor* root,FVector nozzle,FVector axis,double aperture,int kind){
    Radius=aperture;
    Light=owner.Mat7(TEXT("Z12Plume"));
    Light->SetScalarParameterValue(TEXT("EngineClass"),float(kind));
    Shell=Jacket(owner,root,Light,nozzle,axis,Radius,0,32);
}
void Thruster::Fire(FVector eye,float power,double lengthRadii,float seconds,float phase){
    const bool lit=power>.004f;
    Shell->SetVisibility(lit);
    if(!lit)return;
    Shell->SetRelativeScale3D({lengthRadii,1.,1.});
    Power(Shell,Light,eye,Radius,power,lengthRadii,seconds,phase);
}
void Thruster::SetCentre(FVector pos){Shell->SetRelativeLocation(100.*pos);}
}
