// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "PPShip.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Compression.h"
#include "HAL/PlatformTime.h"
#include "PrismCircuits.inc"
#include "PrismDecks.inc"
#include "PrismLeads.h"

namespace PPWorks {
constexpr int32 Count=23;
const FVector Studio(0.,0.,626000.);
enum Tray : int32 {
    Ribs, Cells, Engines, Pods, Power, Feed, Trim, Cooling, Air, Wings,
    Loom, Mainline, Attitude, Transfer, Circulation, D05
};
bool TrayData(const TArray<uint8>& bytes,int32 tray,TArray<uint8>& raw){
    if(bytes.Num()<16||FMemory::Memcmp(bytes.GetData(),"PPSYS010",8)!=0)return false;
    auto read=[&](int32 at){
        uint32 word=0;FMemory::Memcpy(&word,bytes.GetData()+at,4);return word;
    };
    if(read(8)!=Count||read(12)!=Routes)return false;
    int32 cursor=16;
    for(int32 i=0;i<Count;++i){
        if(cursor>bytes.Num()-12||read(cursor)!=uint32(i))return false;
        const uint32 size=read(cursor+4),packed=read(cursor+8);
        cursor+=12;
        if(size==0||size>16000000u||size%40||!packed||packed>uint32(bytes.Num()-cursor))return false;
        if(tray==i){
            raw.SetNumUninitialized(size);
            if(!FCompression::UncompressMemory(NAME_Zlib,raw.GetData(),size,bytes.GetData()+cursor,packed))return false;
            for(int32 p=0;p<raw.Num();p+=40){
                uint32 slot=0;
                FMemory::Memcpy(&slot,raw.GetData()+p,4);
                if(slot>=12)return false;
                float values[9];
                FMemory::Memcpy(values,raw.GetData()+p+4,36);
                for(float v:values)if(!FMath::IsFinite(v)||FMath::Abs(v)>30000.f)return false;
            }
            return true;
        }
        cursor+=int32(packed);
    }
    return false;
}
static bool Visible(int layer,int32 item,int32 deck,int trace){
    if(layer==6){
        if(item==D05+deck)return true;
        if(trace!=2&&trace!=3)return false;
        layer=trace==2?1:5;
    }
    if(item==21)return layer==0||layer==1||layer==2||layer==4;
    if(item==22)return layer==0||layer==2||layer==3;
    if(item>=D05)return false;
    if(!layer)return true;
    if(item>=Loom)return item==Loom+layer-1;
    switch(layer){
        case 1:return item==Power;
        // The two propellant banks and the turbine governor are on
        // shared pumps. FUEL is the reactor cassette, MASS the drive feed.
        case 2:return item==Engines||item==Feed;
        case 3:return item==Trim||item==Pods;
        case 4:return item==Engines||item==Cooling||item==Wings;
        case 5:return item==Air;
    }
    return false;
}
static FLinearColor Ink(int i){
    switch(i){
    case 1:return {.16f,.72f,1.f};
    case 2:return {1.f,.29f,.11f};
    default:return {1.f,.658f,.214f};
    }
}
}
void APrismPawn::BuildWorks(){
    if(!WorkRoom){
        WorkRoom=Group(PPWorks::Studio);
        auto* sky=Solid(WorkRoom,{},FVector(4200000),Mat7(TEXT("Vacuum")),true);
        sky->SetCastShadow(false);
        auto key=[this](FVector dir,FLinearColor tint,float intensity,bool shadow){
            auto* l=NewObject<UDirectionalLightComponent>(WorkRoom);
            WorkRoom->AddInstanceComponent(l);l->SetupAttachment(WorkRoom->GetRootComponent());
            l->SetRelativeRotation(dir.Rotation());
            l->SetIntensity(intensity);l->SetLightColor(tint);l->SetCastShadows(shadow);
            if(shadow)l->SetDynamicShadowDistanceMovableLight(112000.f);
            l->RegisterComponent();
        };
        key({-.36,.67,-.74},{1,.868f,.699f},5.86f,true);
        key({.38,-.72,-.22},{.338f,.681f,1},3.24f,false);
        key({.26,.18,.79},{.308f,.554f,1},1.42f,false);
    }
    WorkMissing=!FFileHelper::LoadFileToArray(WorkLibrary,*(FPaths::ProjectContentDir()/TEXT("Geometry/SiteWorks.pmesh")));
    WorkParts.SetNum(PPWorks::Count);WorkTrace=WorkAnchor=0;
    WorkDirty=true;
    const bool deck=Previous==PrismUI::DeckRegister;
    ShowWorks(deck?6:0,deck?DeckIndex%30/2:-1,true);
}
void APrismPawn::RetireWorks(){
    for(auto& part:WorkParts)if(part){part->DestroyComponent();part=nullptr;}
    WorkParts.Reset();WorkLibrary.Empty();WorkDirty=true;WorkTrace=WorkAnchor=0;
    Pinching=false;DrainTouches=WasTouch;
}
void APrismPawn::ShowWorks(int32 layer,int32 focus,bool snap){
    if(layer<0||layer>6||focus< -1||focus>=(layer==6?15:4))return;
    using namespace PPWorks;
    if(layer!=6||focus<0){
        WorkDirty|=WorkTrace!=0;
        WorkTrace=WorkAnchor=0;
    }
    WorkDirty|=WorkMode!=layer;
    WorkMode=layer;WorkPoint=focus;WorkAge=0;
    // All distances from the target are metres; the final view transform
    // converts them to cm once. Orbit the camera, never reposition a nozzle.
    WorkAzimuth=layer==6?-90.f:layer==4?-124.f:layer==1?-95.f:layer==3?-91.f:-108.f;
    WorkElevation=layer==6?64.f:layer==4?24.f:layer==1?29.f:layer==3?46.f:23.f;
    if(layer==6){
        DeckIndex=FMath::Clamp(DeckIndex,0,179);
        if(focus>=0)DeckIndex=DeckIndex/30*30+focus*2+DeckIndex%2;
        WorkTarget={15.,0.,(7-5-DeckIndex/30)*4.4+1.72};
        WorkRange=516.f;
        if(focus>=0){
            WorkTarget.X=.5*(KeplerAtlas::Stations[focus]+KeplerAtlas::Stations[focus+1]);
            WorkTarget.Y=DeckIndex%2?5.72:-5.72;
            WorkRange=79.5f;
            if(DeckIndex==114||DeckIndex==144){WorkTarget.Z=-4.2;WorkTarget.Y=-7.7;WorkAzimuth=-74;WorkElevation=53;}
            if(DeckIndex==72||DeckIndex==73){WorkAzimuth=-118;WorkElevation=43;WorkRange=60.f;}
            if(WorkTrace==1){WorkRange=83.f;WorkElevation=59.f;WorkAzimuth=-93.f;}
            if(WorkTrace>1){
                PPLeads::Locate(PPLeads::Rooms[DeckIndex],WorkTrace,WorkAnchor,WorkTarget,WorkRange);
                WorkElevation=52.f;WorkAzimuth=-90.f;
            }
        }
    }else{
        static constexpr float anchors[]={-12.f,1.f,-126.f,9.f,-162.f,16.f};
        static constexpr float ranges[]={671.f,576.f,437.f,578.f,473.f,526.f};
        WorkTarget={anchors[layer],0.,layer==4?24.:layer==3?-2.:0.};
        WorkRange=ranges[layer];
        if(focus>=0){
            const auto& p=PPWorks::Mark[layer][focus];
            WorkTarget={p.X,p.Y,p.Z};
            WorkRange=layer==1?94.f:layer==3?92.f:135.f;
            WorkAzimuth=p.Y>0?70.f:-110.f;
            if(layer==2&&focus==3)WorkAzimuth=-147.f;
            if(layer==4)WorkElevation=38.f;
            if(layer==0&&focus==3){WorkRange=92.f;WorkElevation=14.f;}
            if(layer==2&&focus==1){WorkAzimuth=-117;WorkRange=112.f;WorkElevation=16.f;}
            if(layer==1&&focus==3){WorkRange=41.f;WorkElevation=26.f;}
        }
    }
    if(snap){
        WorkYaw=WorkAzimuth;WorkTilt=WorkElevation;WorkRadius=WorkRange;WorkPivot=WorkTarget;
    }
}
void APrismPawn::AdjustWorks(int32 op){
    switch(op){
        case 0:ShowWorks(WorkMode,-1);break;
        case 1:case 2:WorkRange=FMath::Clamp(WorkRange*(op==1?.803f:1.24533f),23.f,1060.f);break;
        case 3:WorkAzimuth-=24.f;break;
        case 4:WorkAzimuth+=24.f;break;
        case 5:WorkElevation=84.f;WorkAzimuth=-90.f;break;
        case 6:WorkElevation=3.f;WorkAzimuth=-90.f;break;
        case 7:case 8:
            if(WorkMode==6){
                DeckIndex=30*((DeckIndex/30+(op==7?5:1))%6)+DeckIndex%30;
                WorkDirty=true;ShowWorks(6,WorkPoint);
            }
            break;
        case 9:case 10:
            if(WorkMode==6)ShowWorks(6,(DeckIndex%30/2+(op==9?14:1))%15);
            break;
        case 11:
            if(WorkMode==6){DeckIndex^=1;ShowWorks(6,DeckIndex%30/2);}
            break;
        case 12:case 13:case 14:
            if(WorkMode==6&&WorkPoint>=0){
                WorkAnchor=0;
                WorkTrace=WorkTrace==op-11?0:op-11;
                WorkDirty=true;
                ShowWorks(6,WorkPoint);
            }
            break;
        case 15:case 16:case 17:
            if(WorkMode==6&&WorkTrace>=2&&op-14<=WorkTrace){
                WorkAnchor=WorkAnchor==op-14?0:op-14;
                ShowWorks(6,WorkPoint);
            }
            break;
        default:
            if(WorkMode==6&&WorkTrace==1&&op>=100){
                const auto& here=PPLeads::Rooms[DeckIndex];
                if(op-100>=here.Count)break;
                const int target=PPLeads::Links[here.First+op-100].To;
                WorkDirty|=DeckIndex/30!=target/30;
                DeckIndex=target;
                ShowWorks(6,DeckIndex%30/2);
            }
            break;
    }
}
void APrismPawn::WorksTick(float dt){
    using namespace PPWorks;
    // Never process two allocations on the same frame (PrepareScene also
    // calls SceneTick with zero dt). Yield between trays when the small
    // work allowance is used. Selecting another layer cancels pending work.
    if(WorkDirty&&!WorkMissing&&dt>0.f){
        const double began=FPlatformTime::Seconds();
        WorkDirty=false;
        // Release the old cut deck before allocating a different one. Keep the
        // other solids only when shared between consecutive views.
        for(int i=0;i<Count;++i)if(WorkParts[i]&&!Visible(WorkMode,i,DeckIndex/30,WorkTrace)){
            WorkParts[i]->DestroyComponent();WorkParts[i]=nullptr;
        }
        int loaded=0,created=0;
        // Start with the keel and the pressure vessel, then machinery and
        // the individual line sets. Do not show isolated pipes first.
        constexpr int order[]={0,1,2,21,5,22,4,7,8,6,3,9,10,11,12,13,14,15,16,17,18,19,20};
        static_assert(UE_ARRAY_COUNT(order)==Count);
        for(int i:order){
            if(!Visible(WorkMode,i,DeckIndex/30,WorkTrace))continue;
            ++loaded;
            if(WorkParts[i])continue;
            if(created&&FPlatformTime::Seconds()-began>.0075){WorkDirty=true;break;}
            ++created;
            TArray<uint8> raw;
            if(!TrayData(WorkLibrary,i,raw)){WorkMissing=true;break;}
            auto* part=Ship->MountModel(WorkRoom,FString::Printf(TEXT("SiteWorks%02d"),i),0,MoveTemp(raw));
            if(!part){WorkMissing=true;break;}
            WorkParts[i]=part;
            part->SetCastShadow(i<Loom||i>=D05);
            if(i>=Loom&&i<D05){
                for(int slot:{4,7,10})if(auto* m=Cast<UMaterialInstanceDynamic>(part->GetMaterial(slot))){
                    m->SetVectorParameterValue(TEXT("Color"),Ink(slot==4?2:slot==7?1:0)*2.3f);
                }
            }
        }
        if(!WorkDirty)UE_LOG(LogTemp,Display,TEXT("PRISM_WORKS layer=%d parts=%d ok=%d"),WorkMode,loaded,int(!WorkMissing));
    }
    WorkAge+=dt;
    const double step=1.-FMath::Exp(-12.*dt);
    WorkPivot=FMath::Lerp(WorkPivot,WorkTarget,step);
    WorkYaw+=float(step)*FMath::FindDeltaAngleDegrees(WorkYaw,WorkAzimuth);
    WorkTilt=FMath::Lerp(WorkTilt,WorkElevation,float(step));
    WorkRadius=FMath::Lerp(WorkRadius,WorkRange,float(step));
    const auto centre=Studio+WorkPivot*100.;
    const double aspect=FMath::Max(1.,Screen.X/FMath::Max(1.,Screen.Y)/(16./9.));
    const float fov=float(FMath::RadiansToDegrees(2.*FMath::Atan(.477*aspect)));
    const auto eye=centre+FRotator(WorkTilt,WorkYaw,0.f).Vector()*WorkRadius*100.;
    WorkSpan=.954f*WorkRadius;
    Look(eye,centre,fov);
}

