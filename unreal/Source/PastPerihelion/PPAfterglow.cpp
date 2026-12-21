#include "PPShip.h"
#include "VigilCrew.h"
#include "RiftMap.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace {
constexpr float Peaks[]={.283f,.749f,.458f};
}
void APPPilot::PartnerStep(FVector Where,bool Outside,float Speed){
    if(Speed<31)return;
    FName Clip(*FString::Printf(TEXT("%s%d"),Outside?TEXT("Powder"):TEXT("Sole"),FMath::RandRange(0,5)));
    Source(Clip,Where,Outside?.286f:.247f,FMath::FRandRange(.812f,.948f),CloseSound);
}
void APPPilot::PartnerOrder(){
    auto* S=Ship();
    if(!S || HasMenu() || !Ready() || S->Mission<7 || !S->Partner)return;
    if(S->LockedCrew()){
        Notify(TEXT("同伴正守着工作位，完成这一段操作后会自动归队。"));return;
    }
    auto* Mate=S->Partner.Get();
    Mate->StandBy(!Mate->Stationed);Cue(TEXT("Tap"),.61f);
    Notify(Mate->Stationed?TEXT("我在这里等你。需要我的时候，再呼叫一次。"):TEXT("收到。我沿着你走过的路线过来。"));
    AutoSave();
}
int32 APPPilot::WatchPrompt()const{
    auto* S=Ship();
    const int M=S->Mission;
    const auto L=ViewPosition()-S->GetActorLocation();
    const auto P=S->ToDeck(L);
    const auto Near=[&](double X,double Y,double R){return FVector::Dist2D(P,{X,Y,0})<R;};
    if(S->bOutside){
        if(M<10||M>15)return 0;
        const double Range=PPField::Distance(S->FieldSite(),L);
        if(M==14){
            const bool Correct=Wake==EWake::Male?(Rover.Get()!=nullptr&&!bDrone):bScanning;
            return Correct && S->FieldJob>=8.f && Range<336.?35:0;
        }
        if(Rover||bScanning||Range>348.)return 0;
        if(M==12&&!S->CanWork())return 0;
        if(M!=12&&!S->PairReady(M==15?520.:481.))return 0;
        return M+21;
    }
    if(Rover || !S->InWard(P))return 0;
    if(M==7||M==16||M==17)return Near(2827,2511,253)&&S->PairReady()?M+21:0;
    if(M==8)return Near(1658,1900,296)&&S->PairReady()?29:0;
    if(M==9)return Near(4010,1900,282)&&S->CanWork()?30:0;
    if(M==18)return S->Partner&&FVector::Dist(S->Partner->GetActorLocation(),GetActorLocation())<306.?39:0;
    return 0;
}
float APPPilot::Beat()const{
    const int Index=FMath::Clamp(Ship()->MedicalPins,0,2);
    const double T=(FPlatformTime::Seconds()-TapEpoch)*(Missed>=3?.336:.472+Index*.047);
    return float(1.-FMath::Abs(1.-FMath::Fmod(FMath::Max(0.,T),2.)));
}
void APPPilot::WardButton(int32 Id){
    auto* S=Ship();
    if(Panel==EPanel::Pulse&&Id==102&&S->Mission==9){
        const int Pin=FMath::Clamp(S->MedicalPins,0,2);
        if(FMath::Abs(Beat()-Peaks[Pin])>(Missed>=3?.172f:.116f)){
            ++Missed;
            Feedback=Missed>=3?TEXT("已减缓扫描速度。光标经过青色区域时接通。"):TEXT("未对齐，已保留前面接通的回路。");
            Cue(TEXT("Caution"),.226f);return;
        }
        ++S->MedicalPins;Feedback.Reset();Cue(TEXT("Scan"),.68f,1+Pin*.14f);
        Missed=0;TapEpoch=FPlatformTime::Seconds();
        if(S->MedicalPins==3){
            Menu(EPanel::None);S->SetMission(10);
            Notify(TEXT("体温下降暂时减缓。两人一起出舱，先从补给箱取回伴热管。"));
        }
        AutoSave();return;
    }
    if(Panel==EPanel::Switchboard && (Id==105||Id==106)&&S->Mission==17){
        S->Allocation=Id-104;Menu(EPanel::None);
        S->SetMission(18);Cue(TEXT("Reactor"),.686f);
        if(S->Allocation==1)S->Trail.Heat=100;
        Notify(S->Allocation==1?TEXT("苗床有光了。回水接入服装，今后在外面的热量损失降低 38%。"):
            TEXT("远程信标已亮起。备用功率接入作业设备，检修机链路扩展到 160 米。"));
        AutoSave();
    }
}
void APPPilot::WatchAction(int32 Id){
    auto* S=Ship();const int C=S->Companion;
    if(S->Mission+21!=Id || Id>39)return;
    const auto Around=S->GetActorLocation()+S->Rendezvous();
    auto Go=[&](const TCHAR* Words){S->SetMission(S->Mission+1);Notify(Words);Cue(TEXT("Accept"),.517f);};
    switch(Id){
    case 28:
        Go(C==3?TEXT("驾驶员   /   我着陆前把这个区切成独立供电了。现在它只剩一节电池。我们分头试一下。"):
            C==2?TEXT("地质学家   /   透明罩里面在结霜。再冻下去，复苏液就流不动了。你先把西侧的阀交给我。"):
            TEXT("机械师   /   泵还有振动。回路漏了，我去西侧给你稳压。"));
        Source(TEXT("Finder"),Around,.475f);break;
    case 29:
        Go(TEXT("我守住这头。去对面蓝色屏幕，按我的脉冲接通三组旁路。"));
        S->Partner->Assign(true);Source(TEXT("Lock"),S->GetActorLocation()+S->OperateAt(),.766f);break;
    case 30:TapEpoch=FPlatformTime::Seconds();Missed=0;Menu(EPanel::Pulse);break;
    case 31:
        Go(TEXT("伴热管取回。两只阀不能同时离手。先带我去上游，我负责守住它。"));Cue(TEXT("Deploy"));break;
    case 32:
        Go(TEXT("我留在上游。你沿着琥珀灯去另一头，等我接好管再开阀。"));
        S->Partner->Assign(true);Source(TEXT("VentBurst"),S->GetActorLocation()+S->OperateAt(),.75f);break;
    case 33:
        Go(C==3?TEXT("驾驶员   /   热源在裂隙下方。我来飞无人机，把绞索送到钻杆旁。"):
            C==2?TEXT("地质学家   /   水里有硫。跟我到地热井上游，先取一份岩芯，别让它腐蚀了换热器。"):
            TEXT("机械师   /   轴承被冻住了。带我去钻机的控制站，我叫小车把加热头运过去。"));
        S->Partner->Assign(false);S->Partner->Salute=.82f;Source(TEXT("VentBurst"),GetActorLocation(),.79f);break;
    case 34:
        S->FieldJob=0;
        Go(C==3?TEXT("驾驶员   /   起飞。注意头顶，风会把缆绳甩过来。"):
            C==2?TEXT("地质学家   /   让我看看层理。听，岩盘下面有水声。"):
            TEXT("机械师   /   保持这一侧通电。我把车开到钻头边上。"));
        S->Partner->Assign(true);Cue(TEXT("Deploy"));break;
    case 35:
        StopTool();Go(Wake==EWake::Male?TEXT("检修机已松开钻头。等同伴回来，两人一起提起换热芯。"):
            TEXT("温度稳定，卤水已分离。等同伴回来，两人一起提起换热芯。"));
        S->Partner->Assign(false);Cue(TEXT("Bypass"));break;
    case 36:
        Go(TEXT("换热芯已装入背架。顺着蓝灯返舰，从重逢的那条走廊进入维生区。"));S->Trail.Heat=100.f;break;
    case 37:
        Go(TEXT("第三舱心率恢复，暂时不能唤醒。剩余热量还够维持一组设备，在这里决定供给哪边。"));
        Cue(TEXT("Reactor"),.705f);break;
    case 38:Menu(EPanel::Switchboard);break;
    case 39:
        Go(S->Allocation==1?(C==2?TEXT("地质学家   /   你看，胚根是白色的。等他醒过来，我们一起给这株麦子起个名字。"):
            TEXT("同伴   /   从地球带来的种子，还认得这里的光。等最后一个人醒来，再给它浇水吧。")):
            (C==3?TEXT("驾驶员   /   收到回波了。等那个人睁开眼，我要让你们看看我的降落点以外的世界。"):
            TEXT("同伴   /   赤道方向有第二个回波。下一次，我们三个一起出去看看。")));
        S->Partner->Salute=1.84f;break;
    }
}
void APPPilot::WatchObjective(FString& Task,FVector& Goal,FString& Detail)const{
    const auto* S=Ship();const int M=S->Mission,C=S->Companion;
    const auto P=ViewPosition()-S->GetActorLocation();
    const auto L=S->ToDeck(P);
    const int Station=S->FieldSite();
    const bool Outdoors=S->bOutside;
    const bool AtWard=S->InWard(L)&&L.Y>1074;
    if(Outdoors&&Station<0){
        const bool NearLip=FMath::Abs(P.X-1221)<228&&P.Y>-1890;
        Goal=NearLip?S->Deck({1221,-156,112}):FVector(1215,-1697,53);
        Task=M==19?TEXT("第二章完成   ·   自由探索"):TEXT("将换热芯带回维生区");
        Detail=NearLip?TEXT("沿断板上行，进入观测舱"):TEXT("返舰破口   /   蓝色引导灯");return;
    }
    if(!Outdoors&&Station>=0){
        const bool Leaving=L.Y>290&&L.X>1490;
        Goal=Leaving?FVector(2143,L.Y>1150?1174:0,100):L.X>1380?FVector(1148,0,103):FVector(1221,-683,47);
        Task=Leaving?TEXT("从维生区南侧的通道离开"):TEXT("从观测舱破口出舱");
        Detail=TEXT("沿引导灯走   /   T 让同伴留守或跟随");return;
    }
    if(!Outdoors&&!AtWard&&M!=19){
        Task=TEXT("前往 07 维生区");
        Goal=L.X<1790?FVector(2106,0,92):L.Y>275?FVector(2147,1277,93):FVector(2146,271,90);
        Detail=TEXT("会合处转入白灯支路");return;
    }
    if(Station>=0)Goal=APPShip::Station(Station)+FVector(0,0,105);
    switch(M){
    case 7: Goal={2827,2511,124};Task=TEXT("检查最后一座休眠舱");Detail=TEXT("听诊终端   /   两人到齐后检查");break;
    case 8: Goal={1658,1900,121};Task=TEXT("将西侧稳压阀交给同伴");Detail=TEXT("同行至琥珀色控制台");break;
    case 9: Goal={4010,1900,121};Task=TEXT("在东侧控制台同步脉冲");Detail=S->CanWork()?TEXT("远端就绪   /   等待接入"):TEXT("同伴正在接管稳压阀");break;
    case 10:Task=TEXT("取出应急伴热管");Detail=TEXT("两人靠近   /   补给箱");break;
    case 11:Task=TEXT("让同伴留在上游操作阀门");Detail=TEXT("同行至泵站   /   靠近时长按 F");break;
    case 12:Task=TEXT("独自开启下游泄压阀");Detail=S->CanWork()?TEXT("上游就绪   /   保持三秒"):TEXT("等待上游接通");break;
    case 13:Task=C==3?TEXT("让驾驶员放飞吊索无人机"):C==2?TEXT("和地质学家分析热井岩层"):TEXT("让机械师接通小车加热器");Detail=TEXT("与同伴一起抵达作业站");break;
    case 14:
        Task=Wake==EWake::Male?TEXT("用检修机释放钻头"):TEXT("用探针分离卤水");
        Detail=S->FieldJob<8.f?FString::Printf(TEXT("同伴作业中    %.0f %%"),S->FieldJob*12.5f):TEXT("按 Q 启用本人工具   /   钻井旁长按 F");break;
    case 15:Task=TEXT("两人合力提起换热芯");Detail=TEXT("收回设备，等同伴抵达");break;
    case 16:Goal={2827,2511,124};Task=TEXT("为休眠舱装回换热芯");Detail=TEXT("两人共同安装");break;
    case 17:Goal={2827,2511,124};Task=TEXT("分配余热");Detail=TEXT("苗床   /   远程信标");break;
    case 18:Goal=S->ToDeck(S->Partner->Anchor());Task=TEXT("回到同伴身边交谈");Detail=S->Allocation==1?TEXT("苗床已通电"):TEXT("远程信标已接通");break;
    default:Goal=L;Task=TEXT("第二章完成   ·   自由探索");Detail=TEXT("第三舱生命体征稳定");break;
    }
    if(S->Partner && S->Partner->Stationed)Detail=TEXT("同伴已留守   /   按 T 召回");
    else if(M!=19 && !S->LockedCrew() && !S->PairReady(481.) && (Goal-(Outdoors?P:L)).Size2D()<391.)Detail=TEXT("等同伴跟上，再一起操作");
}
