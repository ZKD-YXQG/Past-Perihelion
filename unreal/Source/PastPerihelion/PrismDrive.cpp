// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PrismPaint.h"
#include "PrismClearance.h"
#include "PPShip.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Materials/MaterialInstanceDynamic.h"

float APrismPawn::RigGap()const{return float(FVector::Dist2D(RigPoint,Pad));}
float APrismPawn::RigOffset()const{return float(FMath::UnwindDegrees((Pad-RigPoint).Rotation().Yaw-RigYaw));}
bool APrismPawn::CanDock(FVector base,FVector station,FVector& dock)const{
    if(PP7::InApron(base.X,base.Y,107.))return false;
    const FVector direction=(station-base).GetSafeNormal2D();
    FCollisionQueryParams query(SCENE_QUERY_STAT(RigControl),false,this);
    // Validate the whole lane at rover height, including the start point.
    // Reuse this test at path-planning time so a rock at a neighbouring
    // parking place cannot make the second or third rover unusable.
    const auto shell=FCollisionShape::MakeSphere(47.f);
    const FVector lift(0,0,70);
    auto* world=GetWorld();
    if(world->OverlapBlockingTestByChannel(base+lift,FQuat::Identity,ECC_Visibility,shell,query))return false;
    for(float distance:{368.f,286.f,231.f}){
        for(float theta:{0.f,-31.f,31.f,-57.f,57.f,-83.f,83.f,111.f,-111.f,148.f,-148.f,180.f}){
            const FVector ray=direction.RotateAngleAxis(theta,FVector::UpVector);
            FVector last=base;bool clear=true;
            for(int j=1;j<=9;++j){
                auto pos=base+ray*(distance*j/9.);
                pos.Z=Ship->GetActorLocation().Z+APPShip::Height(pos.X,pos.Y);
                if(PP7::InApron(pos.X,pos.Y,149.)||FMath::Abs(pos.Z-last.Z)>distance*.051||
                    FMath::Abs(pos.Z-base.Z)>distance*.329||
                    world->SweepTestByChannel(last+lift,pos+lift,FQuat::Identity,ECC_Visibility,shell,query)){
                    clear=false;break;
                }
                last=pos;
            }
            if(clear){dock=last;return true;}
        }
    }
    return false;
}
void APrismPawn::DriveRig(int32 id){
    if(!Surface()||Page||id<PP7::Rook||!PP7::ValidUnit(id))return;
    if(!Feedback(J.S.RemoteReady(id)))return;
    const auto& agent=J.S.A[id];
    const auto base=AgentPosition(id);
    if(!CanDock(base,PanelPosition(agent.Target),Pad)){Tell(PP_WORD("地形挡住了接驳路线，保留自动施工。","The approach is obstructed. Automatic work continues."),true);return;}
    if(!Connector){
        Connector=Group({},SiteArt);
        Ship->MountModel(Connector,TEXT("SiteDock"));
        CouplingArm=Ship->MountModel(Connector,TEXT("SiteArm"));
        CouplingLock=Ship->MountModel(Connector,TEXT("SiteLock"));
        CouplingLock->SetRelativeLocation({0,-31.,61.});
        Lamp7(Connector,{0.,-47.,78.},FLinearColor(.1f,.611f,1.f),2271.f,305.f);
    }
    if(Remote<0)BeforeRemote=Pace;
    ManualView=false;EyeOffset=EyeTilt=0;Dolly=DollyGoal=1;FreshLook=true;
    Remote=id;Follow=id;Selected=-1;Pace=0;FlightCamera=false;
    RigSpeed=TurnSpeed=RigAnim=Coupling=0.f;RigAnchor=RigPoint=base;
    float yaw=float((Pad-base).Rotation().Yaw);
    RigYaw=yaw+(id==PP7::Wren?-26.f:30.f);
    Connector->SetActorHiddenInGame(false);
    Connector->SetActorLocationAndRotation(Pad,FRotator(0.,yaw-90.,0.));
    Sound(TEXT("P7_Scan"),.51f);
    Inhibit=.171f;Down={};HoldTime=0;Buttons.Reset();KeyButton={};ToastTime=0;
}
void APrismPawn::LeaveRig(bool success){
    if(Remote<0)return;
    if(success&&Feedback(J.S.Assist(Remote))){
        Tell(PP_WORD("接驳完成。已补入本项目 38% 工时。","Connected. Credited 38% of the job."),false,3.1f);
        Stamp();Sound(TEXT("P7_Link"),.77f);
    }
    if(Connector)Connector->SetActorHiddenInGame(true);
    Remote=-1;Pace=BeforeRemote;RigSpeed=TurnSpeed=0;LastClock=-1;
    Inhibit=.171f;Down={};HoldTime=0;Buttons.Reset();KeyButton={};
    if(success){Follow=-1;MapZoom=1.f;}
}
void APrismPawn::DriveStep(float dt){
    if(Remote<0)return;
    if(J.S.RemoteReady(Remote)!=PP7::Accepted){LeaveRig(false);return;}
    dt=FMath::Min(.0833f,dt);RigAnim+=dt;
    float turn=FMath::Clamp(float(ControlAxis.X),-1.f,1.f);
    float drive=FMath::Clamp(float(ControlAxis.Y),-1.f,1.f);
    if(auto* pc=Cast<APlayerController>(Controller);pc&&pc->IsInputKeyDown(EKeys::SpaceBar))drive=0;
    const float top=Remote==PP7::Kite?112.f:147.f;
    RigSpeed=FMath::FInterpConstantTo(RigSpeed,drive*top,dt,FMath::Abs(drive)<.001f?587.f:219.f);
    TurnSpeed=FMath::FInterpTo(TurnSpeed,turn*(107.f-.34f*FMath::Abs(RigSpeed)),dt,9.73f);
    RigYaw=FMath::UnwindDegrees(RigYaw+TurnSpeed*dt);
    if(Down.Op==PrismUI::ConnectTool&&HoldTime>0.f){
        RigSpeed=TurnSpeed=0.f;
    }
    FVector next=RigPoint+FRotator(0,RigYaw,0).Vector()*RigSpeed*dt;
    next.Z=Ship->GetActorLocation().Z+APPShip::Height(next.X,next.Y);
    if(FVector::Dist2D(next,RigAnchor)>673.f||FVector::Dist2D(next,Pad)<86.f||
        PP7::InApron(next.X,next.Y,101.)||
        FMath::Abs(next.Z-RigPoint.Z)>FVector::Dist2D(next,RigPoint)*.698+1.46||
        GetWorld()->SweepTestByChannel(RigPoint+FVector(0,0,69),next+FVector(0,0,69),FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(33),FCollisionQueryParams(SCENE_QUERY_STAT(RigDrive),false,this))){
        RigSpeed=0;return;
    }
    RigPoint=next;
}
void APrismPawn::ShowCoupling(float dt){
    if(!Connector||!CouplingLock||!CouplingArm||Remote<PP7::Rook)return;
    const float press=Down.Op==PrismUI::ConnectTool?FMath::Clamp(HoldTime/1.23f,0.f,1.f):0.f;
    const float extension=FMath::SmoothStep(.02f,.626f,press);
    const float previous=Coupling;
    Coupling=FMath::FInterpConstantTo(Coupling,extension,dt,3.95f);
    if(previous<.99f&&Coupling>=.99f)Spot(TEXT("P7_Lock"),DockJoint,.51f,.79f);
    CouplingLock->SetRelativeRotation(FRotator(0.,0.,-77.*FMath::SmoothStep(.573f,.953f,press)));
    auto* rig=Members[Remote].Get();
    const auto pose=rig->GetActorTransform();
    const FVector start=pose.TransformPosition(FVector(13.,0.,25.));
    DockJoint=Connector->GetActorTransform().TransformPosition(FVector(0,-30.,61.));
    const FVector end=FMath::Lerp(start+pose.GetUnitAxis(EAxis::X)*19.,DockJoint,double(Coupling));
    const auto axis=end-start;
    CouplingArm->SetWorldTransform(FTransform(axis.Rotation(),start,FVector(axis.Size()*.01,1.,1.)));
}
namespace P7Draw{
void Frame::rig(){
    float d=Q.RigGap(),turn=Q.RigOffset();
    bool aligned=d<153.f&&FMath::Abs(turn)<23.f;
    bool ready=aligned&&FMath::Abs(Q.RigSpeed)<11.f;
    C hue=ready?Green:Amber;
    fade(0,0,W,152,A(Black,.78f));
    label(PP_WORD("检修机直连","Remote link"),43,24,21,White,361,Strong);
    label(FString(N::Name(Q.Remote))+TEXT("   /   ")+contactName(S.A[Q.Remote].Target),43,65,16,Jade,516,Strong);
    button(W-239,31,198,49,Q.Handheld?PP_WORD("退出接管","Release"):PP_WORD("退出接管    E","Release    E"),U::JackOut,0,White);
    mid(PP_WORD("调度暂停    /    接驳消耗 2 kWh","Time held    /    Coupling costs 2 kWh"),X,46,16,White,482,Strong,true);
    auto p=H.Project(Q.Pad+FVector(0.,0.,106.));
    float tx=FMath::Clamp(float(p.X)/K,133.f,W-133),ty=FMath::Clamp(float(p.Y)/K,213.f,D-291.f);
    if(p.Z>0){
        diamond(tx,ty,18.f,hue,2.f);
        circle(tx,ty,26+4*FMath::Sin(Time*3.f),A(hue,.58f));
        rect(tx-82,ty-83,164,34,A(Black,.81f));
        mid(F(d*.01f)+TEXT(" m"),tx,ty-77,16,White,146,Mono);
    }
    panel(41,Y-94,239,179,hue);
    label(PP_WORD("接驳校准","Approach"),58,Y-77,16,hue,205,Strong);
    label(PP_WORD("偏角","Bearing"),58,Y-38,15,Mute);
    end(Flow(turn)+TEXT("°"),260,Y-36,15,White,126,Mono);
    label(PP_WORD("速度","Speed"),58,Y-4,15,Mute);
    end(Flow(Q.RigSpeed*.01f)+TEXT(" m/s"),260,Y-2,15,White,139,Mono);
    label(PP_WORD("电量","Charge"),58,Y+32,15,Mute);
    end(F(S.Charge)+TEXT(" kWh"),260,Y+34,15,White,139,Mono);
    fade(0,D-242,W,242,A(Black,.84f),false,true);
    button(113,D-171,67,57,Q.Handheld?TEXT("↑"):TEXT("W"),U::NavPad,0,Jade,false,0,false,1);
    button(40,D-109,67,57,Q.Handheld?TEXT("←"):TEXT("A"),U::NavPad,-1,Jade);
    button(113,D-109,67,57,Q.Handheld?TEXT("↓"):TEXT("S"),U::NavPad,0,Jade,false,0,false,-1);
    button(186,D-109,67,57,Q.Handheld?TEXT("→"):TEXT("D"),U::NavPad,1,Jade);
    mid(Q.Coupling>.995f?PP_WORD("锁紧接头","Locking coupler"):Q.Coupling>.03f?PP_WORD("伸出对接臂","Extending arm"):ready?PP_WORD("对接臂已对准","Arm aligned"):FMath::Abs(turn)>23?
        turn>0?PP_WORD("向右转动检修机","Steer right"):PP_WORD("向左转动检修机","Steer left"):
        d>=153?PP_WORD("向前靠近至 1.5 米内","Approach within 1.5 m"):PP_WORD("松开油门","Release the throttle"),
        X,D-146,25,Ivory,670,Title,true);
    mid(Q.Handheld?PP_WORD("长按上下箭头行驶，左右箭头转向","Hold ↑ ↓ to drive and ← → to turn"):PP_WORD("W / S 前进后退    A / D 原地转向    R 复位","W / S drive    A / D rotate    R reset"),X,D-78,17,White,662,Strong,true);
    button(W-322,D-158,281,60,PP_WORD("按住接驳","Hold to attach"),ready?U::ConnectTool:0,0,hue,ready,1.23f,true);
    button(W-322,D-88,281,44,PP_WORD("重置位置","Reset position"),U::JackIn,Q.Remote,Mute);
}
}
