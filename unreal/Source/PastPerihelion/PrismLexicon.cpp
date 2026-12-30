// SPDX-License-Identifier: MIT
#include "PrismLexicon.h"
namespace EosText {
#define P7PAIR(Z,E) {TEXT(Z),TEXT(E)}
template<int N> const TCHAR* Pick(const Pair(&a)[N],int i){return 0<=i&&i<N?a[i].Get():TEXT("—");}
const TCHAR* Name(int32 i){
    static const Pair a[]={
        P7PAIR("沈牧","Mu Shen"),P7PAIR("叶乔","Qiao Ye"),P7PAIR("贺岚","Lan He"),
        P7PAIR("渡鸦 01","Rook 01"),P7PAIR("鹪鹩 02","Wren 02"),P7PAIR("鸢 03","Kite 03")};
    return Pick(a,i);
}
const TCHAR* Job(int32 i){
    static const Pair a[]={
        P7PAIR("程序员兼机械师","Systems mechanic"),P7PAIR("地质学家","Geologist"),P7PAIR("驾驶员兼宇航员","Flight officer"),
        P7PAIR("履带检修机","Crawler"),P7PAIR("低温作业机","Cold rig"),P7PAIR("重载检修机","Heavy rig")};
    return Pick(a,i);
}
const TCHAR* Aptitude(int32 i){
    static const Pair a[]={
        P7PAIR("抢修母线与机架。醒来后，所有检修机效率提高 9%。","Power and server repairs. All rigs work 9% faster."),
        P7PAIR("勘探、钻井与育种。净水增产 14%，温室增产 18%。","Drilling and cultivation. Water +14%, crops +18%."),
        P7PAIR("操控吊索无人机。全队行进提速 27%，更早探知寒潮。","Sling drone pilot. Team transit +27% and storm reports."),
        P7PAIR("自带应急电池，适合在断电区拆解残骸。","Backup cell. Can strip wreckage even during a blackout."),
        P7PAIR("电力通道恢复后上线，适合低温环境。","Online after the power link. Built for the cold."),
        P7PAIR("服务器整备后上线。与辅助智能共用一块机架。","Requires a server link. Shares a rack with the auxiliary AI.")};
    return Pick(a,i);
}
const TCHAR* Node(int32 i){
    static const Pair a[]={P7PAIR("导航","Guidance"),P7PAIR("供电","Power"),P7PAIR("屏障","Shield"),
        P7PAIR("算力","Compute"),P7PAIR("生命","Life"),P7PAIR("记忆","Memory")};
    return Pick(a,i);
}
const TCHAR* Region(int32 i){
    static const Pair a[]={P7PAIR("救生舱群","Lifeboat gallery"),P7PAIR("断路站","Bus coupler"),P7PAIR("尾段拆解场","Tail salvage"),
        P7PAIR("融冰井","Melt well"),P7PAIR("温差电堆","Heat recovery"),P7PAIR("坍塌走廊","Buried corridor"),
        P7PAIR("独立机房","Server vault"),P7PAIR("盐脉采场","Brine quarry"),P7PAIR("育种舱","Seed nursery"),
        P7PAIR("赤道信标","Equator relay"),P7PAIR("测风桅","Weather mast"),P7PAIR("无人机坞","Drone bay"),
        P7PAIR("地热孔","Thermal bore"),P7PAIR("储能舱","Battery hold"),P7PAIR("散落货舱","Cargo spill"),
        P7PAIR("黑匣子","Black box"),P7PAIR("南脊栈道","South pass")};
    return Pick(a,i);
}
const TCHAR* Plant(int32 i){
    static const Pair a[]={
        P7PAIR("我在这里醒来。三道生命信号来自三个独立的压力舱。","I woke here. Three heartbeats in separate pressure cells."),
        P7PAIR("重启备用发电机，接回供电通道后输出 6.6 kW。","Cold-start the reserve generator. Link Power for 6.6 kW."),
        P7PAIR("回收尾舱隔板。首批约 11 份合金，五批后降至约 7 份。","Strip aft bulkheads. About 11 alloy, falling to 7 after five loads."),
        P7PAIR("加热冰层并过滤盐分。基础产水 0.71 L/h，蓄满后降载。","Melt and filter 0.71 L/h. Idles when the tank is full."),
        P7PAIR("用启动热源的余热发电。翅片结霜会减小温差，加装护套能保住出力。","Recover heat from the starter cells. A jacket limits ice on the cold fins."),
        P7PAIR("清出穿过断层的加压管道。完工后船员才能见面。","Clear a pressurised path. Survivors can finally meet."),
        P7PAIR("独立冷却与供电。连接算力通道后开放四条计算线程。","Independent coolant. Connect Compute to reach four threads."),
        P7PAIR("盐脉下有富铁夹层，采收约 18 份合金，可开凿地热孔。","Mine an iron seam for 18 alloy. Unlock the thermal bore."),
        P7PAIR("用种子库育苗。需要水和零上室温，每小时产出 0.34 份。","Grows 0.34 meals/h with water and an above-freezing cabin."),
        P7PAIR("接回导航通道，向赤道发出坐标，满足留守条件。","Broadcast coordinates. Link Guidance to stay at the wreck."),
        P7PAIR("把寒潮预警延长至 13 小时，提高风雪作业效率。","13 hours of storm warning and faster outdoor work."),
        P7PAIR("修复吊索，缩短侦察间隔，开启南脊航线。","Repair the sling. Shorter sorties and access to the pass."),
        P7PAIR("深井基载 8.4 kW，余热沿压力管路回到休眠区。","8.4 kW of base load. Waste heat returns to the berths."),
        P7PAIR("每级增加 75 kWh 容量，接入时回收 17 kWh。","Adds 75 kWh of storage and returns 17 kWh at each tier."),
        P7PAIR("捞回密封餐盒和淡水。前三批约 5 份，随后约 3 份。","Sealed rations and water. About 5 meals for the first three loads, then 3."),
        P7PAIR("找回遇难者留下的最后记录。恢复记忆通道增加信任。","Recover final messages. Restore Memory to earn trust."),
        P7PAIR("给南下雪橇架设锚点。需先修复测风桅和无人机坞。","Anchor a sledge route south. Requires a mast and a drone bay.")};
    return Pick(a,i);
}
const TCHAR* Sector(int32 i){
    static const Pair a[]={P7PAIR("舰体","Spine"),P7PAIR("机务","Engineering"),P7PAIR("回收","Reclamation"),
        P7PAIR("水务","Water"),P7PAIR("能源","Energy"),P7PAIR("居住","Shelter"),P7PAIR("中枢","Computing"),
        P7PAIR("采矿","Extraction"),P7PAIR("农业","Food"),P7PAIR("深空","Deep space"),P7PAIR("气象","Climate"),
        P7PAIR("空勤","Flight"),P7PAIR("能源","Energy"),P7PAIR("能源","Energy"),P7PAIR("补给","Provisions"),
        P7PAIR("档案","Archive"),P7PAIR("远征","Expedition")};
    return Pick(a,i);
}
const TCHAR* Process(int32 i){
    static const Pair a[]={P7PAIR("待命","Standby"),P7PAIR("施工","Assembly"),P7PAIR("扩建","Expansion"),
        P7PAIR("采收","Collection"),P7PAIR("加固","Insulation"),P7PAIR("除冰","De-icing"),P7PAIR("返航","Returning"),P7PAIR("勘察","Scouting")};
    return Pick(a,i);
}
const TCHAR* Act(int32 i){
    static const Pair a[]={P7PAIR("待命","Stand by"),P7PAIR("派工修复","Restore"),P7PAIR("扩建至二级","Expand to tier II"),
        P7PAIR("外出采收","Collect"),P7PAIR("加固 36 小时","Insulate for 36 h"),P7PAIR("派工除冰","Remove ice"),P7PAIR("召回","Recall")};
    return Pick(a,i);
}
const TCHAR* Rule(int32 i){
    static const Pair a[]={P7PAIR("轮值休整","Rotation"),P7PAIR("紧急长班","Long shifts"),
        P7PAIR("食水配给","Rationing"),P7PAIR("削峰供电","Load limit"),P7PAIR("结伴作业","Buddy system")};
    return Pick(a,i);
}
const TCHAR* Benefit(int32 i){
    static const Pair a[]={P7PAIR("船员留在舱内时每小时恢复 6.7 点体力。","Resting crew recover 6.7 stamina per hour."),
        P7PAIR("人工效率提高 36%，体力消耗提高 31%，信任下降。","Human work +36%, fatigue +31%. Trust declines."),
        P7PAIR("每人每小时只用 0.073 份餐、0.083 L 水。信任下降。","0.073 meals and 0.083 L per person per hour. Trust declines."),
        P7PAIR("常规用电降低 14%，全部工程进度降低 18%。","Normal load −14%, all work rates −18%."),
        P7PAIR("同一工地有两组人机时，效率提高 23%，信任回升。","Two or more units on a task work 23% faster. Trust rises.")};
    return Pick(a,i);
}
const TCHAR* Goal(int32 i){
    switch(i){
        case -1:return PP_WORD("选择首位复苏者","Choose the first crew member");
        case -2:return PP_WORD("重连供电通道","Reconnect Power");
        case -3:return PP_WORD("唤醒下一名船员","Wake another crew member");
        case -4:return PP_WORD("重连生命通道","Reconnect Life");
        case -5:return PP_WORD("重连算力通道","Reconnect Compute");
        case -6:return PP_WORD("重连导航通道","Reconnect Guidance");
        case -7:return PP_WORD("重连屏障通道","Reconnect Shield");
        case -8:return PP_WORD("重连记忆通道","Reconnect Memory");
        case -9:return PP_WORD("守过白风，选择去留","Weather the whiteout and decide");
        default:return Region(i<=-100?-100-i:i);
    }
}
const TCHAR* Denied(int32 i){
    static const Pair a[]={P7PAIR("指令已接收","Order accepted"),P7PAIR("该单位尚未上线","Unit unavailable"),
        P7PAIR("正在执行别的任务","Already on assignment"),P7PAIR("此项已完成","Already complete"),
        P7PAIR("设备离线，请先除冰或恢复供电","Offline. Remove ice or restore power."),
        P7PAIR("合金不足，可派检修机到尾段拆解场","Need alloy. Send a rig to Tail salvage."),
        P7PAIR("储电不足，请先降低用电","Not enough charge. Reduce demand."),
        P7PAIR("补给不足，检查货舱或育种舱","Low provisions. Check cargo or the nursery."),
        P7PAIR("净水不足，检查融冰井","Not enough water. Check the melt well."),
        P7PAIR("需要三名船员全部苏醒","All three crew must be awake."),
        P7PAIR("计算线程不足。待检修机返航或让辅助智能休眠。","Threads in use. Wait for a rig or suspend the assistant."),
        P7PAIR("电力不足，检查断路站、供电通道和净输出。","Check the bus, Power link and net generation."),
        P7PAIR("前置工程未通，检查工地间的连接。","Check the required districts and links."),
        P7PAIR("舱温过低，请提高供暖档位","Raise the cabin heat setting."),
        P7PAIR("需要回舱休整，换一名执行者","Rest required. Pick another unit."),
        P7PAIR("尚未到可执行时间","Not ready yet."),P7PAIR("请选择有效目标","Select a valid target."),
        P7PAIR("驾驶员需苏醒且在舱内待命","Pilot must be awake and idle."),
        P7PAIR("缺少实测数据，请安排飞行或钻探","Send a survey flight or drill for data."),
        P7PAIR("信任或赞成票不足","Trust or support too low."),
        P7PAIR("先召回「鸢」并等待返航，或释放机架","Wait for Kite to return or release the rack."),
        P7PAIR("先处理当前事件","Resolve the current event."),
        P7PAIR("无法起飞，等待风减弱或修好无人机坞","Grounded. Wait for calmer air or repair the bay."),
        P7PAIR("库存已满","Storage full."),P7PAIR("先修复对应设施并重连通道","Restore the facility and its link first."),
        P7PAIR("隔舱只能远程支援，请先修好坍塌走廊","Remote support only until the corridor is clear.")};
    return Pick(a,i);
}
const TCHAR* Grade(int32 i){
    static const Pair a[]={P7PAIR("降级","Degraded"),P7PAIR("应急","Reserve"),P7PAIR("并行","Parallel"),P7PAIR("全速","Full capacity")};
    return Pick(a,i);
}
FString At(int32 ticks){
    return FString::Printf(TEXT("%02d:%02d"),((ticks/PP7::Hours)+5)%24,(ticks%PP7::Hours)*10);
}


const TCHAR* Event(int32 i,int32 part){
    static const Pair rows[][4]={
        {}, // unused
        {P7PAIR("掌心里的一点热","Warm to the touch"),
         P7PAIR("断路站接通了。最后一束铜排可以绕回休眠区，也可以直连储能舱。把它拆下重铺，要在雪里再待二十分钟。","The bus is live. One copper braid is left. Loop it past the bunks for warmth, or feed the cells directly. Rewiring means twenty more minutes in the snow."),
         P7PAIR("绕回舱壁   −3 合金   ＋2.6°C   −12% 备用发电","Warm the walls   −3 alloy   +2.6°C   −12% bus yield"),
         P7PAIR("直连电池   ＋13 kWh   −2 信任","Charge the cells   +13 kWh   −2 trust")},
        {P7PAIR("雪底有回声","An echo in the snow"),
         P7PAIR("碎冰下面露出半个舷窗。声呐显示，窗内有一只密封货箱，窗外的岩缝里有热水。挖开一边，另一边就会塌。","Half a porthole shows through the ice. Sonar finds a sealed crate inside and hot water in a fissure below it. Excavating one will bury the other."),
         P7PAIR("吊起货箱   −8 kWh   ＋14 合金   后续回收 ＋14%","Lift the crate   −8 kWh   +14 alloy   salvage +14%"),
         P7PAIR("标记热泉   ＋6 L   地热孔 ＋2 kW","Mark the spring   +6 L   thermal bore +2 kW")},
        {P7PAIR("第四个人的早餐","Breakfast for four"),
         P7PAIR("种子箱里有一张配餐单，四份。有人提前替下一班填好了表。种薯还能吃，留作种苗的话，需要分两份口粮给培养菌。","There is a breakfast slip in the seed case. Someone filled it in for the next shift, four portions. We can eat the tubers or feed two rations to the cultures."),
         P7PAIR("留下种薯   −2 口粮   温室产量 ＋27%","Plant the tubers   −2 meals   harvest +27%"),
         P7PAIR("煮汤分食   ＋7.5 口粮   −4 信任","Make soup   +7.5 meals   −4 trust")},
        {P7PAIR("把风扇留给谁","The last fan"),
         P7PAIR("机柜里的叶片打在变形的网罩上。拆开外壳，能把冷量集中给服务器。另一种接法能把工作站也带起来。","A fan blade strikes the warped guard. We could duct the cold straight to the server, or cool the workstations as well."),
         P7PAIR("单独冷却   −6 合金   机房用电 −44%","Isolate cooling   −6 alloy   server load −44%"),
         P7PAIR("接入工作站   ＋4 合金   全员效率 ＋5%","Feed workstations   +4 alloy   all work +5%")},
        {P7PAIR("隔着一堵墙","Through the wall"),
         P7PAIR("一边敲了三下，另一边回了两下。有人在等我给出确切时间。按目前的记录，十七小时内打通走廊有把握吗？","Three knocks. Two in reply. They want a time, not another estimate. Can I promise them an open corridor within seventeen hours?"),
         P7PAIR("许下承诺   ＋6 信任   超时再扣 12","Make a promise   +6 trust   lose 12 if late"),
         P7PAIR("如实说还不知道   ＋8 kWh   −3 信任","Say I cannot tell yet   +8 kWh   −3 trust")},
        {P7PAIR("尚未投递","Outbox"),
         P7PAIR("紧急存储区里有一批未发出的家书。最后一封只录了四秒，背景里有人用杯沿敲着桌子。备份需要占用一整块电芯。","The emergency partition holds undelivered letters. The last recording lasts four seconds. A cup taps a table in the background. A backup costs a whole cell."),
         P7PAIR("留一份给后来的人   −11 kWh   ＋11 信任","Archive the letters   −11 kWh   +11 trust"),
         P7PAIR("拆下存储盒   ＋9 合金   −8 信任","Strip the housing   +9 alloy   −8 trust")},
        {P7PAIR("南面的风","A wind from the south"),
         P7PAIR("有股暖风沿山口吹来。把淡水喷进风里，看冰晶落在哪里，可以少打一半的路桩。水也能拿来做顿热饭。","Warmer air is threading the pass. A spray of water will reveal the drift and save us half the route anchors. Or we could have a hot meal."),
         P7PAIR("追踪冰晶   −3 L   ＋8 合金   南下成本降至 8","Trace ice drift   −3 L   +8 alloy   trek cost 8"),
         P7PAIR("吃顿热饭   ＋3 口粮   ＋4 信任","Cook a hot meal   +3 meals   +4 trust")},
        {P7PAIR("白风之前","Before the whiteout"),
         P7PAIR("山脊消失在雪里，电堆的冷端开始结霜。现在还能把装甲铺到三处管道上，或者拆掉隔间，把热量留在一起。","The ridge disappears. Rime is building up on the cold fins. There is time to armour three pipe runs or open the dividers and share heat."),
         P7PAIR("保护电堆、水井、地热孔   −9 合金   ＋37 kWh","Protect cells, water and heat   −9 alloy   +37 kWh"),
         P7PAIR("拆除隔间   ＋2.3°C   疲劳 ＋8   −3 信任","Open the dividers   +2.3°C   +8 fatigue   −3 trust")},
        {P7PAIR("一张空椅子","An empty chair"),
         P7PAIR("白风过去了。餐桌上还空着一张椅子。有人把一只杯子推到镜头前，说这是给我的。","The whiteout has passed. Someone sets a cup by the camera, in front of the empty chair. They tell me it is mine."),
         P7PAIR("让杯子起雾   −2 L   ＋6 信任","Let the cup steam   −2 L   +6 trust"),
         P7PAIR("替他们守夜   ＋12 kWh   −1 信任","Take the night watch   +12 kWh   −1 trust")}
    };
    if(i<1||i>=PP7::Crises||part<0||part>=4)return TEXT("");
    return rows[i][part].Get();
}
const TCHAR* Answer(int32 i,int32 role){
    static const Pair replies[PP7::Crises][3]={
        {},
        {P7PAIR("我用手套托着铜排。给我个准话。","I'm holding that braid in my glove. Call it."),P7PAIR("再冷两度，舱壁就该结冰了。","Two degrees colder and the walls will freeze."),P7PAIR("别忘了我们还得唤醒其他人。","Remember the others still in their pods.")},
        {P7PAIR("有了那箱轴承，我能省好几趟。","Those bearings could save us a dozen trips."),P7PAIR("水声一直在向南走。我要沿着它找下去。","That water runs south. I want to follow it."),P7PAIR("别碰窗框，吊点在它左边。","Leave the rim alone. The lifting eye is on the left.")},
        {P7PAIR("我可以把下一顿匀出来。","You can have my next ration."),P7PAIR("芽点是白的。还能种。","White buds. They'll take."),P7PAIR("让值夜的人先吃。","Feed the night shift first.")},
        {P7PAIR("我能给这块板加一条旁路。","I can bypass that board."),P7PAIR("风扇不响的时候，我总以为你睡了。","When it goes quiet I think you've fallen asleep."),P7PAIR("把测绘终端也接进去吧。","Can you spare cooling for my survey terminal?")},
        {P7PAIR("你说个时间，我照着排班。","Give me a time. I'll write the rota."),P7PAIR("我想看看他们，哪怕隔着玻璃。","I want to see them, even through glass."),P7PAIR("我这边能听见你们了。","I can hear you on this side.")},
        {P7PAIR("留个接口，等以后再读。","Keep a port free. We'll read them later."),P7PAIR("那是我隔壁的人。她喝茶总这样。","My neighbour used to do that with her tea."),P7PAIR("我记得他们上船的顺序。","I remember the order they came aboard.")},
        {P7PAIR("少打路桩就能省下一套钻头。","Fewer anchors would save a set of bits."),P7PAIR("让它在探灯里结冰，我来量。","Let it freeze in the beam. I'll measure it."),P7PAIR("有风向，我就能带你们过去。","With that wind reading I can guide us through.")},
        {P7PAIR("给我一根绳，我把保温板拖出去。","Give me a line. I'll pull the panels out."),P7PAIR("先护住水管。","Protect the water line first."),P7PAIR("我已经看不清另一侧机翼了。","I've lost sight of the far wing.")},
        {P7PAIR("赶紧选。不然我要把它焊在这里。","Decide soon, or I'll weld that cup in place."),P7PAIR("用的是冰脊下第一捧水。","It's the first water from under the ridge."),P7PAIR("轮到你休息了。我们在。","Your turn to rest. We're here.")}
    };
    return i>0&&i<PP7::Crises&&role>=0&&role<3?replies[i][role].Get():TEXT("");
}
const TCHAR* Finale(int32 i){
    static const Pair a[]={P7PAIR("去留","At the divide"),P7PAIR("余温","Embers"),P7PAIR("向南三百里","The southbound trail"),
        P7PAIR("失温","Deep freeze"),P7PAIR("物资耗尽","Out of supplies"),P7PAIR("指令被拒绝","Orders refused"),
        P7PAIR("最后一度电","The last cell"),P7PAIR("错过窗口","The pass closes")};
    return Pick(a,i);
}
const TCHAR* Story(int32 i){
    static const Pair a[]={
        P7PAIR("第三场寒潮过去后，由我决定留下或出发。","Once the third storm clears I decide whether to stay or go."),
        P7PAIR("北方冰原上亮起了我们的第一盏长明灯。今后每过一小时，我都会发出我们的坐标。有人在信标的底座上刻下三个名字，在旁边又刻了我的舰号。","Our first permanent light burns on the northern shelf. I will send our coordinates every hour. Three names are carved into the base of the beacon. Beside them is my hull number."),
        P7PAIR("反应堆留在雪里。我搬进雪橇上一只保温箱，借贺岚的镜头，看见一条没有积雪的河。叶乔说，天亮就可以播种了。","The reactor stays in the snow. I ride in an insulated case. Through Lan's camera I see a river with bare banks. Qiao says we can plant at first light."),
        P7PAIR("舱温在零下四度以下持续了七小时。供暖管被冻裂了。","Seven hours below −4°C split the heating line."),
        P7PAIR("断粮或断水持续了十一小时。船员已无法继续作业。","Eleven hours without food or water ended the watch."),
        P7PAIR("五个小时没有一条指令得到回应。船员拔掉了我的控制总线。","Five hours without a reply. The crew disconnected my control bus."),
        P7PAIR("电池耗尽七小时后，唤醒电路也停止了。","Seven hours without power exhausted the wake circuit."),
        P7PAIR("第六天结束，冰层封死了出入口。","The sixth day ended. The ice sealed our last exit.")};
    return Pick(a,i);
}
const TCHAR* Chapter(int32 i){
    if(i==PP7::Field||i==PP7::Lattice)return PP_WORD("冰原调度","Eos command");
    if(i==PP7::Meridian)return PP_WORD("子午线","Meridian");
    if(i==PP7::SelfCheck)return PP_WORD("坠毁自检","Cold reboot");
    if(i<PP7::RingFilm)return PP_WORD("地球同步轨道","Earth orbit");
    if(i<PP7::LastBurn)return PP_WORD("巨行星碎石环","Aegir ring");
    return PP_WORD("最后航向","Final vector");
}


FString Contact(const PP7::Journey& journey,int32 id){
    if(!PP7::ValidSite(id))return TEXT("—");
    if(journey.Identified(id))return FString(Region(id));
    return PP_FORMAT("回波  %02d","Echo  %02d",id);
}
FString LogLine(const PP7::Log& record,const PP7::Journey& journey){
    auto a=record.A,b=record.B;
    switch(record.Code){
        case PP7::Awakened:return PP_FORMAT("%s 已复苏  /  %d 人值班","%s awake  /  %d on duty",Name(a),b);
        case PP7::Deployed:return FString::Printf(TEXT("%s   →   %s"),Name(a),*Contact(journey,b));
        case PP7::Recalled:return PP_FORMAT("召回 %s","Recalled %s",Name(a));
        case PP7::Built:return PP_FORMAT("%s 恢复运行","%s online",Region(a));
        case PP7::Returned:return PP_FORMAT("%s 已回舱","%s returned",Name(a));
        case PP7::Broken:return PP_FORMAT("%s 已冻结，等待除冰","%s frozen. Send a de-icing team.",Region(a));
        case PP7::WardOff:return PP_WORD("低电量保护。林娜已休眠，恢复后需手动唤醒。","Low charge. Lina suspended. Manual restart required.");
        case PP7::Policy:
            if(b==1)return PP_FORMAT("供暖档位调整到 %d","Heating set to level %d",a+1);
            if(b>=2)return FString(Region(a))+(b==3?PP_WORD(" 已通电"," powered"):PP_WORD(" 已断电"," disconnected"));
            return PP_FORMAT("新值班章程  /  %s","New charter  /  %s",Rule(a));
        case PP7::Question:return Event(a,0);
        case PP7::Answered:return FString(Event(a,0))+TEXT("    /    ")+Event(a,b==1?2:3);
        case PP7::Connected:return PP_FORMAT("%s通道已接回  /  %s","%s restored  /  %s",Node(a),Grade(b));
        case PP7::CompanionOn:return PP_WORD("辅助智能林娜上线，占用两条线程。","Lina online. Two threads in use.");
        case PP7::CompanionOff:return PP_WORD("林娜已休眠，机架移交给检修机。","Lina suspended. Rack available for rigs.");
        case PP7::ShelterAlert:return PP_FORMAT("%s 体力不足，已自动返航","%s exhausted and returning",Name(a));
        case PP7::Recovered:return PP_WORD("供电恢复","Power restored");
        case PP7::VoteLost:return PP_FORMAT("以主控权限通过 %s","Override approved  /  %s",Rule(a));
        case PP7::Front:return b==1?PP_FORMAT("第 %d 次寒潮抵达","Storm %d arriving",a+1):PP_FORMAT("第 %d 次寒潮结束","Storm %d passed",a+1);
        case PP7::BroughtBack:return b==0?PP_FORMAT("无人机带回 %s 的物资","Drone returned from %s",*Contact(journey,a)):
            PP_FORMAT("%s 回收 %d 份合金","%s returned %d alloy",*Contact(journey,a),b);
        case PP7::Flown:return PP_FORMAT("无人机前往 %s","Flight to %s",*Contact(journey,a));
        case PP7::Disaster:case PP7::Settled:return Finale(a);
        case PP7::Pledge:return b==0?PP_WORD("承诺在 17 小时内打通走廊","Corridor promised within 17 h"):
            b==1?PP_WORD("如期会合。信任上升。","Promise kept. Trust increased."):PP_WORD("承诺落空。信任下降。","Missed deadline. Trust fell.");
        case PP7::Upgraded:return PP_FORMAT("%s 已扩建至二级","%s expanded to tier II",Region(a));
        case PP7::Guarded:return PP_FORMAT("%s 已完成加固","%s insulated",Region(a));
        case PP7::Restored:return PP_FORMAT("%s 结冰已清除","%s cleared of ice",Region(a));
        case PP7::Harvest:return PP_FORMAT("回收 %d 份口粮和淡水","Recovered %d meals and water",b);
        case PP7::ReserveUsed:return b==1?PP_FORMAT("应急匣 %02d 送入主电网","Cell %02d discharged to the bus",a+1):
            PP_FORMAT("应急匣 %02d 转入供暖","Cell %02d routed to heating",a+1);
        case PP7::Piloted:return PP_FORMAT("%s 已接驳  /  %s","%s linked  /  %s",Name(a),*Contact(journey,b));
        case PP7::PassageOpen:return PP_WORD("走廊气压平衡。通往对方的门开了。","Pressure equalised. They can finally meet.");
        default:return TEXT("");
    }
}
static constexpr FlightCue cues[]={
#include "PrismCaptions.inc"
};
const FlightCue* LogCue(int32 id,int32 index){
    for(const auto& item:cues)if(item.Reel==id&&index--==0)return &item;
    return nullptr;
}
const TCHAR* Cue(int32 id,float seconds,FString& tag){
    for(auto& item:cues)if(item.Reel==id&&seconds>=item.A&&seconds<item.B){
        tag=item.Track;return PPText::English()?item.En:item.Zh;
    }
    tag.Reset();return TEXT("");
}
#undef P7PAIR
} // namespace EosText
