#include "PPShip.h"
#include "RiftMap.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

float APPPilot::Reach()const{
    const auto* S=Ship();
    if(S->Allocation==2)return 16000.f;
    return (S->Trail.Shunt==2?11600.f:6800.f)+(S->Trail.History==1?2500.f:0.f);
}

bool APPPilot::Warm()const{
    const auto* S=Ship();
    if(!S || !S->bOutside)return true;
    FVector Here=GetActorLocation()-S->GetActorLocation();
    if(PPField::InTubeFootprint(Here.X,Here.Y)){
        const FVector Enclosed=S->InTube(Here);
        if(Enclosed.Z>0&&Enclosed.Z<300&&FMath::Abs(Enclosed.X)<200&&FMath::Abs(Enclosed.Y)<942)return true;
    }
    if(S->Mission>=7){
        if(S->Mission>=16&&S->Allocation==1&&PPField::Distance(PPField::Refuge,Here)<1300)return true;
        for(int i=PPField::Kit;i<=PPField::Air;i++)if(PPField::Distance(i,Here)<573)return true;
    }
    const auto Delta=Here-S->Station(PPField::Refuge);
    return (FMath::Abs(Delta.X)<319 && Delta.Y>-255 && Delta.Y<306) ||
        (S->Trail.Cell && PPField::Distance(PPField::Transformer,Here)<419) ||
        (S->Trail.Cache && PPField::Distance(PPField::Cache,Here)<404) ||
        (S->bMainPower && PPField::Distance(PPField::Uplink,Here)<404) ||
        FVector::Dist2D(Here,FVector(1221,-1090,0))<759;
}
bool APPPilot::Stable()const{
    const auto* S=Ship();
    if(!S || !S->bOutside || S->Mission!=3 || S->Trail.Mast)return false;
    const auto V=ViewPosition()-S->GetActorLocation();
    const double Range=PPField::Distance(PPField::Mast,V);
    if(S->Companion==3){
        double Above=V.Z-S->Height(V.X,V.Y);
        return bDrone && Range<670 && Above>=1435 && Above<=2010 && Rover && Rover->GetVelocity().Size2D()<(S->Trail.History==3?204:135);
    }
    if(S->Companion==2)return bScanning&&Range<357&&GetVelocity().Size2D()<48;
    return Rover&&!bDrone&&Range<355&&Rover->GetVelocity().Size2D()<72;
}
void APPPilot::WalkIce(float Delta){
    auto* S=Ship();
    FTraverse& T=S->Trail;
    SurveyLock=Stable()?FMath::Min(SurveyLock+Delta*(T.History==3?1.75f:1.f),1.6f):0;
    const bool Shelter=Warm();
    const bool RunFast=bSprint && !Rover && !bScanning && T.Heat>18;
    const float Old=T.Heat;
    const float Drain=(T.History==2?.81f:1.f)*(S->Allocation==1?.62f:1.f)*(.28f+.64f*S->WindStrength()+(RunFast?.19f:0))*(T.Shunt==1?.5f:1.f);
    T.Heat=FMath::Clamp(Old+Delta*(Shelter?7.8f:-Drain),0.f,100.f);
    if(Old>28 && T.Heat<=28){
        Cue(TEXT("Caution"),.34f);
        Notify(TEXT("服装低温警告   /   营地有供暖。打开地图查看位置。"));
    }
    if(Old<33 && T.Heat>=33 && Shelter)Notify(TEXT("抗寒层回温中。留在热源附近可恢复全部储热。"));
    const float OutsideSpeed=RunFast?697.f:bScanning?396.f:485.f;
    const float Stiff=FMath::Lerp(.64f,1.f,FMath::SmoothStep(0.f,21.f,T.Heat));
    GetCharacterMovement()->MaxWalkSpeed=S->bOutside?Stiff*OutsideSpeed:315.f;
}
int32 APPPilot::RecordNear()const{
    auto* S=Ship();if(!S || !S->bOutside || Rover)return INDEX_NONE;
    const auto L=GetActorLocation()-S->GetActorLocation();
    for(int i=0;i<4;++i)
        if(!(S->Trail.Records&(1<<i))&&PPField::Distance(PPField::LogA+i,L)<252)return i;
    return INDEX_NONE;
}
const TCHAR* APPPilot::RecordLine(int32 Index)const{
    switch(Index){
    case 4:{
        const auto* S=Ship();
        return S&&S->Trail.History==1?TEXT("检修机回不来，就让它把线路表传回来。\n机械师的中继表   /   远程范围增加 25 米"):
               S&&S->Trail.History==2?TEXT("把种子挪到回水管旁边。那里还能撑一夜。\n温室的保温曲线   /   热损耗降低 19%"):
                                      TEXT("抬高休眠舱。剩下的推力都给我。\n驾驶员的姿态表   /   断桅锁定加快");
    }
    case 0:return TEXT("值班员把雷达的最后一幅图存了下来。\n屏上没有杂波，连我们自己的信标也消失了。");
    case 1:return TEXT("驾驶员按下了手动接管键。\n他知道避不开，只来得及把休眠舱那侧抬高。");
    case 2:return TEXT("样本盒里的温度计还在走。\n冰下的卤水没有冻实，种子也许还能发芽。");
    case 3:return TEXT("一段发给地球的晚安，停在了发送队列里。\n最后两秒能听见有人在给孩子数星星。");
    default:return TEXT("在冰原搜寻闪着蓝光的存储匣。\n走近后长按 F，修复的片段可在此重读。");
    }
}
void APPPilot::Chart(){
    if(Panel==EPanel::Chart){Back();return;}
    if(!Ready()||HasMenu()||Selecting())return;
    Menu(EPanel::Chart);
}
void APPPilot::ExpeditionButton(int32 Id){
    auto* S=Ship();if(!S)return;
    auto& T=S->Trail;
    if(Panel==EPanel::Coolant){
        if(Id>=75 && Id<87){T.Twist(Id-75);Cue(TEXT("Tap"));Feedback.Reset();Focus=Id-75;return;}
        if(Id==88){T.Pipes=0;Feedback.Reset();return;}
        if(Id==87){
            if(!T.Cooled()){Feedback=TEXT("旁路未接通，检查青色管路末端。");Cue(TEXT("Caution"),.29f);return;}
            T.Drive=2;Menu(EPanel::None);Cue(TEXT("Seal"),.65f);
            Notify(TEXT("旁路接通。右侧隔板被冻住了，按 Q 放出本舱检修机，用热喷嘴凿开冰封。"));AutoSave();
        }
        return;
    }
    if(Id==70){Chart();return;}
    if(Panel==EPanel::Chart){
        if(Id==89 && T.History)SelectedLog=4;
        if(Id>=71 && Id<=74 && (T.Records&(1<<(Id-71))))SelectedLog=Id-71;
        return;
    }
    auto Finish=[&](const TCHAR* Text){
        Menu(EPanel::None);Cue(TEXT("Accept"));Notify(Text);AutoSave();
    };
    if(Panel==EPanel::Tuner){
        if(Id>=50 && Id<=52){
            T.Tune(Id-50);Cue(TEXT("Tap"),.7f,1.f+.09f*(Id-50));Focus=Id-50;
            Feedback.Reset();return;
        }
        if(Id==53){
            if(T.Phase!=FTraverse::Goal()){
                Feedback=TEXT("载波偏移。逐列从左向右校准。");Cue(TEXT("Caution"),.25f);return;
            }
            T.Uplink=true;Finish(TEXT("本地应答器   /   收到记录器的自动脉冲。橙灯在西侧冰沟的对岸。"));
        }
        if(Id==54){T.Phase=FIntVector(3,0,1);Feedback.Reset();}
        return;
    }
    if(Panel==EPanel::Grid){
        if(Id>=55 && Id<=59){
            T.Grid^=1<<(Id-55);Cue(TEXT("Tap"));Focus=Id-55;
            Feedback.Reset();return;
        }
        if(Id==60){
            if(T.Total()!=FIntPoint(6,6)){
                Feedback=TEXT("正负两路须各有 6 格，再接入电芯。");Cue(TEXT("Caution"),.25f);return;
            }
            T.Cell=true;
            Finish(TEXT("电芯已解锁。东侧救生舱的应急逆变器还能工作，去那里给电芯预热。"));
        }
        return;
    }
    if(Panel==EPanel::Shelter && (Id==61||Id==62)){
        T.Shunt=Id-60;T.Heat=100;
        Finish(T.Shunt==1?TEXT("预热完成。保温层已供电，热损耗减半。带电芯返回观测台。"):
            TEXT("预热完成。检修机链路延伸至 116 米，无人机航速提升。带电芯返回观测台。"));
    }
}
