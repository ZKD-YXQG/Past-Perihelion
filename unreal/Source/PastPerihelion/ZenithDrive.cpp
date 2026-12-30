// SPDX-License-Identifier: MIT
#include "ZenithDrive.h"
#include "MeridianStage.h"
#include "PrismPorts.h"

void FZenithDrive::Build(APrismPawn& owner,AActor* parent,const M11Art::Rig* available){
    if(Installed)return;
    M11Art::Rig stock;
    if(!available){
        if(!stock.Load()){
            UE_LOG(LogTemp,Error,TEXT("ZENITH_GEOMETRY flight equipment missing"));return;
        }
        available=&stock;
    }
    const auto& layout=*available;
    auto attach=[&](M11Art::CoastBatch& shape,Alloy* mat,bool shadows){
        auto* mesh=owner.Triangles(parent,mat);
        shape.Send(mesh,shadows);
        return mesh;
    };
    Deck=owner.Mat7(TEXT("Z12Alloy"));
    M11Art::CoastBatch trunk,vent;
    layout.Stamp(trunk,TEXT("ZSpine"));
    layout.Stamp(vent,TEXT("ZFin"));
    for(int k=0;k<17;++k){
        const FString index=FString::Printf(TEXT("ZPivot%02d"),k);
        FVector pivot=layout.Socket(*index);
        layout.Stamp(trunk,*index,pivot);
        Doors[k]=attach(vent,Deck,!owner.Handheld);
        Doors[k]->SetRelativeLocation(pivot*100.);
    }
    for(auto& tap:PP7::Prop::Trim){
        const FVector pos(tap.X,tap.Y,tap.Z);
        const FVector gas(tap.Ex,tap.Ey,tap.Ez);
        // Valve local -X points out of the pressure hull.
        layout.Stamp(trunk,TEXT("ZValve"),pos,(-gas).Rotation(),FVector(tap.Radius));
    }
    Dorsal=attach(trunk,Deck,true);
    M11Art::CoastBatch shroud,focus,petal;
    layout.Stamp(shroud,TEXT("ZSocket"));
    layout.Stamp(focus,TEXT("ZFocus"));
    layout.Stamp(petal,TEXT("ZVane"));
    const FVector hinge=layout.Socket(TEXT("ZVane"));
    for(int i=0;i<6;++i){
        const auto& tap=PP7::Prop::Main[i];
        const FVector centre(tap.X,tap.Y,tap.Z);
        const double scale=tap.Radius*.1;
        auto& bank=Motor[i];
        bank.Finish=owner.Mat7(TEXT("Z12Alloy"));
        auto* mount=attach(shroud,bank.Finish,true);
        mount->SetRelativeLocation(100.*centre);mount->SetRelativeScale3D(FVector(scale));
        bank.Rotor=attach(focus,bank.Finish,false);
        bank.Rotor->SetRelativeLocation(100.*centre);bank.Rotor->SetRelativeScale3D(FVector(scale));
        for(int j=0;j<16;++j){
            const FQuat radial(FVector::ForwardVector,UE_DOUBLE_TWO_PI*j/16.);
            auto* vane=attach(petal,bank.Finish,!owner.Handheld);
            vane->SetRelativeScale3D(FVector(scale));
            vane->SetRelativeLocation((centre+radial.RotateVector(hinge)*scale)*100.);
            bank.Vanes[j]=vane;
        }
        // The mount also disappears during the transparent seal test.
        Mounts[i]=mount;
    }
    Installed=true;
    ClearTransient();
    Advance(0.f,{0,0,0,0,0,0});
}
void FZenithDrive::ClearTransient(){
    Heat=0;
    for(auto& bank:Motor){bank.Stroke=0;bank.Temperature=0;}
}
void FZenithDrive::Advance(float dt,const float (&input)[6],bool glass,float atmosphere,FVector sunlight){
    if(!Installed)return;
    if(Hidden!=glass){
        Hidden=glass;
        Dorsal->SetVisibility(!glass);
        for(auto* cover:Doors)cover->SetVisibility(!glass);
        for(int i=0;i<6;++i){
            Mounts[i]->SetVisibility(!glass);
            Motor[i].Rotor->SetVisibility(!glass);
            for(auto* vane:Motor[i].Vanes)vane->SetVisibility(!glass);
        }
    }
    if(glass)return;
    Clock+=dt;
    const auto sun=M11Art::Color(sunlight.GetSafeNormal());
    auto smooth=[&](float old,float target,float rate){
        return FMath::Lerp(old,target,1.f-FMath::Exp(-dt*rate));
    };
    auto tint=[&](Alloy* part,float flow,float temperature){
        part->SetScalarParameterValue(TEXT("Epoch"),Clock);
        part->SetVectorParameterValue(TEXT("Sun"),sun);
        part->SetVectorParameterValue(TEXT("Telemetry"),FLinearColor(flow,temperature,atmosphere));
    };
    float strongest=0,load=0;
    for(int i=0;i<6;++i){
        auto& bank=Motor[i];
        const float duty=FMath::Clamp(input[i],0.f,1.f);
        const float lift=FMath::Sqrt(duty);
        strongest=FMath::Max(strongest,duty);load+=duty;
        const float old=bank.Stroke;
        bank.Stroke=smooth(old,lift,lift>old?3.647f:1.752f);
        bank.Temperature=smooth(bank.Temperature,duty,duty>bank.Temperature?1.192f:.317f);
        tint(bank.Finish,duty,bank.Temperature);
        if(dt>0&&FMath::Abs(old-bank.Stroke)<.000001f)continue;
        // The inner winding tracks the magnetic field. Each outer sector
        // pivots at its own pin, never about the centre of the ship.
        const auto& port=PP7::Prop::Main[i];
        const double radius=port.Radius;
        bank.Rotor->SetRelativeLocation(FVector(port.X+.024*radius-.091*radius*bank.Stroke,port.Y,port.Z)*100.);
        for(int j=0;j<16;++j){
            const double degrees=9.71-23.58*bank.Stroke+(j%2?.68:-.68);
            const FQuat radial(FVector::ForwardVector,UE_DOUBLE_TWO_PI*j/16.);
            const FQuat pitch(FVector::UpVector,FMath::DegreesToRadians(degrees));
            bank.Vanes[j]->SetRelativeRotation(radial*pitch);
        }
    }
    // Two refurbished drives still call for cooling. The central loop has
    // more thermal inertia than any of the individual nozzle banks.
    const float target=.62f*strongest+.38f*load/6.f;
    Heat=smooth(Heat,target,target>Heat?1.57f:.284f);
    tint(Deck,strongest,Heat);
    for(int i=0;i<17;++i){
        const double open=FMath::SmoothStep(.043+.009*i,.554+.019*i,double(Heat));
        Doors[i]->SetRelativeRotation(FRotator(-open*34.81,0.,0.));
    }
}
