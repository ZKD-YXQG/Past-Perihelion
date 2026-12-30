// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
#include "MeridianText.h"

namespace P7Draw {
namespace Coast=MeridianText;

bool Frame::mAction(float x,float y,float w,float h,FString text,int op,int arg,C ink,bool key,bool accent)const{
    const auto& n=J.Planet;
    const auto status=n.Check(op,arg);
    bool allowed=status==M11::Ok;
    const bool over=hit(x,y,w,h,U::MeridianAct,op,0,key&&allowed,arg);
    const bool pressed=Q.Down.Op==U::MeridianAct&&Q.Down.Arg==op&&Q.Down.Aux==arg;
    const float st=over?Ease(Q.HoverAge*6.93f):0.f;
    const C tone=!allowed?Mute:ink;
    const bool signal=key&&allowed;
    if(accent||over||signal){
        fade(x,y,w,h,A(tone,accent?.157f+st*.13f:.091f+st*.119f),true,false,8);
        line(x,y+2,x,y+h-2,A(tone,.84f),1.45f);
        line(x,y,x+w*(.12f+.41f*st),y,A(tone,.56f),1.35f);
    }
    line(x,y+h,x+w,y+h,A(tone,allowed?.29f:.13f));
    if(over||signal)line(x,y+h,x+w*(.176f+.824f*st),y+h,tone,1.68f);
    float o=x+13+5*st;
    if(signal){
        const float px=x+26,py=y+h*.5f;
        circle(px,py,12,A(tone,.757f),1.56f,40);
        arc(px,py,15,230.f+st*290,292.f+st*290,A(tone,.883f),1.53f,13);
        if(!Q.Handheld)mid(TEXT("F"),px,py-9,13,White,16,Strong);
        else diamond(px,py,4,tone);
        o+=37;
    }
    if(!allowed&&over&&w>257.f&&status!=M11::AlreadyDone)text=Coast::Deny(status);
    const float size=h>52?19.f:h<38?14.f:16.5f;
    label(text,o,y+(h-size*1.4f)*.5f+float(pressed),size,allowed?(accent?Ivory:White):Mute,w-(o-x)-29,
        accent||signal?Strong:Book,0,true);
    if(allowed){
        const float px=x+w-18+2.f*st,py=y+h*.5f;
        if(accent)diamond(px,py,4,tone,1.66f);
        else{line(px-3,py-4,px+1,py,tone,1.5f);line(px+1,py,px-3,py+4,tone,1.5f);}
    }
    return over;
}
void Frame::mNameplate(float x,float y,float w,FString title,FString sub,C color)const{
    line(x,y+9,x+37,y+9,color,1.61f);diamond(x+41,y+9,3.44f,color);
    label(sub,x+56,y-1,13.7f,color,w-69,Strong,0,true);
    label(title,x-1,y+28,34,Ivory,w-4,Title,0,true);
    const float split=y+96;
    line(x,split,x+w,split,A(Ivory,.317f));
    line(x,split,x+65+Ease(Q.SwitchAge*2.1f)*52,split,A(color,.899f),1.96f);
}
void Frame::meridian(){
    if(Q.Page&&Q.Page!=U::Pause)return;
    switch(J.Planet.Stage){
        case M11::Hail:case M11::Uplink:mHail();break;
        case M11::Workshop:mWorkshop();break;
        case M11::Transfer:mHop();break;
        case M11::Surface:if(Q.LocalChart)mLocalChart();else mRover();break;
        case M11::Globe:mGlobe();break;
        case M11::Docket:mDocket();break;
        default:break;
    }
    if(!Q.Page){
        float px=W-45.f,py=45.f;
        const bool up=hit(px-22,py-22,44,44,U::PickPage,U::Pause);
        circle(px,py,16,A(Black,.57f),7.f);
        circle(px,py,16,up?Gold:A(Ivory,.46f),1.25f);
        line(px-3,py-5,px-3,py+5,up?Gold:Ivory,2.3f);line(px+3,py-5,px+3,py+5,up?Gold:Ivory,2.3f);
    }
    if(Q.PlanetAge<.48f){
        fade(0,0,W,D,A(Black,.71f*(1-Ease(Q.PlanetAge*2.1f))));
    }
}
void Frame::mHail(){
    auto& n=J.Planet;
    const bool home=n.Stage==M11::Uplink;
    const int page=n.Page;
    const float w=487,x=W-w-102,y=Y-303+(1-Ease(Q.SwitchAge*2.7f))*13;
    fade(W-1001,0,1001,D,A(Black,.99f),true,true,28);
    if(home)fade(W-897,0,897,D,A(Black,.81f),true,true,19);
    fade(W-821,0,821,D,A(Navy,.993f),true,true,24);
    fade(0,D-163,W,163,A(Black,.87f),false,true);
    fade(0,0,W,113,A(Navy,.68f));
    grain(W-533,0,533,D,.023f);
    const C tint=home?Jade:Gold;
    const auto impact=J.Impact();
    label(home?TEXT("CAM 36      /      STM  00.30 N"):TEXT("ASTERIA   07      /      VANGUARD"),55,37,14,Ivory,527,Mono,0,true);
    FString location=home?PP_WORD("初阳港    /    海岸交换机","Morrow   /   Shore exchange"):
        PP_FORMAT("北方冰原    /    北纬 %.2f°    %s","Northern shelf    /    %.2f° N    %s",impact.north/60.,n.Origin?PP_WORD("南行队","South party"):PP_WORD("留守站","Shelter"));
    label(location,53,D-76,17,White,659,Book,0,true);
    const TCHAR* address=home?PP_WORD("子午线交换站","Meridian exchange"):PP_WORD("初阳港值班员","Morrow watch");
    if(!home&&page==0)address=Coast::Intake(n.Origin?2:n.First);
    if(!home&&page==2)address=Coast::Intake(0);
    if(home&&page==1)address=PP_WORD("主控    /    我","Primary   /   self");
    const TCHAR* letter=home?
        (page?PP_WORD("时钟对齐了。我收到一张只亮着一个点的星球。值班员说，等六座站的灯都亮起来，再抬头看一次天。","Our clocks agree. A planet opens in my receiver, with one point of light. The operator says to look up again when all six lights are on."):
        PP_WORD("欢迎回家，七号舰。先遣船比你们早到十一年。六座前哨把行星临时互联网的调度权交给你了。风暴切断了主干网，我们只能借用邻站的短波。","Welcome home, Seven. We got here eleven years before you. All six outposts signed over dispatch on our emergency internet. The storm cut the trunk. Shortwave still reaches our neighbours.")):
        page==0?(n.Origin?
        PP_WORD("雪橇陷在河边。冰底下有条海缆，外皮上印着地球的年号。把主机接上去，另一头有人。","The sled caught on a cable in the river. Its casing carries an Earth date. Plug the core in. There is someone at the other end."):
        PP_WORD("第十七次广播，有人把我们的坐标念了回来。他问，这颗星球上怎么又多了一座报时钟。","On the seventeenth call somebody read our coordinates back to us. He asked when this moon got another timekeeper.")):
        page==1?PP_WORD("初阳港呼叫七号舰。轨道钟停了，前哨的交换机都拒收远程校时。两艘拖船已经出发。请带回舰钟，用车载探头在端口写入时标。","Morrow calling Seven. The orbital clock failed. Our isolated switches reject remote time signals. Two tugs are coming. Bring your clock. We can sync it at the rover port."):
        (n.Origin?PP_WORD("拖船把我们和保温箱一起送回了残舰。恒星际引擎保不住了。借它们的升力架，接通两台主机，我们还能飞一次。","The tugs brought us and the insulated case back to the wreck. Interstellar drive is gone. With their lift frames and two working engines, we get one more flight."):
        PP_WORD("我想留下这座信标。以后还有船要找路。拖船正在给舰体挂索，两台主机只要能撑到初阳港就够了。","I want the beacon to stay. Other ships will need it. The tugs have their lines on the keel. Two engines only have to last us to Morrow."));
    mNameplate(x,y,w,home?PP_WORD("校准行星时钟","Planetary time"):PP_WORD("前哨来电","The voice on the line"),
        home?TEXT("02    /    HANDSHAKE"):TEXT("01    /    INCOMING"),tint);
    label(address,x,y+136,19,tint,w,Strong,0,true);
    const float q=Ease(Q.SwitchAge*2.28f);
    for(int i=0;i<53;++i){
        const float signal=(2+12*FMath::Abs(FMath::Sin(1.237*i+Q.PlanetAge*4)))*(.64f+.36f*FMath::Cos(.281*i+4*Time));
        line(x+i*5,y+195-signal,x+i*5,y+195+signal,A(tint,.44f+.44f*FMath::Sin(i*.37)),1.64f);
    }
    end(TEXT("TIME  /  07"),x+w,y+185,13,Mute,150,Mono);
    wrap(letter,x,y+237+9*(1-q),w-4,21,A(White,q),1.68f);
    const int count=home?2:3;
    for(int i=0;i<count;++i){
        line(x+i*44,y+487,x+i*44+34,y+487,i<=page?tint:A(Mute,.49f),i==page?2.6f:1.2f);
    }
    end(FString::Printf(TEXT("%02d     /     %02d"),page+1,count),x+w,y+475,14,tint,155,Mono);
    mAction(x,y+535,w,61,page+1<count?PP_WORD("接收下一条","Next transmission"):
        home?PP_WORD("接入行星临时互联网","Connect to the planet"):PP_WORD("检查临时升力架","Inspect the retrofit"),
        M11::Listen,0,tint,true,true);
}
void Frame::mWorkshop(){
    auto& n=J.Planet;
    const bool working=Q.Fitting();
    const int j=working?FMath::Max(0,n.Build-1):n.Build;
    const float w=480,x=W-w-93,y=Y-342;
    fade(W-838,0,838,D,A(Black,.997f),true,true,28);
    fade(W-721,0,721,D,A(Navy,.97f),true,true,24);
    fade(0,0,W,134,A(Black,.797f));fade(0,D-193,W,193,A(Black,.81f),false,true);
    label(TEXT("ASTERIA  07     /     REFIT"),49,39,14,Ivory,460,Mono,0,true);
    for(int i=0;i<3;++i){
        const C ink=j>i?Jade:j==i?Gold:Mute;
        const float px=61+208*i;
        diamond(px,D-82,5,ink);
        if(i<2)line(px+7,D-82,px+193,D-82,A(ink,.53f));
        const TCHAR* chapter=i==0?PP_WORD("承力衬板","Load plates"):i==1?PP_WORD("垂直升力架","Lift frames"):PP_WORD("循环管路","Feed lines");
        label(chapter,px+2,D-61,15,ink,189,Strong,0,true);
        label(j>i?TEXT("OK"):Digits(i+1),px-3,D-116,13,ink,177,Mono,0,true);
    }
    if(working){
        const int step=Q.FitSequence;
        const float p=Q.FittingProgress();
        const TCHAR* name[]={PP_WORD("解除冰层挤压","Freeing the keel"),PP_WORD("锚定承力座","Load bridge"),
            PP_WORD("挂接升力舱","Lift cradles"),PP_WORD("闭合冷却回路","Coolant return")};
        const TCHAR* lineA[]={
            PP_WORD("两艘拖船分担舰艏和舰艉的重量，先放索，再同步起吊。","Twin tugs pay out their bridles, then take the bow and stern in unison."),
            PP_WORD("四个承力座按各自肋位加工。上、下弦杆把载荷分给幸存的横框。","Each bridge fits one surviving frame. Upper and lower chords share the load."),
            PP_WORD("工作艇将四组升力舱送上导轨。锁销就位后，八条支柱才能放下。","The tenders slide four lift pods onto their rails. Only a locked joint can carry the legs."),
            PP_WORD("绕开破裂的旧管路。两台主机通过独立回路排热，分段试压后交接载荷。","Twin bypasses carry waste heat around the breach. Pressure test each side before release.")};
        const TCHAR* status[][3]={
            {PP_WORD("放索","Pay out"),PP_WORD("八点受力","Tension all eight"),PP_WORD("调平","Level hull")},
            {PP_WORD("托举","Carry"),PP_WORD("对准肋位","Match frames"),PP_WORD("锚定","Seat anchors")},
            {PP_WORD("滑入导轨","Guide in"),PP_WORD("锁销闭合","Pin joints"),PP_WORD("支柱落地","Set feet")},
            {PP_WORD("铺设旁路","Route bypass"),PP_WORD("连接回水","Connect return"),PP_WORD("保压检漏","Leak test")}};
        mNameplate(x,y,w,name[step],TEXT("ASTERIA  /  SALVAGE"),Gold);
        wrap(lineA[step],x,y+145,w,19.4f,White,1.5f);
        const float a=step==0?.31f:step==2?.462f:.41f;
        const float b=step==0?.48f:step==2?.655f:.736f;
        const int task=p<a?0:p<b?1:2;
        for(int i=0;i<3;++i){
            const float py=y+321.f+i*69.f;
            const C ink=task==i?Gold:task>i?Jade:Mute;
            diamond(x+6,py+13,task==i?6:3.6f,ink,1.81f);
            label(status[step][i],x+32,py,18,ink,w-116,Book);
            end(i<task?TEXT("OK"):i==task?TEXT("..."):Digits(i+1),x+w-8,py,15,ink,70,Mono);
            line(x,py+44,x+w,py+44,A(ink,.21f));
        }
        label(PP_WORD("施工遥测","Live telemetry"),x,y+560,15,Jade,285,Book);
        end(FString::Printf(TEXT("%02d %%"),FMath::FloorToInt(100*p)),x+w,y+557,18,Ivory,97,Mono);
        line(x,y+601,x+w,y+601,A(White,.19f),1.37f);
        line(x,y+601,x+w*p,y+601,Jade,2.62f);
        diamond(x+w*p,y+601,4,Jade,2.21f);
        return;
    }
    const TCHAR* names[]={PP_WORD("让龙骨重新承重","Carry the hull"),PP_WORD("借一次推力","Borrowed thrust"),
        PP_WORD("两台主机，一次点火","One last ignition"),PP_WORD("最后一格货位","One free berth")};
    const TCHAR* detail[]={
        PP_WORD("沈牧拆下最外层的休眠舱隔板。现在要决定，有多少金属值得留给落地之后。","Mu has stripped the outer sleep decks. Decide how much metal to save for the colony."),
        PP_WORD("四组升力舱装入承力座，八条支柱分摊舰重。加强姿态控制能让穿越风切变时的航向容差更大。","Four lift pods will take the weight. Reinforced controls tolerate more drift in the shear layers."),
        PP_WORD("把降温回路接到两台还能工作的发动机上。多铺一条管，就能保住低温舱里的种苗。","Route coolant to our two surviving engines. An extra circuit could keep a full tray of seedlings alive."),
        PP_WORD("只够带走一组载荷。抵达赤道后，行星上的人可以复用这些设备。","One cargo berth remains. The people on the equator can put this hardware to work.")};
    mNameplate(x,y,w,names[j],TEXT("ICE SHELF     /     MERIDIAN"),Gold);
    for(int i=0;i<3;++i){
        const float px=x+156*i;
        label(Coast::Goods(i),px,y+121,14,Mute,97,Book);
        label(Int(n.Bank[i]),px,y+146,23,Ivory,105,Mono);
    }
    wrap(detail[j],x,y+212,w,19.6f,White,1.52f);
    if(j<3){
        const TCHAR* surplus[]={PP_WORD("落地多回收 6 合金","Recover 6 extra alloy"),PP_WORD("航向容差增加，抵达多 4 电力","Wider gates and 4 power"),PP_WORD("保住 6 份种苗补给","Save 6 extra stores")};
        for(int k=0;k<2;++k){
            const float ry=y+374+114*k;
            const auto cost=n.Price(M11::Adapt,k);
            const bool can=n.Check(M11::Adapt,k)==M11::Ok;
            mAction(x,ry,w,53,k?PP_WORD("加固安装","Reinforced fitting"):PP_WORD("标准安装","Standard fitting"),M11::Adapt,k,k?Gold:Jade,k==0,k==1&&can);
            label(Coast::Cost(cost),x+4,ry+66,14,can?Mute:Red,w*.49f);
            end(can?(k?surplus[j]:PP_WORD("节省两份合金","Save 2 alloy")):PP_WORD("须为后续抢修留料","Reserve for later repairs"),x+w,ry+66,14,can?Ivory:Red,w*.51f);
        }
        label(PP_WORD("为其余工序预留合金。落地后结算加固收益。","Materials for later jobs are reserved. Bonuses arrive on landing."),x,y+635,15,Mute,w);
    }else{
        for(int i=0;i<3;++i){
            const float ry=y+339+i*67;
            bool active=i==n.Cargo;
            C ink=active?Gold:Mute;
            bool over=hit(x,ry,w,56,U::MeridianAct,M11::Manifest,0,false,i);
            if(over||active)fade(x,ry,w,54,A(ink,.15f),true);
            diamond(x+13,ry+26,active?6:4,ink,active?2.2f:1.2f);
            label(Coast::Cargo(i),x+34,ry+12,18,active?Ivory:White,179,Strong);
            end(i==0?PP_WORD("合金 +11","11 alloy"):i==1?PP_WORD("补给 +9   /   每日 +1","9 stores   /   1 per day"):
                PP_WORD("测绘 +4   /   专线 +1","4 data   /   1 extra link"),x+w-9,ry+15,16,ink,243);
            line(x,ry+55,x+w,ry+55,A(ink,.34f));
        }
        mAction(x,y+590,w,64,PP_WORD("飞往赤道    /    初阳港","Lift for Morrow"),M11::Lift,0,Jade,true,true);
    }
}
void Frame::mHelp(){
    float x=X-476,y=Y-330;
    panel(x,y,952,660,Gold,.972f);x+=42;
    mNameplate(x,y+36,874,PP_WORD("子午线指引","Meridian controls"),TEXT("FIELD OFFICE   /   011"),Gold);
    const TCHAR* cats[]={PP_WORD("飞行","Flight"),PP_WORD("驾驶","Drive"),PP_WORD("采样","Sample"),PP_WORD("行星","Planet"),PP_WORD("网络","Network"),PP_WORD("远景","Future")};
    const TCHAR* lines[]={
        PP_WORD("W / S 调俯仰，A / D 调航向。三个航标均为补给奖励，G 切换辅助。","W/S pitch, A/D yaw. Line up with three gates for bonuses. G toggles assist."),
        PP_WORD("WASD 驾驶，Shift 制动。飞行器用空格爬升、C 下降。V 切换镜头，R 回港。","WASD drives, Shift brakes. Fly up with Space, down with C. V camera, R recall."),
        PP_WORD("G 引导至当前目标。靠近后减速，按住 F。E 扫描，数字 1 至 3 换车。","G guides you to a target. Slow down and hold F. E scans. 1–3 change vehicle."),
        PP_WORD("Tab 切换现场和星图。拖动旋转，滚轮缩放。1 至 6 选站，Q / E 换页。","Tab toggles map. Drag to orbit, scroll to zoom. 1–6 select, Q/E change tabs."),
        PP_WORD("亲自接入或派工一天。安排复航后能接入车队镜头，随时转向接管。","Drive or send a crew. Assign a route, ride with your fleet and steer to take over."),
        PP_WORD("接通六站后打开议程。完成两次扩建和一项研究，再集齐三类观测。","Connect six sites. Expand two, research once and collect three types of observation.")};
    for(int j=0;j<6;++j){
        const float py=y+165+j*65;
        label(cats[j],x,py,18,Jade,130,Strong);wrap(lines[j],x+133,py,731,16.7f,White,1.39f);
        line(x,py+53,x+862,py+53,A(Mute,.17f));
    }
    button(x+559,y+573,307,51,PP_WORD("返回","Back"),U::Close,0,Gold,true,0,true);
    label(PP_WORD("F1 指引    /    H 隐藏界面    /    L 中英切换","F1 guide   /   H hide   /   L language"),x,y+585,16,Mute,516);
}
}
