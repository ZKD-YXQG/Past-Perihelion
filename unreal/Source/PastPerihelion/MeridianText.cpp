// SPDX-License-Identifier: MIT
#include "MeridianText.h"

namespace MeridianText {
const TCHAR* Port(int32 i){
    const TCHAR* names[]={PP_WORD("初阳港","Morrow"),PP_WORD("南风岬","Cape Auster"),PP_WORD("盐湾","Brinewater"),
        PP_WORD("垂园","The Terraces"),PP_WORD("熔线","Cinder"),PP_WORD("长夜台","Vigil")};
    return names[FMath::Clamp(i,0,5)];
}
const TCHAR* Charter(int32 job){
    const TCHAR* names[]={PP_WORD("海底的第二只钟","The other clock"),PP_WORD("第二束光","Second light"),PP_WORD("浮在水上的田","Floating gardens")};
    return names[FMath::Clamp(job,0,2)];
}
const TCHAR* Craft(int32 i){
    const TCHAR* names[]={PP_WORD("岩獾  /  六轮车","Badger  /  six-wheeler"),PP_WORD("白鹭  /  涵道机","Heron  /  VTOL"),PP_WORD("海燕  /  测绘艇","Petrel  /  survey boat")};
    return names[FMath::Clamp(i,0,2)];
}
const TCHAR* Cargo(int32 i){
    const TCHAR* names[]={PP_WORD("重载托架","Cargo cradle"),PP_WORD("种苗冷柜","Seed vault"),PP_WORD("测绘阵列","Survey array")};
    return names[FMath::Clamp(i,0,2)];
}
const TCHAR* Goods(int32 i){
    const TCHAR* names[]={PP_WORD("电力","Power"),PP_WORD("合金","Alloy"),PP_WORD("补给","Stores"),PP_WORD("测绘","Data")};
    return names[FMath::Clamp(i,0,3)];
}
const TCHAR* Study(int32 i){
    const TCHAR* names[]={PP_WORD("回收桁架","Reclaimed trusses"),PP_WORD("并网逆变器","Grid inverters"),PP_WORD("轨道干涉仪","Orbit interferometry")};
    return names[FMath::Clamp(i,0,2)];
}
const TCHAR* Region(int32 i){
    const TCHAR* names[]={PP_WORD("赤道海岸   /   行星交换中心","Equator   /   Internet exchange"),
        PP_WORD("暖流西界   /   轨道受电场","West current   /   Power downlink"),
        PP_WORD("红树林海   /   养殖水道","Estuary   /   Aquaculture"),
        PP_WORD("雨影河口   /   种源温室","River mouth   /   Seed bank"),
        PP_WORD("玄武岩岸   /   冶炼船坞","Basalt coast   /   Foundry"),
        PP_WORD("北落山脊   /   射电望远镜","North ridge   /   Radio array")};
    return names[FMath::Clamp(i,0,5)];
}
const TCHAR* Deny(M11::Reply r){
    switch(r){
        case M11::OutOfReach:return PP_WORD("先将相邻前哨接回网络。","Reconnect a neighbouring station first.");
        case M11::NeedParts:return PP_WORD("可用合金不足。","More free alloy needed.");
        case M11::NeedPower:return PP_WORD("电力不足，等一个生产日。","Not enough power. Advance a day.");
        case M11::NeedRations:return PP_WORD("补给不足。","Not enough stores.");
        case M11::NeedSurvey:return PP_WORD("还需测绘资料或研究。","Survey data or research required.");
        case M11::NeedNetwork:return PP_WORD("六站需全部在线。","All six stations must be online.");
        case M11::YardBusy:return PP_WORD("轨道船坞已有在建项目。","A launch is already in preparation.");
        case M11::NeedsRing:return PP_WORD("先部署授时星座和种子方舟。","Deploy the clock and the seed vault first.");
        case M11::NeedLogs:return PP_WORD("请取回两份野外记录。","Collect both field notes.");
        case M11::NeedPartner:return PP_WORD("先恢复两站之间的通信。","Bring both partners online.");
        case M11::NeedEcho:return PP_WORD("按 E 扫描，定位野外记录。","Scan with E to locate the field note.");
        case M11::SlowPulse:return PP_WORD("测绘艇减速至 48 km/h 以下，再发出声呐。","Slow below 48 km/h to use sonar.");
        case M11::AboveTerrain:return PP_WORD("按空格升到离地 19 米以上再扫测。","Climb above 19 m AGL to scan.");
        case M11::NeedVotes:return PP_WORD("先恢复居民信任。","Restore public trust first.");
        case M11::PickDistrict:return PP_WORD("至少扩建两座前哨。","Expand at least two stations.");
        case M11::NoCarrier:return PP_WORD("还没有通信链路。","No carrier signal.");
        case M11::OwnCarrier:return PP_WORD("工程队已在路上，推进一天即可到达。","A crew is en route. Advance a day.");
        case M11::AtCapacity:return PP_WORD("先撤回一条专线，或研究并网逆变器。","Release a priority link or research inverters.");
        case M11::MoveCloser:return PP_WORD("靠近信标。","Approach the beacon.");
        case M11::BrakeFirst:return PP_WORD("制动，保持在信标附近。","Brake and hold position.");
        case M11::AlreadyDone:return PP_WORD("已经完成。","Already complete.");
        default:return PP_WORD("当前指令不可用。","Command unavailable.");
    }
}
FString Cost(M11::Account a){
    FString s;
    for(int k=0;k<4;++k)if(a[k]){
        if(!s.IsEmpty())s+=TEXT("   ");
        s+=FString::Printf(TEXT("%s %d"),Goods(k),a[k]);
    }
    return s;
}
const TCHAR* Goal(const M11::Network& n){
    if(n.Running>=0&&((n.Online()&48)!=48||n.Short))return PP_WORD("升轨暂停。恢复熔线、长夜台和日常供给。","Paused. Restore Cinder, Vigil and daily supplies.");
    if(n.Running>=0)return PP_WORD("升轨任务执行中。保证船坞和观测台在线。","In progress. Keep the yard and observatory online.");
    if(n.Completed()&&!n.Answered())return PP_WORD("在议程页部署轨道设施，点亮返航灯。","Deploy orbital projects in Council to light the way home.");
    if(n.Completed())return n.Answer(M11::Orbit)==1?
        PP_WORD("守望网运行中。逐岸建立曙光档案。","Watch net online. Complete the coastal archive."):
        PP_WORD("轨道船厂运行中。沿岸寻找可复用的部件。","Orbital dock online. Recover coastal survey caches.");
    if(n.Storm)return PP_WORD("中继失电。修复上游站，恢复下游通信。","Relay down. Mend the upstream station first.");
    if(n.Joined!=M11::All)return PP_WORD("接通邻站。亲自校准，或派工程队前往。","Link a neighbour by vehicle or crew.");
    if(M11::Count(n.Works)<2)return PP_WORD("在两座前哨扩建生产线。","Expand two stations.");
    if(!n.Science)return PP_WORD("在研究页完成一项技术。","Complete one research project.");
    if(n.Resolve()<3)return PP_WORD("用三类载具测绘，或研究轨道干涉仪。","Survey by land, air and sea, or research interferometry.");
    if(n.Trust<40)return PP_WORD("保证供给，恢复信任至 40。","Raise trust to 40 by meeting daily demand.");
    return PP_WORD("打开议程，接收最后一条轨道来电。","Open Council to answer the orbital signal.");
}
const TCHAR* FieldTask(const M11::Network& n){
    if(n.NeedsEcho()){
        if(n.Car.Frame==M11::Badger)return PP_WORD("制动后启动探地雷达","Brake and use ground radar");
        if(n.Car.Frame==M11::Heron)return PP_WORD("爬升至离地 19 米，扫描山脊","Climb to 19 m AGL to scan the ridge");
        return PP_WORD("减速至 48 km/h 以下，启动声呐","Slow below 48 km/h for sonar");
    }
    switch(n.Task()){
        case M11::Demonstrate:return PP_WORD("记录新路线，停在首个信标旁","Teach a route to the first beacon");
        case M11::FirstMile:return PP_WORD("将舰钟送到隔离交换机校时","Sync the isolated exchange with the ship clock");
        case M11::Blackout:return PP_WORD("现场重启中继电源","Restart the dark relay");
        case M11::Retune:{
            const TCHAR* align[]={PP_WORD("复核主时标","Verify the master clock"),
                PP_WORD("进入导频航线，校准受电相位","Align the array above the ridge"),
                PP_WORD("在水听器旁重接海缆","Patch the hydrophone cable"),
                PP_WORD("同步种源库的气密门控制器","Sync the seed-vault controller"),
                PP_WORD("校准船坞引导信标","Register the yard beacon"),
                PP_WORD("飞到长夜台上空校时","Calibrate time above Vigil")};
            return align[FMath::Clamp(n.Site,0,5)];
        }
        case M11::ReturnVisit:return PP_WORD("寻回第二份野外样本","Recover the second field sample");
        case M11::Record:return n.Car.Frame==0?PP_WORD("接驳陆上勘探桩","Read the core sampler"):
            n.Car.Frame==1?PP_WORD("标定轨道导频","Calibrate the orbital pilot signal"):PP_WORD("标定沿岸潮位浮标","Calibrate the tide gauge");
        default:return PP_WORD("本航线完成   /   自由探索","Route complete   /   Free exploration");
    }
}
const TCHAR* Intake(int32 i){
    const TCHAR* names[]={PP_WORD("沈牧","Mu Shen"),PP_WORD("叶乔","Qiao Ye"),PP_WORD("贺岚","Lan He")};
    return names[FMath::Clamp(i,0,2)];
}
const TCHAR* Finding(int32 site,int32 craft){
    const TCHAR* data[]={
        PP_WORD("旧时标下埋着第一批登陆者的签名。","Names of the first landing party, under the clock."),
        PP_WORD("从高处能看清港区曾有两条平行跑道。","A second runway lies under the reeds."),
        PP_WORD("海底光缆没有断。它一直在等一个时间戳。","Fibre intact. It was waiting for a timestamp."),
        PP_WORD("砂层下的陶瓷片上还刻着首批受电阵元的相位表。","A buried ceramic tile carries the original array phases."),
        PP_WORD("供能星掠过巨行星的影子，导频仍然清晰。","The orbital pilot tone survives the giant’s shadow."),
        PP_WORD("海底馈线的护甲上附着苍白的钙质群落。","Pale calcium colonies cling to the armoured cable."),
        PP_WORD("岸边盐壳下，地下水的盐度反而更低。","Fresh water under a crust of salt."),
        PP_WORD("接收器朝东转了七度，黑夜里出现了第二束导频。","Seven degrees east, a second pilot tone crosses the night."),
        PP_WORD("旧网箱里还有能繁殖的海藻种株。","Viable kelp in the abandoned sea pens."),
        PP_WORD("引水渠刻着二十一次收获的水位。","Water marks record twenty-one harvests."),
        PP_WORD("温室屋顶排成了一个求救标记。","The roof vents spell a distress call."),
        PP_WORD("漂流种荚来自西边尚未测绘的河口。","Seed pods drifted in from an unmapped estuary."),
        PP_WORD("这一带的玄武岩可以直接拉制纤维。","Local basalt can be drawn into fibres."),
        PP_WORD("云层下有一条天然的矿尘输送带。","A band of ore dust runs under the cloud deck."),
        PP_WORD("炉渣堤保护着一座水下修理坞。","A slag breakwater hides a flooded dry dock."),
        PP_WORD("山脊基桩的编号比先遣队还早三年。","The pylons predate the expedition by three years."),
        PP_WORD("每隔九十六分钟，接收机就会转向天顶。","Every 96 minutes the array looks straight up."),
        PP_WORD("浮标缓存着一条没有发送者的返航许可。","A clearance to return, with no sender ID.")
    };
    return data[FMath::Clamp(site*3+craft,0,17)];
}
static FVector UnitAt(double lat,double lon){
    const double a=FMath::DegreesToRadians(lat),b=FMath::DegreesToRadians(lon);
    return FVector(FMath::Cos(a)*FMath::Cos(b),FMath::Cos(a)*FMath::Sin(b),FMath::Sin(a));
}
double LengthKm(float north,float east){
    const double d=UnitAt(north,east)|UnitAt(M11::Atlas[0].Latitude,M11::Atlas[0].Longitude);
    return 5386.*FMath::Acos(FMath::Clamp(d,-1.,1.));
}
FVector2D Course(float north,float east,double u){
    const FVector a=UnitAt(north,east),b=UnitAt(M11::Atlas[0].Latitude,M11::Atlas[0].Longitude);
    const double d=FMath::Acos(FMath::Clamp(a|b,-1.,1.));
    if(d<.00001)return {north,east};
    const FVector p=(a*FMath::Sin((1-u)*d)+b*FMath::Sin(u*d)).GetSafeNormal();
    return {FMath::RadiansToDegrees(FMath::Asin(p.Z)),FMath::RadiansToDegrees(FMath::Atan2(p.Y,p.X))};
}
}
