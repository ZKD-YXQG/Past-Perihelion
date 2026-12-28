// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PPShip.h"
#include "RiftMap.h"
#include "PrismClearance.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include <queue>
#include <vector>

FVector APrismPawn::PanelPosition(int32 id)const{
    if(!Ship||!PP7::ValidSite(id))return FVector::ZeroVector;
    double x=PP7::Map[id].X,y=PP7::Map[id].Y;
    return Ship->Position(x,y,APPShip::Height(x,y));
}
FVector2D APrismPawn::FrameSite(float zoom,float yaw)const{
    if(!PP7::ValidSite(Selected))return Center;
    const auto& site=PP7::Map[Selected];
    // Keep the selected roof on the open side of the action panel. A
    // fixed 10.2 m offset used to become a quarter of a close frame.
    const FVector2D offset(-5510.*zoom,FMath::Min(1020.,1436.62*zoom));
    auto pivot=FVector2D(site.X,site.Y)+offset.GetRotated(yaw);
    pivot.X=FMath::Clamp(pivot.X,-30800.,30800.);
    pivot.Y=FMath::Clamp(pivot.Y,-30100.,16800.);
    return pivot;
}
void APrismPawn::AdjustSurvey(float scale,float yaw){
    MapZoom=FMath::Clamp(scale,.089f,2.17f);
    MapAngle=yaw;
    if(FMath::Abs(MapAngle)>180.f){
        const float turn=MapAngle>0.f?360.f:-360.f;
        MapAngle-=turn;CamAngle-=turn;
    }
    if(LockToSite&&PP7::ValidSite(Selected)&&Follow<0&&!FlightCamera)
        Center=FrameSite(MapZoom,MapAngle);
}
void APrismPawn::MoveTo(int32 id,bool snap){
    if(!PP7::ValidSite(id))return;
    Selected=id;Follow=-1;StationFold=false;ActiveAge=0;LockToSite=true;
    RunningLoop=false;
    SortCrew(id);
    if(snap&&id==PP7::Berths){
        CameraCenter=Center=FVector2D(0,-9900);MapZoom=CamZoom=1.13f;CamAngle=MapAngle=0;
        Selected=-1;LockToSite=false;return;
    }
    MapZoom=FMath::Clamp(MapZoom,.46f,.71f);
    Center=FrameSite(MapZoom,MapAngle);
    if(snap){CameraCenter=Center;CamZoom=MapZoom;}
}
void APrismPawn::Routes7(){
    // One shortest-path tree per crash site. On the 2.5 m survey grid a crossing
    // traces a capsule over the actual rock and hull collisions. Slopes and
    // existing tracks affect cost. No unit teleports between orders.
    struct Edge{float cost;int32 n;bool operator<(const Edge& b)const{return cost>b.cost;}};
    struct Cell{float score=1.e12f;int32 prev=-1;FVector pos=FVector::ZeroVector;int8 solid=-1;bool seen=false;};
    constexpr int32 width=198,depth=117,count=width*depth;
    constexpr double unit=250.;
    TArray<Cell> nodes;nodes.SetNum(count);
    auto* world=GetWorld();FVector root=PanelPosition(PP7::Berths);
    const int start=100+width*112;
    auto at=[&](int32 k){return FVector2D(root.X+(k%width-100)*unit,root.Y+(k/width-112)*unit);};
    FCollisionQueryParams query(SCENE_QUERY_STAT(EosTraverse),false,this);
    const FCollisionShape shape=FCollisionShape::MakeCapsule(59.f,84.f);
    auto free=[&](int32 k){
        if(nodes[k].solid>=0)return nodes[k].solid==0;
        auto p=at(k);
        auto pos=Ship->Position(p.X,p.Y,APPShip::Height(p.X,p.Y));
        nodes[k].pos=pos;
        nodes[k].solid=(k!=start&&(PP7::InApron(p.X,p.Y,245.)||
            world->OverlapBlockingTestByChannel(pos+FVector(0,0,118),FQuat::Identity,ECC_Visibility,shape,query)))?1:0;
        return nodes[k].solid==0;
    };
    free(start);
    std::priority_queue<Edge> pending;pending.push({0.f,start});nodes[start].score=0;
    int32 visited=0;
    while(!pending.empty()){
        auto k=pending.top().n;pending.pop();
        auto& here=nodes[k];if(here.seen)continue;
        here.seen=true;++visited;
        for(auto dir:{1,-1,width,-width,width+1,width-1,-width+1,-width-1}){
            int32 n=k+dir;
            if(n<0||n>=count||FMath::Abs(n%width-k%width)>1||nodes[n].seen)continue;
            if(!free(n))continue;
            auto& next=nodes[n];
            double rise=FMath::Abs(next.pos.Z-here.pos.Z);
            if(rise>unit*.59)continue;
            float cost=here.score+float(FVector::Dist2D(here.pos,next.pos)+1.28*rise);
            if(cost>=next.score)continue;
            const auto mid=.5*(here.pos+next.pos);
            double h=APPShip::Height(mid.X,mid.Y)+Ship->GetActorLocation().Z;
            if(PP7::InApron(mid.X,mid.Y,236.)||FMath::Abs(h-mid.Z)>87.)continue;
            if(!PPField::Path(mid.X,mid.Y))cost+=41.f;
            if(cost>=next.score)continue;
            auto a=here.pos+FVector(0,0,143.),b=next.pos+FVector(0,0,143.);
            if(world->SweepTestByChannel(a,b,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(51.f),query))continue;
            next.prev=k;next.score=cost;pending.push({cost,n});
        }
    }
    for(int32 site=0;site<PP7::Sites;++site){
        FVector end=PanelPosition(site);
        float best=MAX_flt;int goal=start;
        for(int n=0;n<count;++n)if(nodes[n].seen){
            const FVector entrance=site==PP7::Berths?end:end-FVector(0,1232,0);
            double gap=FVector::Dist2D(entrance,nodes[n].pos);
            float score=float(gap+.004*nodes[n].score);
            if(score>=best||gap>2400.)continue;
            bool accessible=true;
            if(site!=PP7::Berths){
                for(int rig=-1;rig<=1;++rig){
                    FVector bay=nodes[n].pos+FVector(rig*184.,-126.,0.),dock;
                    bay.Z=APPShip::Height(bay.X,bay.Y)+Ship->GetActorLocation().Z;
                    if(!CanDock(bay,end,dock)){accessible=false;break;}
                }
            }
            if(accessible){best=score;goal=n;}
        }
        TArray<FVector> way;
        while(goal!=-1&&way.Num()<count){
            way.Add(nodes[goal].pos);goal=nodes[goal].prev;
        }
        auto& route=Routes[site];route.Reset();
        auto& travel=WalkLength[site];travel.Reset();
        for(int32 i=way.Num()-1;i>=0;--i){
            FVector q=way[i];
            if(i&&i<way.Num()-1){
                q=.16*way[i-1]+.68*q+.16*way[i+1];
                q.Z=APPShip::Height(q.X,q.Y)+Ship->GetActorLocation().Z;
            }
            float distance=route.IsEmpty()?0:travel.Last()+float(FVector::Dist(route.Last(),q));
            route.Add(q);travel.Add(distance);
        }
        const double gap=FVector::Dist2D(route.Last(),end);
        UE_LOG(LogTemp,Display,TEXT("PRISM_ROUTE id=%d grid=%d path=%.2f nearest=%.2f"),site,visited,travel.Last()/100.f,gap/100.);
    }
}
FVector APrismPawn::AgentPosition(int32 id)const{
    if(!PP7::ValidUnit(id))return PanelPosition(PP7::Berths);
    const auto& a=J.S.A[id];
    if(!PP7::ValidSite(a.Target)||Routes[a.Target].IsEmpty()){
        auto p=PanelPosition(PP7::Berths);
        if(id<PP7::Rook&&!J.S.Intact(PP7::Passage)){
            // Separate pressure compartments until the tube is actually open.
            p=PanelPosition(id==J.S.First?PP7::Berths:id==PP7::Pilot?PP7::Switchyard:PP7::Melt);
            if(id!=J.S.First)p+=FVector(411,-803,0);
        }else p+=FVector((id%3-1)*316.,id<3?-121.:-409.,0.);
        p.Z=APPShip::Height(p.X,p.Y)+Ship->GetActorLocation().Z;
        return p;
    }
    const auto& route=Routes[a.Target];const auto& travel=WalkLength[a.Target];
    double phase=1;
    if(a.Out>0&&a.Duty!=PP7::Return)phase=1.-(a.Out-SimRemainder)/FMath::Max(1,a.OutMax);
    if(a.Duty==PP7::Return)phase=(a.Home-SimRemainder)/FMath::Max(1,a.HomeMax);
    const float distance=float(FMath::Clamp(phase,0.,1.)*travel.Last());
    FVector point=route.Last();
    FVector axis=FVector::ForwardVector;
    for(int32 j=1;j<travel.Num();++j)if(distance<=travel[j]+.1f){
        const auto t=(distance-travel[j-1])/FMath::Max(1.f,travel[j]-travel[j-1]);
        point=FMath::Lerp(route[j-1],route[j],t);axis=(route[j]-route[j-1]).GetSafeNormal2D();break;
    }
    const FVector pad=FVector(-axis.Y,axis.X,0.);
    // Make the last section a row facing the receiving hall. Hands and
    // machines occupy different bays even when dispatched on the same job.
    const double spread=FMath::SmoothStep(0.,783.,double(distance-travel.Last()+783.f));
    const FVector lane=FMath::Lerp(pad*33.,FVector(184.,0.,0.),spread);
    point+=lane*(id%3-1);
    point.Y+=spread*(id>=PP7::Rook?-126.:184.);
    point.Z=APPShip::Height(point.X,point.Y)+Ship->GetActorLocation().Z;
    return point;
}
