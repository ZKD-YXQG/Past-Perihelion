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
        Notify(PP_WORD("同伴正守着工作位，完成这一段操作后会自动归队。","Your partner will rejoin you when this job is done."));return;
    }
    auto* Mate=S->Partner.Get();
    Mate->StandBy(!Mate->Stationed);Cue(TEXT("Tap"),.61f);
    Notify(Mate->Stationed?PP_WORD("我在这里等你。需要我的时候，再呼叫一次。","I'll wait here. Call me when you need me."):PP_WORD("收到。我沿着你走过的路线过来。","On my way. I'll follow your tracks."));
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
            Feedback=Missed>=3?PP_WORD("已减缓扫描速度。光标经过青色区域时接通。","Scan slowed. Connect as the cursor crosses cyan."):PP_WORD("未对齐，已保留前面接通的回路。","Missed. Previous circuits are still connected.");
            Cue(TEXT("Caution"),.226f);return;
        }
        ++S->MedicalPins;Feedback.Reset();Cue(TEXT("Scan"),.68f,1+Pin*.14f);
        Missed=0;TapEpoch=FPlatformTime::Seconds();
        if(S->MedicalPins==3){
            Menu(EPanel::None);S->SetMission(10);
            Notify(PP_WORD("体温下降暂时减缓。两人一起出舱，先从补给箱取回伴热管。","Cooling has slowed. Head out together and get the heat trace from the supply crate."));
        }
        AutoSave();return;
    }
    if(Panel==EPanel::Switchboard && (Id==105||Id==106)&&S->Mission==17){
        S->Allocation=Id-104;Menu(EPanel::None);
        S->SetMission(18);Cue(TEXT("Reactor"),.686f);
        if(S->Allocation==1)S->Trail.Heat=100;
        Notify(S->Allocation==1?PP_WORD("苗床有光了。回水接入服装，今后在外面的热量损失降低 38%。","The grow lights are on. The warm return line cuts suit heat loss by 38%."):
            PP_WORD("远程信标已亮起。备用功率接入作业设备，检修机链路扩展到 160 米。","The beacon is live. Reserve power extends the rover link to 160 m."));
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
        Go(C==3?PP_WORD("驾驶员   /   起航前我把这个区设成了独立供电。现在它只剩一节电池。我们分头试一下。","Pilot   /   I isolated this bay before launch. We're down to one cell. Let's split up."):
            C==2?PP_WORD("地质学家   /   透明罩里面在结霜。再冻下去，复苏液就流不动了。你先把西侧的阀交给我。","Geologist   /   Frost on the cover. The thaw fluid will freeze. Let me take the west valve."):
            PP_WORD("机械师   /   泵还有振动。回路漏了，我去西侧给你稳压。","Mechanic   /   I can feel the pump running. We've got a leak. I'll hold pressure on the west side."));
        Source(TEXT("Finder"),Around,.475f);break;
    case 29:
        Go(PP_WORD("我守住这头。去对面蓝色屏幕，按我的脉冲接通三组旁路。","I'll hold this end. Use the blue screen opposite me. Match my pulse to close three bypasses."));
        S->Partner->Assign(true);Source(TEXT("Lock"),S->GetActorLocation()+S->OperateAt(),.766f);break;
    case 30:TapEpoch=FPlatformTime::Seconds();Missed=0;Menu(EPanel::Pulse);break;
    case 31:
        Go(PP_WORD("伴热管取回。两只阀不能同时离手。先带我去上游，我负责守住它。","We've got the heat trace. One valve must stay manned. Take me upstream first."));Cue(TEXT("Deploy"));break;
    case 32:
        Go(PP_WORD("我留在上游。你沿着琥珀灯去另一头，等我接好管再开阀。","I'll hold the inlet. Follow the amber lights. Wait for me to hook up before opening the valve."));
        S->Partner->Assign(true);Source(TEXT("VentBurst"),S->GetActorLocation()+S->OperateAt(),.75f);break;
    case 33:
        Go(C==3?PP_WORD("驾驶员   /   坠毁时钻机整组甩出去了。我用无人机把绞索送到钻杆旁。","Pilot   /   The whole drill came loose on impact. I'll fly a cable over to the shaft."):
            C==2?PP_WORD("地质学家   /   撞痕下渗出了含硫卤水。去捡回取样箱，得先查查换热器有没有腐蚀。","Geologist   /   Sulfurous brine in the crater. Get the sample case. Let's check for corrosion."):
            PP_WORD("机械师   /   轴承被冻住了。去找摔出货舱的控制箱，我叫小车把加热头运过去。","Mechanic   /   The bearing froze. Find the control box that fell out. I'll send the rover with a heater."));
        S->Partner->Assign(false);S->Partner->Salute=.82f;Source(TEXT("VentBurst"),GetActorLocation(),.79f);break;
    case 34:
        S->FieldJob=0;
        Go(C==3?PP_WORD("驾驶员   /   起飞。注意头顶，风会把缆绳甩过来。","Pilot   /   Lifting off. Watch your head. The wind could whip the cable around."):
            C==2?PP_WORD("地质学家   /   让我看看层理。听，岩盘下面有水声。","Geologist   /   Let me see those layers. Listen. There's water under the rock."):
            PP_WORD("机械师   /   保持这一侧通电。我把车开到钻头边上。","Mechanic   /   Keep this side powered. I'll drive over to the bit."));
        S->Partner->Assign(true);Cue(TEXT("Deploy"));break;
    case 35:
        StopTool();Go(Wake==EWake::Male?PP_WORD("检修机已松开钻头。等同伴回来，两人一起提起换热芯。","The rover freed the bit. Wait for your partner, then lift the core together."):
            PP_WORD("温度稳定，卤水已分离。等同伴回来，两人一起提起换热芯。","Temperature stable. Brine separated. Wait for your partner to lift the core."));
        S->Partner->Assign(false);Cue(TEXT("Bypass"));break;
    case 36:
        Go(PP_WORD("换热芯已装入背架。顺着蓝灯返舰，从重逢的那条走廊进入维生区。","Core secured. Follow the blue lights back through our corridor to life support."));S->Trail.Heat=100.f;break;
    case 37:
        Go(PP_WORD("第三舱心率恢复，暂时不能唤醒。剩余热量还够维持一组设备，在这里决定供给哪边。","Pod three has a pulse. It's too soon to wake them. We have heat for one more system."));
        Cue(TEXT("Reactor"),.705f);break;
    case 38:Menu(EPanel::Switchboard);break;
    case 39:
        Go(S->Allocation==1?(C==2?PP_WORD("地质学家   /   你看，胚根是白色的。等他醒过来，我们一起给这株麦子起个名字。","Geologist   /   See the white root? When he wakes up, we can name this wheat together."):
            PP_WORD("同伴   /   从地球带来的种子，还认得这里的光。等最后一个人醒来，再给它浇水吧。","Crew   /   Seeds from Earth, and they know this light. Let's wait for the third of us to water them.")):
            (C==3?PP_WORD("驾驶员   /   收到回波了。等那个人睁开眼，我要让你们看看这片冰原以外的世界。","Pilot   /   Got an echo. Once we're all awake, I'll show you what's beyond this ice."):
            PP_WORD("同伴   /   赤道方向有第二个回波。下一次，我们三个一起出去看看。","Crew   /   A second echo, toward the equator. Next time we go out, all three of us go.")));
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
        Task=M==19?PP_WORD("第二章完成   ·   自由探索","Chapter 2 complete   ·   Free roam"):PP_WORD("将换热芯带回维生区","Return the core to life support");
        Detail=NearLip?PP_WORD("沿断板上行，进入观测舱","Climb the ramp to observation"):PP_WORD("返舰破口   /   蓝色引导灯","Hull breach   /   Blue lights");return;
    }
    if(!Outdoors&&Station>=0){
        const bool Leaving=L.Y>290&&L.X>1490;
        Goal=Leaving?FVector(2143,L.Y>1150?1174:0,100):L.X>1380?FVector(1148,0,103):FVector(1221,-683,47);
        Task=Leaving?PP_WORD("从维生区南侧的通道离开","Leave via the south passage"):PP_WORD("从观测舱破口出舱","Exit through the hull breach");
        Detail=PP_WORD("沿引导灯走   /   T 让同伴留守或跟随","Follow the lights   /   T  Stay or follow");return;
    }
    if(!Outdoors&&!AtWard&&M!=19){
        Task=PP_WORD("前往 07 维生区","Go to Life Support 07");
        Goal=L.X<1790?FVector(2106,0,92):L.Y>275?FVector(2147,1277,93):FVector(2146,271,90);
        Detail=PP_WORD("会合处转入白灯支路","Turn at the white lights");return;
    }
    if(Station>=0)Goal=APPShip::Station(Station)+FVector(0,0,105);
    switch(M){
    case 7: Goal={2827,2511,124};Task=PP_WORD("检查最后一座休眠舱","Check the last cryopod");Detail=PP_WORD("听诊终端   /   两人到齐后检查","Both crew at the medical terminal");break;
    case 8: Goal={1658,1900,121};Task=PP_WORD("将西侧稳压阀交给同伴","Hand off the west regulator");Detail=PP_WORD("同行至琥珀色控制台","Walk to the amber console together");break;
    case 9: Goal={4010,1900,121};Task=PP_WORD("在东侧控制台同步脉冲","Match pulses at the east console");Detail=S->CanWork()?PP_WORD("远端就绪   /   等待接入","Other end ready   /   Connect"):PP_WORD("同伴正在接管稳压阀","Partner taking the regulator");break;
    case 10:Task=PP_WORD("取出应急伴热管","Get the heat trace");Detail=PP_WORD("两人靠近   /   补给箱","Both crew at the supply crate");break;
    case 11:Task=PP_WORD("让同伴留在上游操作阀门","Leave your partner at the inlet");Detail=PP_WORD("同行至断管   /   靠近时长按 F","Go to the broken pipe   /   Hold F");break;
    case 12:Task=PP_WORD("独自开启下游泄压阀","Open the relief valve alone");Detail=S->CanWork()?PP_WORD("上游就绪   /   保持三秒","Inlet ready   /   Hold for 3 seconds"):PP_WORD("等待上游接通","Wait for the inlet connection");break;
    case 13:Task=C==3?PP_WORD("让驾驶员放飞吊索无人机","Ask the pilot to fly the sling"):C==2?PP_WORD("和地质学家分析撞坑岩层","Study the crater with the geologist"):PP_WORD("让机械师接通小车加热器","Have the mechanic heat the bit");Detail=PP_WORD("与同伴一起找到作业箱","Find the equipment case together");break;
    case 14:
        Task=Wake==EWake::Male?PP_WORD("用检修机释放钻头","Free the bit with the rover"):PP_WORD("用探针分离卤水","Separate brine with the probe");
        Detail=S->FieldJob<8.f?PP_FORMAT("同伴作业中    %.0f %%","Partner working    %.0f %%",S->FieldJob*12.5f):PP_WORD("按 Q 启用本人工具   /   钻杆旁长按 F","Q  Your tool   /   Hold F by the shaft");break;
    case 15:Task=PP_WORD("两人合力提起换热芯","Lift the core together");Detail=PP_WORD("收回设备，等同伴抵达","Stow tools and wait for your partner");break;
    case 16:Goal={2827,2511,124};Task=PP_WORD("为休眠舱装回换热芯","Fit the cryopod heat exchanger");Detail=PP_WORD("两人共同安装","Both crew needed");break;
    case 17:Goal={2827,2511,124};Task=PP_WORD("分配余热","Route spare heat");Detail=PP_WORD("苗床   /   远程信标","Seed bed   /   Beacon");break;
    case 18:Goal=S->ToDeck(S->Partner->Anchor());Task=PP_WORD("回到同伴身边交谈","Talk to your partner");Detail=S->Allocation==1?PP_WORD("苗床已通电","Grow lights on"):PP_WORD("远程信标已接通","Beacon online");break;
    default:Goal=L;Task=PP_WORD("第二章完成   ·   自由探索","Chapter 2 complete   ·   Free roam");Detail=PP_WORD("第三舱生命体征稳定","Pod three stable");break;
    }
    if(S->Partner && S->Partner->Stationed)Detail=PP_WORD("同伴已留守   /   按 T 召回","Partner waiting   /   T to recall");
    else if(M!=19 && !S->LockedCrew() && !S->PairReady(481.) && (Goal-(Outdoors?P:L)).Size2D()<391.)Detail=PP_WORD("等同伴跟上，再一起操作","Wait for your partner to catch up");
}
