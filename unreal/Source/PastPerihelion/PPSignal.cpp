#include "PPShip.h"
#include "VigilCrew.h"
#include "Components/CapsuleComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void APPShip::Report(const FString& Line,float Seconds){
    Message=Line;MessageUntil=GetWorld()->GetTimeSeconds()+Seconds;
}
#include "RiftMap.h"
FVector APPShip::Station(int32 Index){
    const auto P=PPField::XY[FMath::Clamp(Index,0,int(PPField::Count)-1)];
    return FVector(P.X,P.Y,Height(P.X,P.Y));
}
FVector APPShip::Beacon(){return Station(PPField::Recorder)+FVector(0,0,62);}
bool APPShip::NearSurvey(double X,double Y){
    return PPField::Nearest(X,Y)<770 || PPField::Path(X,Y);
}
FVector APPShip::Site(int32 Index)const{
    return Station(PPField::WestPump+2*(FMath::Clamp(Companion,1,3)-1)+(Index==1?0:1))+FVector(0,0,60);
}
void APPShip::BuildPassage(){
    const FLinearColor Metal(.12f,.18f,.23f),Dark(.026f,.04f,.07f),Blue(.21f,1.8f,2.5),Gold(3,.73f,.11f);
    auto B=[&](double X,double Y,double Z,double W,double D,double H,FLinearColor C,bool Solid=false){
        auto* Piece=Shape(Cube,FVector(X,Y,Z),FVector(W,D,H),C,Solid);
        auto* M=UMaterialInstanceDynamic::Create(C==Blue||C==Gold?Glow.Get():Alloy.Get(),this);
        M->SetVectorParameterValue(TEXT("Color"),C==Metal?C*4.f:C);Piece->SetMaterial(0,M);
        return Piece;
    };
    B(1845,0,-12,1050,278,24,Metal,true);
    B(1845,0,261,1050,278,30,Dark,true);
    B(2360,0,125,22,278,260,Metal,true);
    for(int Side:{-1,1}){
        if(Side<0)B(1845,-129,126,1050,20,258,Metal,true);
        else{B(1654,129,126,668,20,258,Metal,true);B(2331,129,126,67,20,258,Metal,true);}
    }
    for(int X:{1440,1730,2130,2270})Lamp(FVector(X,0,193),FLinearColor(.58f,.82f,1),1920,336);
    Lamp({1791,49,169},FLinearColor(1,.443f,.168f),1180,291);
    auto Mount=[this](const TCHAR* Mesh,FVector At,FRotator Rotation=FRotator::ZeroRotator){
        auto* M=MountModel(this,Mesh);
        if(M){
            M->AttachToComponent(DeckRoot,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            M->SetRelativeLocationAndRotation(At,Rotation);
        }
        return M;
    };
    Mount(TEXT("RelayHall"),FVector::ZeroVector);
    Hoist=Mount(TEXT("RelayDrum"),{1770,61,103});
    Fold=Mount(TEXT("RelayCrush"),{1890,0,120});
    EastPort=Mount(TEXT("RelayPort"),{1330,0,0},FRotator(0,90,0));
    EastStarboard=Mount(TEXT("RelayStarboard"),{1330,0,0},FRotator(0,90,0));
    for(auto* M:{EastPort.Get(),EastStarboard.Get()})if(M)M->SetRelativeScale3D({.904,.819,.942});
    Gate=B(1330,0,120,20,228,240,Metal,true);
    Bulkhead=B(1890,0,120,19,238,240,Dark,true);
    auto* Winch=B(1770,98,97,90,31,121,Metal,true);
    for(auto* M:{Gate.Get(),Bulkhead.Get(),Winch}){M->SetVisibility(false);M->SetCastShadow(false);}
    B(1230,172,104,78,34,131,Metal,true);B(1230,152,128,48,5,11,Blue);
    for(int Side:{-1,1})B(2344,Side*78,145,7,6,147,Blue);
}
void APPShip::PassageDrive(){
    const double Open=121.*FMath::SmoothStep(.078f,.99f,GateLift);
    if(EastPort)EastPort->SetRelativeLocation({1330,-Open,0});
    if(EastStarboard)EastStarboard->SetRelativeLocation({1330,Open,0});
    if(Gate)Gate->SetRelativeLocation({1330,0,GateLift>.82f?387.:120.});
    const double P=FMath::SmoothStep(.073f,.971f,BraceLift);
    if(Fold)Fold->SetRelativeLocationAndRotation(
        {1890.+3.*FMath::Sin(BraceLift*16.)*FMath::Sin(BraceLift*PI),0,120.+268.*P},
        FRotator(-3.1*(1-P),0,1.054*(1-P)));
    if(Hoist)Hoist->SetRelativeRotation(FRotator(0,0,923.*P));
    if(Bulkhead)Bulkhead->SetRelativeLocation({1890,0,120.+268.*P});
}
void APPShip::SetMission(int32 Value){
    Mission=Value;
    if(Mission>=6 && !Guest){
        FActorSpawnParameters Args;
        Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Partner=GetWorld()->SpawnActor<AVigilCrew>(AVigilCrew::StaticClass(),Aboard(2222,1,101),FRotator(0,180,0),Args);
        if(Partner){
            Guest=NewObject<USceneComponent>(Partner);
            Partner->AddInstanceComponent(Guest);Guest->SetupAttachment(Partner->GetRootComponent());Guest->RegisterComponent();
            Partner->Fit(this,Companion);
            Guest->SetVisibility(false,true);Partner->Salute=2.2f;
        }
    }
}
void APPShip::Restore(const UPPLogbook* Record){
    Loop.Stage=static_cast<ERepairStage>(Record->Stage);
    Trail=Record->Trail;
    // Earlier expeditions already completed these repairs. Never require a return
    // to the pod room or silently rewind the current objective.
    if(Record->Schema<6){
        if(Loop.Stage>=ERepairStage::Powered){Trail.Aux=3;Trail.Links=PPCold::Pump|PPCold::Door;}
        if(Loop.Stage>=ERepairStage::HatchOpen)Trail.Pressure=PPCold::Target;
    }
    if(Trail.Cell||Trail.Shunt||Trail.Drive||Record->Crew>0)Trail.Carrier=4;
    RestoreSalvage();
    Jam=(Record->Flags>>5)&3;
    RestoreColdStore();
    Companion=Record->Crew;bAirlock=(Record->Flags&1)!=0;bOutside=(Record->Flags&2)!=0;
    bSurveyed=(Record->Flags&4)!=0;bMainPower=(Record->Flags&8)!=0;bDecoded=(Record->Flags&16)!=0;
    SetMission(Record->Progress);Effects();RestoreDrive();
    Allocation=Record->Allocation;MedicalPins=Record->MedicalPins;FieldJob=Record->FieldJob;
    if(Mission>=7){
        WardLift=1.f;WardDoor->SetRelativeLocation({2147,157,413});
        if(Partner && Record->HasPartner){
            Partner->Recover(GetActorLocation()+Record->PartnerLocal);
            Partner->Assign(LockedCrew());Partner->Stationed=Record->WaitHere&&!LockedCrew();
            Partner->PathTaken=Record->ReturnPath;Partner->Salute=0;
        }
    }
    if(Loop.Stage>=ERepairStage::HatchOpen){DoorLift=1;DoorTrack(1.f);}
    if(bAirlock){Seal.Clear();OuterLift=1;OuterDoor->SetRelativeLocation(FVector(1221,-370,417));OuterDoor->SetVisibility(false,true);}
    if(Mission>=5)GateLift=1;
    if(Mission>=6){BraceLift=1;if(Guest)Guest->SetVisibility(true,true);}
    PassageDrive();
}
void APPPilot::Notify(const FString& Text){if(auto* S=Ship())S->Report(Text);}
void APPPilot::Resolve(int32 Id){
    auto* S=Ship();const int32 Crew=S->Companion;
    if(Id>=41&&Id<=45){SalvageUse(Id);return;}
    if(Id>=28){WatchAction(Id);return;}
    switch(Id){
    case 23:Menu(EPanel::Coolant);break;
    case 24:
        S->ValveIce.Strike(S->Aboard(-826,1825,58),FVector(0,0,61),FVector(-1,.13,.05),320,1160);
        S->Trail.Drive=3;Source(TEXT("VentBurst"),S->Aboard(-755,1801,66),.86f);
        Notify(PP_WORD("融冰完成。穿过隔板下方，找到左侧地面的 03 号联轴器。","Thawed. Go under the partition. Find coupling 03 on the floor to your left."));break;
    case 25:
        S->Trail.Drive=4;Cue(TEXT("Bypass"));Source(TEXT("BeamCreak"),S->Aboard(-772,1788,196),.36f);
        Notify(PP_WORD("隔板正升起。按 Q 断开检修机，亲自到机房尽头启动飞轮。","Partition rising. Press Q to return. Start the flywheel at the far end in person."));break;
    case 26:
        S->Trail.Drive=5;Cue(TEXT("Reactor"),.81f);S->Shock=.011f;
        Notify(PP_WORD("飞轮转速稳定。两只休眠舱正在争用一组热交换器。返回观测台选择唤醒对象。","Flywheel steady. Two pods share one exchanger. Return to observation to choose who wakes."));break;
    case 27:
        S->RestoreMain();Cursor(true);Cue(TEXT("Accept"));break;
    case 16:
        S->Trail.Suit=true;Cue(TEXT("Lock"));
        Notify(PP_WORD("航天服密封通过。外环已经断了，先试试内侧的隔离板。","Suit sealed. Outer ring severed. Try the inner partition first."));break;
    case 17:Menu(EPanel::Tuner);break;
    case 18:Menu(EPanel::Grid);break;
    case 19:Menu(EPanel::Shelter);break;
    case 20:
        S->Trail.Mast=true;Cue(TEXT("Carrier"));
        Notify(Crew==3?PP_WORD("驾驶员   /   我把吊索挂上了。沿桅杆朝船走，十四号箱里有卸扣。","Pilot   /   Sling attached. Follow the mast toward the ship. Crate 14 has a shackle."):
            Crew==2?PP_WORD("地质学家   /   这里的冻土下有岩盘。去十四号箱拿长锚，穿过上面的软层。","Geologist   /   Bedrock under the permafrost. Get a long anchor from Crate 14 to reach it."):
                     PP_WORD("机械师   /   压力上来了！在十四号箱拿根钢缆，我们就能把门拉开。","Mechanic   /   Pressure's up! Get a cable from Crate 14 and we can pull the door open."));break;
    case 21:
        S->Trail.Cache=true;Cue(TEXT("Accept"));
        Notify(PP_WORD("物资已固定在背架上。从蓝灯下的断板爬回观测舱，提交修复方案。","Gear secured. Climb the ramp under the blue lights. Submit the repair plan in observation."));break;
    case 22:{
        const int32 Found=RecordNear();
        if(Found>=0){SelectedLog=Found;S->Trail.Records|=1<<Found;Cue(TEXT("Scan"));Menu(EPanel::Chart);}
        break;}
    case 14:
        S->Jam=2;Cue(TEXT("Bypass"));Notify(PP_WORD("液压已卸载。沿管路回到破口，手动引爆应急破冰栓。","Hydraulics vented. Follow the pipe to the breach. Fire the emergency ice bolt."));break;
    case 15:
        S->CycleAirlock();Cue(TEXT("Seal"),.52f);Source(TEXT("VentBurst"),S->Aboard(1220,-321,141),.89f);break;
    case 7:
        S->bDecoded=true;Cue(TEXT("Scan"));
        Notify(Rover?PP_WORD("R-01   /   已断开短路的加热器。切回本人，取走记录器。","R-01   /   Shorted heater isolated. Return to helmet view and collect the recorder."):PP_WORD("探针   /   发现合金外壳。已标出最薄的冰层，可以取回记录器。","Probe   /   Alloy casing found. Thinnest ice marked. Retrieve the recorder."));break;
    case 8:
        Cue(Crew==1?TEXT("Deploy"):TEXT("Scan"));
        if(S->Mission==1){
            S->SetMission(2);
            Notify(Crew==3?PP_WORD("驾驶员   /   第一张图有重影。降低高度，看看北侧断口下面。","Pilot   /   Double image. Drop lower. Check under the north break."):
                Crew==2?PP_WORD("地质学家   /   这块冰含盐，承不住船体。再去另一块露头找致密岩芯。","Geologist   /   Salty ice won't hold the hull. Find a dense core at the other outcrop."):
                         PP_WORD("机械师   /   这边的继电器亮了。把小车开到下一组，替我闭合回路。","Mechanic   /   The relay lit up. Drive to the next one and close the circuit for me."));
        }else{
            S->SetMission(3);
            Notify(Crew==3?PP_WORD("驾驶员   /   龙骨还能用。我得把吊索挂到北侧的断桅上，帮我稳住高度。","Pilot   /   The keel can take it. Hold steady over the broken north mast. I'll hook the sling."):
                Crew==2?PP_WORD("地质学家   /   玄武岩。去断桅下面再测一次，看看冰层够不够薄。","Geologist   /   Basalt. Probe under the mast. Let's see if the ice is thin enough."):
                         PP_WORD("机械师   /   千斤顶有电了。到北侧断桅底下，稳住小车，我来接油管。","Mechanic   /   The jack has power. Park at the foot of the north mast. I'll connect the hose."));
        }
        break;
    case 9:
        S->SetMission(4);Cue(TEXT("Reactor"));
        Notify(Crew==3?PP_WORD("第二章   /   按航拍图避开裂口。先解除东侧隔离门的联锁。","Chapter 2   /   Follow the aerial map around the gap. Release the east door interlock."):
            Crew==2?PP_WORD("第二章   /   锚点承重合格。先去东侧隔离门固定支架。","Chapter 2   /   Anchor load verified. Fit the brace at the east door."):
                     PP_WORD("第二章   /   液压回路稳定。先从东侧隔离门接入供压。","Chapter 2   /   Hydraulics stable. Connect pressure at the east door."));break;
    case 10:
        S->SetMission(5);Cue(TEXT("Lock"));Notify(PP_WORD("隔离门已开启。沿蓝灯进入走廊，接通右侧的应急绞盘。","Door open. Follow the blue lights. Power the emergency winch on the right."));break;
    case 11:
        S->SetMission(6);Cue(TEXT("Seal"));Source(TEXT("BeamCreak"),S->Aboard(1840,56,128),.65f,.73f);Notify(PP_WORD("舱压已平衡。走廊净空恢复，前往另一端与同伴会合。","Pressure matched. Corridor clear. Meet your partner at the far end."));break;
    case 12:
        S->SetMission(7);if(S->Partner)S->Partner->Salute=1.83f;Cue(TEXT("Accept"));
        Notify(Crew==3?PP_WORD("驾驶员   /   上一次见到你，舷窗外还是星星。下次起飞，我来掌舵。","Pilot   /   Last time I saw you, there were stars in the window. Next launch, I'm at the helm."):
            Crew==2?PP_WORD("地质学家   /   我带出了种子。等找到赤道，我们试着种第一盆麦子。","Geologist   /   I brought the seeds. When we reach the equator, let's plant some wheat."):
                     PP_WORD("机械师   /   终于不用借着摄像头看你了。下一步，把第三个人带回来。","Mechanic   /   Finally, I can see you without a camera. Now let's get the third one back."));break;
    }
}
void APPPilot::Guide(FString& Task,FVector& Goal,FString& Detail)const{
    auto* S=Ship();const int M=S->Mission,C=S->Companion;
    const FVector Door(1221,-370,115),Desk(965,220,116);
    Goal=Door;
    if(M>=7){WatchObjective(Task,Goal,Detail);return;}
    if(S->Stage()==ERepairStage::Dark){
        if(S->Trail.Aux==1){
            Goal={-526,264,124};Task=PP_WORD("取出 07 区的跨接线","Get the jumper in bay 07");
            Detail=PP_WORD("休眠舱旁   /   拉开橙色维修抽屉","Orange drawer by the pod");return;
        }
        Goal={-40,-230,145};
        Task=S->Trail.Aux==2?PP_WORD("给循环泵和门控接线","Wire the pump and door"):PP_WORD("检查 01 号备用配电台","Inspect reserve panel 01");
        Detail=S->Trail.Aux==2?PP_WORD("备用母线最多承受 3 A","Reserve bus limit   /   3 A"):PP_WORD("主线烧毁   /   先隔离故障段","Burnt main   /   Isolate it first");return;
    }
    if(S->Stage()==ERepairStage::Powered){
        Goal={345,193,135};Task=PP_WORD("调平 07 号舱门内外压差","Equalize hatch 07");
        Detail=PP_FORMAT("观测舱  %d kPa    /    休眠区  96 kPa","Observation  %d kPa    /    Cryo  96 kPa",S->Trail.Pressure);return;
    }
    if(S->Stage()!=ERepairStage::Safe){
        Goal=S->Stage()==ERepairStage::Dark?FVector(-40,-255,124):S->Stage()==ERepairStage::Powered?FVector(352,193,128):FVector(840,0,125);
        Task=S->Objective();Detail=PP_WORD("舰载 AI  /  其余两舱仍在休眠","Ship AI   /   Two pods in stasis");return;
    }
    const auto& T=S->Trail;
    if(!T.Suit){Goal=FVector(621,277,116);Task=PP_WORD("取下舱外生命保障背包","Take the life support pack");Detail=PP_WORD("观测舱右侧  /  双氧瓶装备架","Twin tanks by the right wall");return;}
    if(!S->bAirlock && S->Jam==1){
        Task=PP_WORD("切断卡死的液压回路","Vent the jammed hydraulics");Goal=FVector(545,-318,125);Detail=PP_WORD("观测窗左侧   /   琥珀色旁通阀","Amber valve left of the window");return;
    }
    if(!S->bAirlock && S->Jam==2){Task=PP_WORD("启动破冰栓","Fire the ice bolt");Detail=PP_WORD("远离喷口   /   拉下释放柄","Stand clear   /   Pull the handle");return;}
    if(!S->bAirlock){Task=PP_WORD("测试歪斜的隔离板","Try the warped partition");Detail=PP_WORD("观测窗右端   /   琥珀色锁扣","Amber latch right of the window");return;}
    const int Next=S->Landmark();
    if(!S->bOutside && Next!=INDEX_NONE){
        Task=M?PP_WORD("出舱，与同伴协作","Go outside to help your partner"):PP_WORD("从破口沿断板下到雪地","Take the broken ramp down");
        Detail=M?PP_WORD("沿原路下到冰原","Retrace your route to the ice"):PP_WORD("出舱后按 M 查看地形","M   Check terrain outside");
        Goal=FVector(1221,-692,38);return;
    }
    if(S->bOutside && Next==INDEX_NONE){
        const FVector FromHut=GetActorLocation()-S->GetActorLocation()-S->Station(PPField::Refuge);
        if(FMath::Abs(FromHut.X)<430 && FMath::Abs(FromHut.Y)<473){
            const bool Clear=FromHut.Y<-287;
            Goal=S->Station(PPField::Refuge)+(Clear?FVector(534,-361,107):FVector(0,-380,108));
            Task=PP_WORD("从救生舱断口原路出去","Exit through the pod breach");Detail=PP_WORD("沿舱壳外侧绕回星舰   /   留意蓝灯","Go around the shell toward blue lights");return;
        }
        const FVector Local=GetActorLocation()-S->GetActorLocation();
        const bool AtLip=Local.Y>-1830 && FMath::Abs(Local.X-1220)<245;
        Goal=AtLip?S->Deck({1221,-215,116}):FVector(1215,-1697,53);
        Task=AtLip?PP_WORD("沿断板返回观测舱","Climb back to observation"):PP_WORD("返回船体破口下方","Return below the hull breach");
        Detail=Rover?PP_WORD("收回远程设备，再沿原路返回","Recall tools and retrace your steps"):PP_WORD("冷蓝色灯光  /  倾斜的舱口","Blue lights   /   Tilted hatch");return;
    }
    if(Next!=INDEX_NONE){
        Goal=S->Station(Next)+FVector(0,0,110);
        if(Next==PPField::Uplink){
            Task=PP_WORD("校准落在冰原的中继天线","Tune the fallen antenna");Detail=PP_WORD("橙灯  /  寻回记录器信号","Amber light   /   Find the recorder");return;
        }
        if(Next==PPField::Recorder){
            Goal=S->Beacon();Task=S->bDecoded?PP_WORD("本人取回飞行记录器","Get the flight recorder on foot"):Wake==EWake::Male?PP_WORD("派检修机隔离记录器短路","Use the rover to isolate the short"):PP_WORD("用地质探针定位埋藏深度","Probe the recorder's depth");
            Detail=S->bDecoded?PP_WORD("收回设备  /  长按 F 回收","Stow gear   /   Hold F to retrieve"):Wake==EWake::Male?
                PP_WORD("靠近至 60 米内再按 Q 放出小车","Within 60 m, press Q to deploy"):PP_WORD("Q 启用工具  /  靠近后长按 F","Q   Use tool   /   Hold F up close");return;
        }
        if(Next==PPField::Salvage){SalvageGuide(Task,Goal,Detail);return;}
        if(Next==PPField::Transformer){
            const auto Exit=S->InTube(GetActorLocation()-S->GetActorLocation());
            if(FMath::Abs(Exit.X)<295 && Exit.Y<1190 && Exit.Y>-1010 && Exit.Z<329){
                Task=PP_WORD("带上保温箱，沿黄线离开断廊","Follow yellow out with the case");Goal=S->AtTube({0,1297,83});Detail=PP_WORD("穿过已升起的隔板","Pass the raised partition");return;
            }
            Task=PP_WORD("从变流器拆下主电芯","Take the main cell");Detail=PP_WORD("三联储能罐   /   均衡两路负载","Three tanks   /   Balance both buses");return;
        }
        if(Next==PPField::Refuge){
            Task=PP_WORD("在救生舱残段内预热电芯","Warm the cell in the broken pod");Detail=PP_WORD("从橙色舱壳开口进入   /   可回温","Enter the orange shell to regain heat");return;
        }
        if(Next==PPField::Mast){
            Task=C==3?PP_WORD("在断桅上方挂接吊索","Hook the sling over the mast"):C==2?PP_WORD("测定断桅下的冻土厚度","Probe frost depth at the mast"):PP_WORD("在断桅处接回液压油管","Reconnect the mast hydraulics");
            Detail=SurveyLock>0.f?PP_WORD("保持静止   /   稳定后长按 F","Stay still   /   Hold F when stable"):
                C==3?PP_WORD("无人机悬停   /   高度 15 至 20 米","Hover between 15 and 20 m"):
                C==2?PP_WORD("E 探针   /   靠近后保持静止","E   Probe   /   Stand still nearby"):PP_WORD("E 检修机   /   停在桅杆基座旁","E   Rover   /   Park by the mast");return;
        }
        if(Next==PPField::Cache){
            Task=PP_WORD("在 14 号物资箱回收零件","Recover parts from Crate 14");
            Detail=C==3?PP_WORD("本人取回索具卸扣","Get the shackle on foot"):C==2?PP_WORD("本人取回岩层长锚","Get the long anchor on foot"):PP_WORD("本人取回牵引钢缆","Get the tow cable on foot");return;
        }
    }
    if(!M){
        const auto V=S->ToDeck(ViewPosition()-S->GetActorLocation());
        switch(T.Drive){
        case 0:
            Task=PP_WORD("在观测台装入主电芯","Fit the cell at observation");Goal=Desk;Detail=PP_WORD("接入记录器   /   抢救一段缓存","Link recorder   /   Save one buffer");break;
        case 1:
            Goal=V.Y<335?FVector(798,365,125):FVector(785,2176,136);
            Task=V.Y<335?PP_WORD("进入 05 号检修舱","Enter service bay 05"):PP_WORD("接通动力舱的冷却旁路","Bypass the frozen coolant line");
            Detail=V.Y<335?PP_WORD("装备架和观测台之间的窄门","Narrow door by the gear rack"):PP_WORD("穿过管廊  /  三联泵组控制台","Through the pipes to the pump console");break;
        case 2:case 3:
            Goal=V.Y<1140?FVector(798,1411,96):T.Drive==2||V.X>-875?FVector(-819,1825,63):FVector(-1344,2089,57);
            Task=!Rover?PP_WORD("在动力舱放出检修机","Deploy the engine bay rover"):T.Drive==2?PP_WORD("用热喷嘴破开结冰层","Thaw ice with the heat nozzle"):PP_WORD("穿过隔板，复位联轴器","Go under and reset the coupling");
            Detail=!Rover?PP_WORD("Q 接管本舱检修机","Q   Control the local rover"):T.Drive==2?PP_WORD("到达隔板下沿后长按 F","Hold F at the partition base"):PP_WORD("沿地面找到 03 号指示灯","Follow the floor to light 03");break;
        case 4:
            Goal=V.X>-859?FVector(-843,1822,107):FVector(-2621,1811,134);
            Task=Rover?PP_WORD("切回本人，进入飞轮室","Enter the flywheel room on foot"):PP_WORD("启动储能飞轮","Start the flywheel");
            Detail=Rover?PP_WORD("按 Q 收回小车","Q   Recall rover"):PP_WORD("走到尽头  /  长按 F 直至转速稳定","Far end   /   Hold F until stable");break;
        default:
            Goal=V.X<-851?FVector(-821,1822,106):V.Y>1300&&FMath::Abs(V.X-798)>119?FVector(798,1679,109):
                V.Y>431?FVector(798,354,104):Desk;
            Task=PP_WORD("返回观测台恢复主供电","Restore power at observation");Detail=PP_WORD("沿灯带返回   /   仅够再唤醒一人","Follow lights   /   One more can wake");break;
        }
        if(T.Drive>1 && V.Y<323){Task=PP_WORD("返回 05 号检修舱","Return to service bay 05");Goal=FVector(798,366,108);}
        return;
    }
    if(M<=2){
        Goal=S->Site(M);
        Task=C==3?(M==1?PP_WORD("航拍断裂龙骨  ·  高空","Image the keel from above"):PP_WORD("辨认承重节点  ·  低空","Find a support node down low")):
             C==2?(M==1?PP_WORD("测定蓝冰的盐度","Test blue ice salinity"):PP_WORD("采集玄武岩岩芯","Collect a basalt core")):
                  (M==1?PP_WORD("替换东侧继电器","Replace the east relay"):PP_WORD("闭合液压供电回路","Power the hydraulic circuit"));
        Detail=C==3?(M==1?PP_WORD("E 无人机  /  升至 12 米以上","E   Drone   /   Climb above 12 m"):PP_WORD("E 无人机  /  降到 6 米以下","E   Drone   /   Below 6 m")):
               C==2?PP_WORD("E 地质探针  /  扫描后长按 F","E   Probe   /   Hold F after scanning"):PP_WORD("靠近后按 E 放出检修机","Get close and press E for the rover");return;
    }

    if(M==3){Goal=Desk;Task=C==3?PP_WORD("在观测台叠合航拍图","Align aerial images on the console"):C==2?PP_WORD("在观测台验算地层载荷","Verify the ground load rating"):PP_WORD("在观测台测试液压回路","Test hydraulics at observation");Detail=PP_WORD("提交结果后进入第二章","Submit results to begin Chapter 2");}
    if(M==4){Goal=FVector(1230,152,128);Task=PP_WORD("修复东侧隔离门","Repair the east door");Detail=PP_WORD("观测舱  /  靠近蓝色面板","Observation   /   Blue panel");}
    if(M==5){Goal=FVector(1770,81,127);Task=PP_WORD("启动绞盘，升起变形隔板","Winch the partition up");Detail=PP_WORD("走廊  /  琥珀色控制器","Corridor   /   Amber control");}
    if(M>=6){Goal=FVector(2220,0,145);Task=M==6?PP_WORD("走到同伴面前，长按 F 交谈","Meet your partner and hold F"):PP_WORD("会合完成  ·  自由探索","Reunited   ·   Free roam");Detail=PP_WORD("第三位船员仍在休眠","Third crew member in stasis");}
}