namespace P7Draw {
void Frame::works(){
    using namespace PPWorks;
    const int mode=Q.WorkMode,index=Q.WorkPoint;
    const TCHAR* titles[]={
        PP_WORD("总装","Assembly"),PP_WORD("供电与信号","Electrical"),PP_WORD("推进工质","Propellant"),
        PP_WORD("姿态控制","Attitude"),PP_WORD("热管理","Cooling"),PP_WORD("生命保障","Life support"),PP_WORD("逐层剖视","Decks")};
    const TCHAR* heading10[]={
        PP_WORD("合壳之前","Before closeout"),PP_WORD("从反应堆到主机房","From reactor to core"),
        PP_WORD("两路供给，六台主机","Two banks, six drives"),PP_WORD("右转时的推力分配","A turn to starboard"),
        PP_WORD("把热量送出舰体","Shedding heat"),PP_WORD("舱室在呼吸","A breathing ship"),PP_WORD("加压舱段","Pressure decks")};
    const TCHAR* caption[]={
        PP_WORD("外壳已经移开。沿双龙骨向前，可以看到九段耐压舱和两侧的设备。","Outer shell removed. Nine pressure sections sit on the twin keel between the two machinery banks."),
        PP_WORD("琥珀色母排沿龙骨供电。蓝色信号线把主控指令送到艏艉阀箱。","Amber buses feed each deck. Blue data lines carry commands from the core to the valve racks."),
        PP_WORD("增压瓶维持罐压。输送泵将工质送往主机，反应堆使用独立燃料匣。","Pressurant bottles maintain tank pressure. Pumps feed the six drives. Reactor fuel stays separate."),
        PP_WORD("舰艏左侧和舰艉右侧同时向外喷射。稳定航向时，另一对喷口反推制动。","Bow port and aft starboard fire outwards together. The opposite pair brakes the turn."),
        PP_WORD("红色热回路经过换热器通往散热翼。蓝色冷却管把工质送回推力室。","Red lines take heat to the exchanger and radiator wings. Blue lines return coolant to the drives."),
        PP_WORD("琥珀色送风，红色回风。蓝色水管连接储水罐、培养筒和净化泵。","Amber supply and red return ducts serve the cabins. Blue water lines feed the nursery and filters."),
        PP_WORD("逐层移开舱顶，沿中央走廊查看分区门、梯井和舱内设备。","Lift the covers to inspect the isolation doors, ladder trunks and equipment along each pressure passage.")};
    const C accent=mode==3?Jade:mode==4?C(.45f,.765f,1.f):Gold;
    const float margin=FMath::Max(47.f,W*.039f);
    const float x=margin,right=W-margin,band=D-154;
    const bool deck=mode==6;
    const auto& room=KeplerAtlas::Ledger[Q.DeckIndex];
    auto project=[&](FVector metres,V& p){
        FVector2D pixel;
        auto* pc=Cast<APlayerController>(Q.GetController());
        if(!pc||!pc->ProjectWorldLocationToScreen(Studio+100.*metres,pixel,true))return false;
        p=pixel/K;
        return p.X>19.&&p.X<W-19.&&p.Y>156.&&p.Y<band-19.;
    };
    // Ray projections follow the same metric centreline as the visible tubes.
    // Equal spacing in metres keeps marker motion continuous through elbows.
    if(!Q.WorkMissing&&!Q.WorkDirty){
        for(const auto& run:Runs)if(run.Page==mode){
            const Point* path=Trace+run.First;
            const float length=path[run.Size-1].Arc;
            const int n=FMath::Clamp(FMath::RoundToInt(length/76.f),1,7);
            for(int k=0;k<n;++k){
                const float at=FMath::Fmod(Q.WorkAge*26.f+length*k/n,length);
                int j=1;
                while(j+1<run.Size&&path[j].Arc<at)++j;
                const auto& a=path[j-1];const auto& b=path[j];
                V pt;
                if(!project(FMath::Lerp(FVector(a.X,a.Y,a.Z),FVector(b.X,b.Y,b.Z),
                             (at-a.Arc)/FMath::Max(.0001f,b.Arc-a.Arc)),pt))continue;
                float r=2.6f+Sat(140.f/Q.WorkRadius)*1.7f;
                circle(pt.X,pt.Y,r+2.3f,A(Black,.56f),2.3f);
                circle(pt.X,pt.Y,r,Ink(run.Colour),r*1.34f);
                circle(pt.X,pt.Y,r*.45f,Ivory,1.41f);
            }
        }
        if(mode==3){
            // Jet direction follows the two *exhaust normals*. The visible
            // motion of the centreline is the opposite reaction.
            for(int nozzle:{0,7}){
                const auto& q=P::Prop::Trim[nozzle];
                V head,tail;
                const FVector at(q.X,q.Y,q.Z),normal(q.Ex,q.Ey,q.Ez);
                if(!project(at,head)||!project(at+normal*26.,tail))continue;
                const V dv=tail-head,across=V(-dv.Y,dv.X).GetSafeNormal();
                const float amt=.75f+.15f*FMath::Cos(Time*6.f);
                for(int n=0;n<6;++n){
                    const V u=head+dv*float(n)/6.,v=head+dv*float(n+1)/6.;
                    line(u.X,u.Y,v.X,v.Y,A(Jade,(6-n)*amt*.094f),9.f-n);
                    line(u.X,u.Y,v.X,v.Y,A(White,(6-n)*.115f),2.4f);
                }
                const float eta=FMath::Fmod(Time*1.36f,1.f);
                const V tip=head+dv*eta;
                for(int sg:{1,-1}){
                    const V back=tip-dv.GetSafeNormal()*8.+across*(sg*4.);
                    line(tip.X,tip.Y,back.X,back.Y,A(Jade,1.f-eta*eta),1.77f);
                }
            }
        }
        if(deck&&index>=0&&Q.WorkTrace)leads(Studio,x,band);
        if(!deck){
            V placed[4]; int used=0;
            for(int j=0;j<4;++j){
                const auto& p=Mark[mode][j];V pt;
                if(index>=0&&index!=j)continue;
                if(!project({p.X,p.Y,p.Z},pt))continue;
                // Search both sides and keep projected labels clear of the
                // ruler, adjacent leaders and the lower band of touch buttons.
                const float side=pt.X<X?-1.f:1.f;
                float tx=0,ty=0;
                bool found=false;
                for(int k=0;k<16&&!found;++k){
                    const float ysign=(j%2?1:-1)*(k%2?-1:1);
                    const float dx=(index<0?65.f:151.f)+67.f*(k/4);
                    const float dy=(index<0?91.f:123.f)+46.f*((k/4)%3);
                    tx=FMath::Clamp(float(pt.X)+side*((k/2)%2?-dx:dx),x+62,right-62);
                    ty=FMath::Clamp(float(pt.Y)+ysign*dy,193.f,band-108.f);
                    if(FMath::Abs(ty-pt.Y)<32.f&&FMath::Abs(tx-pt.X)<78.f)continue;
                    found=true;
                    for(int l=0;l<used;++l)
                        if(FMath::Abs(tx-placed[l].X)<137.f&&FMath::Abs(ty-placed[l].Y)<48.f)found=false;
                }
                if(!found)continue;
                placed[used++]={tx,ty};
                bool lit=hit(tx-60,ty-21,120,44,U::WorksMark,index<0?j:-1);
                if(index<0)hit(pt.X-16,pt.Y-16,32,32,U::WorksMark,j);
                const C ink=lit?White:accent;
                line(pt.X,pt.Y,tx,ty+(pt.Y>ty?15:-15),A(Black,.77f),3);
                line(pt.X,pt.Y,tx,ty+(pt.Y>ty?15:-15),A(ink,.874f),1.17f);
                circle(pt.X,pt.Y,8.6f,Black,3.4f);circle(pt.X,pt.Y,8.6f,ink,1.62f);
                diamond(pt.X,pt.Y,4,ink,1.9f);
                fade(tx-65,ty-18,130,36,A(Black,.87f),true);
                line(tx-48,ty+14,tx+48,ty+14,ink,1.16f);
                mid(p.Code,tx,ty-13,16,lit?Ivory:White,108,Mono,true);
            }
        }
    }
    // Printed top margin and scale. Keep the centre clear for inspection.
    fade(0,0,W,233,A(Navy,.985f));
    if(index>=0)fade(0,0,W,185,A(Black,.791f));
    fade(0,band-89,W,243,A(Navy,.994f),false,true);
    fade(0,D-126,W,126,A(Black,.932f),false,true);
    line(x,75,right,75,A(Ivory,.26f));
    if(Q.WorkDirty&&!Q.WorkMissing){
        int ready=0,total=0;
        for(int i=0;i<Q.WorkParts.Num();++i)if(Visible(mode,i,Q.DeckIndex/30,Q.WorkTrace)){
            ++total;if(Q.WorkParts[i])++ready;
        }
        const float t=(right-x)*float(ready)/FMath::Max(1,total);
        line(x,75,x+t,75,accent,1.43f);diamond(x+t,75,3,accent,1.48f);
    }
    logo(x+21,44,20,accent);
    track(TEXT("ASTERIA"),x+64,29,16,4.4f,Ivory);
    label(TEXT("07     /     KEPLER YARD     ·     GA – 02"),x+247,31,14,Mute,402,Mono);
    end(PP_WORD("建造档案   /   原始构型","Yard archive   /   As built"),right-246,29,16,Mute,390);
    button(right-215,20,137,43,PP_WORD("复位","Reset"),U::WorksAdjust,0,Gold);
    button(right-62,20,62,43,TEXT("×"),U::Close,0,White);
    const float h=91+5*(1-Ease(Q.WorkAge/.26f));
    label(Digits(mode+1),x,h+11,19,accent,47,Mono);
    line(x+48,h+4,x+48,h+44,A(accent,.57f));
    label(deck&&index>=0?(En?room.En:room.Zh):heading10[mode],x+74,h,34,Ivory,565,Title,0,true);
    const TCHAR* story=caption[mode];
    if(deck&&index>=0){
        if(Q.WorkTrace==1)story=PP_WORD("点舱号沿走廊查看相邻舱室。R 标记救援旁通道，X 通往对舷，蓝色标记通向梯井。","Select a tag to follow the passage. R marks a rescue hatch, X crosses the corridor. Blue tags lead to a ladder.");
        else if(Q.WorkTrace==2)story=PP_WORD("金线从反应堆经整流柜、母排和分电箱接入本舱。点两端的标牌拉近，再点返回全线。","Follow the amber line through the rectifier, bus and local panel. Select either tag to zoom in or out.");
        else if(Q.WorkTrace==3)story=PP_WORD("左舷送风，右舷回收。绿色是进气支路，橙色折返空气处理机。点标牌可拉近。","Green brings supply air from port. Orange returns it to starboard. Select a tag to zoom in or out.");
        else if(Q.DeckIndex==114)story=PP_WORD("这里是 D08 检修廊。下方是 D09 的回收滑台，两层共用舱号 09-13-P。","The D08 gallery looks down on the D09 recovery cradle. Both levels belong to bay 09-13-P.");
        else if(Q.DeckIndex==144)story=PP_WORD("回收滑台位于 D09。D08 的检修廊悬在上方，两个入口共用外闸 BAY-P。","The D09 cradle sits below the D08 service gallery. Both levels share the BAY-P shutter.");
        else if(Q.DeckIndex==72||Q.DeckIndex==73)story=PP_WORD("两列休眠舱共用一处密封区。左舷救援旁通道连着分电间与计算阵列。","Both berth banks share one seal. A port rescue passage links the switchboard to the compute banks.");
        else story=PP_WORD("选择通道查看相邻舱室，或沿供电和风管的实际走向查找本舱的接口。","Choose Access to follow nearby hatches or trace the power and ventilation lines serving this compartment.");
    }
    wrap(story,x+654,h+1,W-2*x-662,17,White,1.52f);
    if(Q.WorkMissing){
        mid(PP_WORD("找不到完整的舰体资料","The assembly file is missing or incomplete"),X,Y,25,Red,990,Strong);
    }else{
        // Centred scale bar applies at the focal plane, not on the nearer hull.
        float unit=Q.WorkSpan>=504?50:Q.WorkSpan>=153?20:Q.WorkSpan>=82?10:Q.WorkSpan>=45?5:2;
        float span=1600*unit/FMath::Max(.01f,Q.WorkSpan);
        const float y=band-39;
        line(x,y,x+span,y,White,1.75f);
        for(int j=0;j<=4;++j)line(x+span*j/4,y-((j==0||j==4)?9:4),x+span*j/4,y+3,White);
        label(Int(int(unit))+TEXT(" m"),x,y-35,15,Ivory,138,Mono,0,true);
        if(index>=0&&!deck){
            const auto& p=Mark[mode][index];
            label(FString::Printf(TEXT("X  %+.1f     Y  %+.1f     Z  %+.1f    m"),p.X,p.Y,p.Z),x+span+36,y-26,15,White,531,Mono,0,true);
        }else if(deck){
            const auto& feed=PPLeads::Rooms[Q.DeckIndex];
            FString ID=FString::Printf(TEXT("D%02d    /    Z  %+.1f m"),5+Q.DeckIndex/30,(2-Q.DeckIndex/30)*4.4);
            if(index>=0&&room.Code=='J')ID=Q.DeckIndex==114?TEXT("D08  /  Z  -4.4 m     +    D09"):TEXT("D09  /  Z  -8.8 m     +    D08");
            if(Q.WorkTrace==2)ID=FString::Printf(TEXT("%s    /    DB%02d-%c     %.1f m"),room.Key,index+1,Q.DeckIndex%2?'S':'P',feed.Power.Metres);
            if(Q.WorkTrace==3)ID=FString::Printf(TEXT("%s    /    IN %.1f m    OUT %.1f m"),room.Key,feed.Inlet.Metres,feed.Return.Metres);
            label(ID,x+span+32,y-26,16,White,568,Mono,0,true);
        }else {
            label(PP_FORMAT("%d 条线路    /    %d 处通行接口","%d routes    /    %d access points",Routes,Doors),x+span+35,y-27,15,Ivory,393,Book,0,true);
        }
        const float st=right-449;
        button(st,y-35,101,46,PP_WORD("侧视","Side"),U::WorksAdjust,6,White);
        button(st+111,y-35,101,46,PP_WORD("俯视","Top"),U::WorksAdjust,5,White);
        for(int j=0;j<4;++j){
            const TCHAR* symbol[]={TEXT("‹"),TEXT("›"),TEXT("−"),TEXT("+")};
            const int choice[]={3,4,2,1};
            button(st+224+j*58,y-35,52,46,symbol[j],U::WorksAdjust,choice[j],accent);
        }
    }
    line(x,band,right,band,A(Ivory,.32f),1.1f);
    const float row=band+15;
    if(deck){
        button(x,row,126,46,PP_WORD("全甲板","Full deck"),U::WorksMark,-1,accent,index<0);
        button(x+141,row,66,46,TEXT("‹"),U::WorksAdjust,7,accent);
        mid(TEXT("D")+Digits(Q.DeckIndex/30+5),x+254,row+8,19,Ivory,77,Mono);
        button(x+300,row,66,46,TEXT("›"),U::WorksAdjust,8,accent);
        button(x+395,row,80,46,TEXT("‹"),U::WorksAdjust,9,accent);
        mid(index<0?PP_WORD("选择肋位","Frame"):room.Key,x+560,row+9,17,White,145,index<0?Book:Mono);
        button(x+643,row,80,46,TEXT("›"),U::WorksAdjust,10,accent);
        button(x+739,row,149,46,Q.DeckIndex%2?PP_WORD("右舷","Starboard"):PP_WORD("左舷","Port"),U::WorksAdjust,11,Jade);
    }else{
        button(x,row,126,46,PP_WORD("全景","Wide"),U::WorksMark,-1,accent,index<0);
        for(int j=0;j<4;++j){
            const auto& p=Mark[mode][j];
            button(x+140+j*174,row,164,46,En?p.En:p.Zh,U::WorksMark,j,accent,index==j);
        }
    }
    if(deck&&index>=0){
        const TCHAR* overlays[]={
            PP_WORD("通道","Access"),PP_WORD("配电","Power"),PP_WORD("送回风","Airflow")};
        const TCHAR* keys[]={TEXT("H   "),TEXT("B   "),TEXT("T   ")};
        for(int k=0;k<3;++k){
            const FString name=Q.Handheld?FString(overlays[k]):FString(keys[k])+overlays[k];
            button(right-515+175*k,row,165,46,name,U::WorksAdjust,12+k,k==2?Jade:Gold,Q.WorkTrace==k+1);
        }
    }else end(Q.Handheld?PP_WORD("拖动旋转   ·   双指缩放","Drag to orbit    /    Pinch to zoom"):
        PP_WORD("拖动旋转    ·    滚轮缩放    ·    Q / E 切换系统","Drag to orbit    /    Wheel to zoom    /    Q · E to browse"),right,row+11,15,Mute,W-2*x-898,Book);
    const float pitch=(right-x)/7;
    for(int j=0;j<7;++j){
        const float bx=x+j*pitch,by=D-72;
        const bool over=hit(bx,by,pitch-6,59,U::WorksLayer,j);
        const bool chosen=mode==j;
        const C ink=chosen?accent:over?Ivory:Mute;
        fade(bx,by,pitch-6,57,A(ink,chosen?.194f:over?.117f:.034f));
        line(bx,by,bx+pitch-6,by,A(ink,chosen?1.f:.39f),chosen?2.1f:1.f);
        if(chosen)diamond(bx+pitch*.5f-3,by,4.2f,accent,1.75f);
        label(Digits(j+1),bx+14,by+18,14.5f,ink,37,Mono);
        mid(titles[j],bx+pitch*.55f,by+13,19,chosen?Ivory:over?White:Mute,pitch-65,chosen?Strong:Book);
    }
}
}
