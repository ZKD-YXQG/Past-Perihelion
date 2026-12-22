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
        Notify(TEXT("融冰完成。穿过隔板下方，找到左侧地面的 03 号联轴器。"));break;
    case 25:
        S->Trail.Drive=4;Cue(TEXT("Bypass"));Source(TEXT("BeamCreak"),S->Aboard(-772,1788,196),.36f);
        Notify(TEXT("隔板正升起。按 Q 断开检修机，亲自到机房尽头启动飞轮。"));break;
    case 26:
        S->Trail.Drive=5;Cue(TEXT("Reactor"),.81f);S->Shock=.011f;
        Notify(TEXT("飞轮转速稳定。两只休眠舱正在争用一组热交换器。返回观测台选择唤醒对象。"));break;
    case 27:
        S->RestoreMain();Cursor(true);Cue(TEXT("Accept"));break;
    case 16:
        S->Trail.Suit=true;Cue(TEXT("Lock"));
        Notify(TEXT("航天服密封通过。外环已经断了，先试试内侧的隔离板。"));break;
    case 17:Menu(EPanel::Tuner);break;
    case 18:Menu(EPanel::Grid);break;
    case 19:Menu(EPanel::Shelter);break;
    case 20:
        S->Trail.Mast=true;Cue(TEXT("Carrier"));
        Notify(Crew==3?TEXT("驾驶员   /   我把吊索挂上了。沿桅杆朝船走，十四号箱里有卸扣。"):
            Crew==2?TEXT("地质学家   /   这里的冻土下有岩盘。去十四号箱拿长锚，穿过上面的软层。"):
                     TEXT("机械师   /   压力上来了！在十四号箱拿根钢缆，我们就能把门拉开。"));break;
    case 21:
        S->Trail.Cache=true;Cue(TEXT("Accept"));
        Notify(TEXT("物资已固定在背架上。从蓝灯下的断板爬回观测舱，提交修复方案。"));break;
    case 22:{
        const int32 Found=RecordNear();
        if(Found>=0){SelectedLog=Found;S->Trail.Records|=1<<Found;Cue(TEXT("Scan"));Menu(EPanel::Chart);}
        break;}
    case 14:
        S->Jam=2;Cue(TEXT("Bypass"));Notify(TEXT("液压已卸载。沿管路回到破口，手动引爆应急破冰栓。"));break;
    case 15:
        S->CycleAirlock();Cue(TEXT("Seal"),.52f);Source(TEXT("VentBurst"),S->Aboard(1220,-321,141),.89f);break;
    case 7:
        S->bDecoded=true;Cue(TEXT("Scan"));
        Notify(Rover?TEXT("R-01   /   已断开短路的加热器。切回本人，取走记录器。"):TEXT("探针   /   发现合金外壳。已标出最薄的冰层，可以取回记录器。"));break;
    case 8:
        Cue(Crew==1?TEXT("Deploy"):TEXT("Scan"));
        if(S->Mission==1){
            S->SetMission(2);
            Notify(Crew==3?TEXT("驾驶员   /   第一张图有重影。降低高度，看看北侧断口下面。"):
                Crew==2?TEXT("地质学家   /   这块冰含盐，承不住船体。再去另一块露头找致密岩芯。"):
                         TEXT("机械师   /   这边的继电器亮了。把小车开到下一组，替我闭合回路。"));
        }else{
            S->SetMission(3);
            Notify(Crew==3?TEXT("驾驶员   /   龙骨还能用。我得把吊索挂到北侧的断桅上，帮我稳住高度。"):
                Crew==2?TEXT("地质学家   /   玄武岩。去断桅下面再测一次，看看冰层够不够薄。"):
                         TEXT("机械师   /   千斤顶有电了。到北侧断桅底下，稳住小车，我来接油管。"));
        }
        break;
    case 9:
        S->SetMission(4);Cue(TEXT("Reactor"));
        Notify(Crew==3?TEXT("第二章   /   按航拍图避开裂口。先解除东侧隔离门的联锁。"):
            Crew==2?TEXT("第二章   /   锚点承重合格。先去东侧隔离门固定支架。"):
                     TEXT("第二章   /   液压回路稳定。先从东侧隔离门接入供压。"));break;
    case 10:
        S->SetMission(5);Cue(TEXT("Lock"));Notify(TEXT("隔离门已开启。沿蓝灯进入走廊，接通右侧的应急绞盘。"));break;
    case 11:
        S->SetMission(6);Cue(TEXT("Seal"));Source(TEXT("BeamCreak"),S->Aboard(1840,56,128),.65f,.73f);Notify(TEXT("舱压已平衡。走廊净空恢复，前往另一端与同伴会合。"));break;
    case 12:
        S->SetMission(7);if(S->Partner)S->Partner->Salute=1.83f;Cue(TEXT("Accept"));
        Notify(Crew==3?TEXT("驾驶员   /   上一次见到你，舷窗外还是星星。下次起飞，我来掌舵。"):
            Crew==2?TEXT("地质学家   /   我带出了种子。等找到赤道，我们试着种第一盆麦子。"):
                     TEXT("机械师   /   终于不用借着摄像头看你了。下一步，把第三个人带回来。"));break;
    }
}
void APPPilot::Guide(FString& Task,FVector& Goal,FString& Detail)const{
    auto* S=Ship();const int M=S->Mission,C=S->Companion;
    const FVector Door(1221,-370,115),Desk(965,220,116);
    Goal=Door;
    if(M>=7){WatchObjective(Task,Goal,Detail);return;}
    if(S->Stage()==ERepairStage::Dark){
        if(S->Trail.Aux==1){
            Goal={-526,264,124};Task=TEXT("取出 07 区的跨接线");
            Detail=TEXT("休眠舱旁   /   拉开橙色维修抽屉");return;
        }
        Goal={-40,-230,145};
        Task=S->Trail.Aux==2?TEXT("给循环泵和门控接线"):TEXT("检查 01 号备用配电台");
        Detail=S->Trail.Aux==2?TEXT("备用母线最多承受 3 A"):TEXT("主线烧毁   /   先隔离故障段");return;
    }
    if(S->Stage()==ERepairStage::Powered){
        Goal={345,193,135};Task=TEXT("调平 07 号舱门内外压差");
        Detail=FString::Printf(TEXT("观测舱  %d kPa    /    休眠区  96 kPa"),S->Trail.Pressure);return;
    }
    if(S->Stage()!=ERepairStage::Safe){
        Goal=S->Stage()==ERepairStage::Dark?FVector(-40,-255,124):S->Stage()==ERepairStage::Powered?FVector(352,193,128):FVector(840,0,125);
        Task=S->Objective();Detail=TEXT("舰载 AI  /  其余两舱仍在休眠");return;
    }
    const auto& T=S->Trail;
    if(!T.Suit){Goal=FVector(621,277,116);Task=TEXT("取下舱外生命保障背包");Detail=TEXT("观测舱右侧  /  双氧瓶装备架");return;}
    if(!S->bAirlock && S->Jam==1){
        Task=TEXT("切断卡死的液压回路");Goal=FVector(545,-318,125);Detail=TEXT("观测窗左侧   /   琥珀色旁通阀");return;
    }
    if(!S->bAirlock && S->Jam==2){Task=TEXT("启动破冰栓");Detail=TEXT("远离喷口   /   拉下释放柄");return;}
    if(!S->bAirlock){Task=TEXT("测试歪斜的隔离板");Detail=TEXT("观测窗右端   /   琥珀色锁扣");return;}
    const int Next=S->Landmark();
    if(!S->bOutside && Next!=INDEX_NONE){
        Task=M?TEXT("出舱，与同伴协作"):TEXT("从破口沿断板下到雪地");
        Detail=M?TEXT("沿原路下到冰原"):TEXT("出舱后按 M 查看地形");
        Goal=FVector(1221,-692,38);return;
    }
    if(S->bOutside && Next==INDEX_NONE){
        const FVector FromHut=GetActorLocation()-S->GetActorLocation()-S->Station(PPField::Refuge);
        if(FMath::Abs(FromHut.X)<322 && FMath::Abs(FromHut.Y)<380){
            Goal=S->Station(PPField::Refuge)+FVector(0,407,132);
            Task=TEXT("从避风舱后门返回星舰");Detail=TEXT("绕开主机   /   穿过两条蓝灯");return;
        }
        const FVector Local=GetActorLocation()-S->GetActorLocation();
        const bool AtLip=Local.Y>-1830 && FMath::Abs(Local.X-1220)<245;
        Goal=AtLip?S->Deck({1221,-215,116}):FVector(1215,-1697,53);
        Task=AtLip?TEXT("沿断板返回观测舱"):TEXT("返回船体破口下方");
        Detail=Rover?TEXT("收回远程设备，再沿原路返回"):TEXT("冷蓝色灯光  /  倾斜的舱口");return;
    }
    if(Next!=INDEX_NONE){
        Goal=S->Station(Next)+FVector(0,0,110);
        if(Next==PPField::Uplink){
            Task=TEXT("校准落在冰原的中继天线");Detail=TEXT("橙灯  /  寻回记录器信号");return;
        }
        if(Next==PPField::Recorder){
            Goal=S->Beacon();Task=S->bDecoded?TEXT("本人取回飞行记录器"):Wake==EWake::Male?TEXT("派检修机隔离记录器短路"):TEXT("用地质探针定位埋藏深度");
            Detail=S->bDecoded?TEXT("收回设备  /  长按 F 回收"):Wake==EWake::Male?
                TEXT("靠近至 60 米内再按 Q 放出小车"):TEXT("Q 启用工具  /  靠近后长按 F");return;
        }
        if(Next==PPField::Salvage){SalvageGuide(Task,Goal,Detail);return;}
        if(Next==PPField::Transformer){
            const auto Exit=S->InTube(GetActorLocation()-S->GetActorLocation());
            if(FMath::Abs(Exit.X)<295 && Exit.Y<1190 && Exit.Y>-1010 && Exit.Z<329){
                Task=TEXT("带上保温箱，沿黄线离开断廊");Goal=S->AtTube({0,1297,83});Detail=TEXT("穿过已升起的隔板");return;
            }
            Task=TEXT("从变流器拆下主电芯");Detail=TEXT("三联储能罐   /   均衡两路负载");return;
        }
        if(Next==PPField::Refuge){
            Task=TEXT("把电芯带进避风舱预热");Detail=TEXT("从橙色舱壳开口进入   /   可回温");return;
        }
        if(Next==PPField::Mast){
            Task=C==3?TEXT("在断桅上方挂接吊索"):C==2?TEXT("测定断桅下的冻土厚度"):TEXT("在断桅处接回液压油管");
            Detail=SurveyLock>0.f?TEXT("保持静止   /   稳定后长按 F"):
                C==3?TEXT("无人机悬停   /   高度 15 至 20 米"):
                C==2?TEXT("E 探针   /   靠近后保持静止"):TEXT("E 检修机   /   停在桅杆基座旁");return;
        }
        if(Next==PPField::Cache){
            Task=TEXT("在 14 号物资箱回收零件");
            Detail=C==3?TEXT("本人取回索具卸扣"):C==2?TEXT("本人取回岩层长锚"):TEXT("本人取回牵引钢缆");return;
        }
    }
    if(!M){
        const auto V=S->ToDeck(ViewPosition()-S->GetActorLocation());
        switch(T.Drive){
        case 0:
            Task=TEXT("在观测台装入主电芯");Goal=Desk;Detail=TEXT("接入记录器   /   抢救一段缓存");break;
        case 1:
            Goal=V.Y<335?FVector(798,365,125):FVector(785,2176,136);
            Task=V.Y<335?TEXT("进入 05 号检修舱"):TEXT("接通动力舱的冷却旁路");
            Detail=V.Y<335?TEXT("装备架和观测台之间的窄门"):TEXT("穿过管廊  /  三联泵组控制台");break;
        case 2:case 3:
            Goal=V.Y<1140?FVector(798,1411,96):T.Drive==2||V.X>-875?FVector(-819,1825,63):FVector(-1344,2089,57);
            Task=!Rover?TEXT("在动力舱放出检修机"):T.Drive==2?TEXT("用热喷嘴破开结冰层"):TEXT("穿过隔板，复位联轴器");
            Detail=!Rover?TEXT("Q 接管本舱检修机"):T.Drive==2?TEXT("到达隔板下沿后长按 F"):TEXT("沿地面找到 03 号指示灯");break;
        case 4:
            Goal=V.X>-859?FVector(-843,1822,107):FVector(-2621,1811,134);
            Task=Rover?TEXT("切回本人，进入飞轮室"):TEXT("启动储能飞轮");
            Detail=Rover?TEXT("按 Q 收回小车"):TEXT("走到尽头  /  长按 F 直至转速稳定");break;
        default:
            Goal=V.X<-851?FVector(-821,1822,106):V.Y>1300&&FMath::Abs(V.X-798)>119?FVector(798,1679,109):
                V.Y>431?FVector(798,354,104):Desk;
            Task=TEXT("返回观测台恢复主供电");Detail=TEXT("沿灯带返回   /   仅够再唤醒一人");break;
        }
        if(T.Drive>1 && V.Y<323){Task=TEXT("返回 05 号检修舱");Goal=FVector(798,366,108);}
        return;
    }
    if(M<=2){
        Goal=S->Site(M);
        Task=C==3?(M==1?TEXT("航拍断裂龙骨  ·  高空"):TEXT("辨认承重节点  ·  低空")):
             C==2?(M==1?TEXT("测定蓝冰的盐度"):TEXT("采集玄武岩岩芯")):
                  (M==1?TEXT("替换东侧继电器"):TEXT("闭合液压供电回路"));
        Detail=C==3?(M==1?TEXT("E 无人机  /  升至 12 米以上"):TEXT("E 无人机  /  降到 6 米以下")):
               C==2?TEXT("E 地质探针  /  扫描后长按 F"):TEXT("靠近后按 E 放出检修机");return;
    }

    if(M==3){Goal=Desk;Task=C==3?TEXT("在观测台叠合航拍图"):C==2?TEXT("在观测台验算地层载荷"):TEXT("在观测台测试液压回路");Detail=TEXT("提交结果后进入第二章");}
    if(M==4){Goal=FVector(1230,152,128);Task=TEXT("修复东侧隔离门");Detail=TEXT("观测舱  /  靠近蓝色面板");}
    if(M==5){Goal=FVector(1770,81,127);Task=TEXT("启动绞盘，升起变形隔板");Detail=TEXT("走廊  /  琥珀色控制器");}
    if(M>=6){Goal=FVector(2220,0,145);Task=M==6?TEXT("走到同伴面前，长按 F 交谈"):TEXT("会合完成  ·  自由探索");Detail=TEXT("第三位船员仍在休眠");}
}
