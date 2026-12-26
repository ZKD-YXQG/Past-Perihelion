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
    return (FMath::Abs(Delta.X)<280 && Delta.Y>-205 && Delta.Y<236) ||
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
        Notify(PP_WORD("服装低温警告   /   救生舱还有余热。打开地图查看位置。","Suit temperature low. The broken pod is still warm. Check the map."));
    }
    if(Old<33 && T.Heat>=33 && Shelter)Notify(PP_WORD("抗寒层回温中。留在热源附近可恢复全部储热。","Insulation warming. Stay close to a heat source to recover fully."));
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
    case 5:return PP_WORD("超新星辐射使偏转护盾离线，左舷中弹。\n未能制动，沿进近轨迹坠于曙光北纬 61°。","Supernova disabled shields. Port hit.\nNo braking. Impact on Eos at 61° N.");
    case 4:{
        const auto* S=Ship();
        return S&&S->Trail.History==1?PP_WORD("检修机回不来，就让它把线路表传回来。\n机械师的中继表   /   远程范围增加 25 米","If it can't get back, send the plan.\nMechanic   /   +25 m remote range"):
               S&&S->Trail.History==2?PP_WORD("把种子挪到回水管旁边。那里还能撑一夜。\n温室的保温曲线   /   热损耗降低 19%","Keep seeds by the warm return pipe.\nGreenhouse   /   19% less heat loss"):
                                      PP_WORD("应急姿态预案，保护休眠舱。\n驾驶员的姿态表   /   断桅锁定加快","Trim to protect the cryo deck.\nPilot   /   Faster mast lock");
    }
    case 0:return PP_WORD("雷达记录　/　K12 来自埃吉尔的碎石环。\n前一枚被护盾弹开。辐射峰后，回波全断了。","K12 came from Aegir's debris ring.\nOne deflection. Then all returns lost.");
    case 1:return PP_WORD("导航记录　/　预定着陆点在曙光赤道。\n主机被击穿后，制动指令再没有回应。","Landing target   /   Eos equator.\nDrive pierced. No braking response.");
    case 2:return PP_WORD("样本盒里的温度计还在走。\n冰下的卤水没有冻实，种子也许还能发芽。","The thermometer is still working.\nLiquid brine. Seeds might sprout.");
    case 3:return PP_WORD("一段发给地球的晚安，停在了发送队列里。\n最后两秒能听见有人在给孩子数星星。","A goodnight to Earth, still queued.\nSomeone counting stars for a child.");
    default:return PP_WORD("在冰原搜寻闪着蓝光的存储匣。\n走近后长按 F，修复的片段可在此重读。","Look for blue lights on the ice.\nHold F nearby. Read the logs here.");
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
            if(!T.Cooled()){Feedback=PP_WORD("旁路未接通，检查青色管路末端。","Bypass incomplete. Check the ends of the cyan pipes.");Cue(TEXT("Caution"),.29f);return;}
            T.Drive=2;Menu(EPanel::None);Cue(TEXT("Seal"),.65f);
            Notify(PP_WORD("旁路接通。右侧隔板被冻住了，按 Q 放出本舱检修机，用热喷嘴凿开冰封。","Bypass live. Partition frozen on the right. Press Q for the bay rover. Use the heat nozzle."));AutoSave();
        }
        return;
    }
    if(Id==70){Chart();return;}
    if(Panel==EPanel::Chart){
        if(Id==69 && S->bSurveyed)SelectedLog=5;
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
                Feedback=PP_WORD("载波偏移。逐列从左向右校准。","Carrier drift. Tune the columns from left to right.");Cue(TEXT("Caution"),.25f);return;
            }
            T.Uplink=true;Finish(PP_WORD("本地应答器   /   收到记录器的自动脉冲。橙灯在西侧冰沟的对岸。","Transponder   /   Recorder signal found. Look for amber across the western ice gully."));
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
                Feedback=PP_WORD("正负两路须各有 6 格，再接入电芯。","Both buses need six units before the cell can release.");Cue(TEXT("Caution"),.25f);return;
            }
            T.Cell=true;
            Finish(PP_WORD("电芯已解锁。东侧抛出的半截救生舱还有余热，去那里给电芯预热。","Cell released. Warm it in the escape pod wreck to the east."));
        }
        return;
    }
    if(Panel==EPanel::Shelter && (Id==61||Id==62)){
        T.Shunt=Id-60;T.Heat=100;
        Finish(T.Shunt==1?PP_WORD("预热完成。保温层已供电，热损耗减半。带电芯返回观测台。","Preheat complete. Suit powered. Heat loss halved. Take the cell to observation."):
            PP_WORD("预热完成。检修机链路延伸至 116 米，无人机航速提升。带电芯返回观测台。","Preheat complete. Rover range 116 m. Drone speed up. Take the cell to observation."));
    }
}
