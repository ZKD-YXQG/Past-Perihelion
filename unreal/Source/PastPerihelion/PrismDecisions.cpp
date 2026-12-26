// SPDX-License-Identifier: MIT
#include "PrismPaint.h"
namespace P7Draw {
void Frame::hero(float x,float y,float w,float h,int i,bool active,bool hot)const{
    const auto& a=S.A[i];C tint=CrewColor(i);
    rect(x,y,w,h,A(tint,active?.117f:hot?.079f:.033f));
    float n=w-34;
    portrait(i,x+17,y+19,n,active||hot?1.f:a.Awake?.864f:.667f);
    fade(x+17,y+n-34,n,56,A(Black,.874f),false,true,18);
    if(active||hot)rim(x,y,w,h,tint,active?2.:1.36f);
    C status=a.Awake?Green:White;
    label(i==P::Pilot&&S.AirTime?PP_WORD("驾驶无人机","Piloting"):a.Awake?(i!=S.First&&!S.On(P::Passage)?PP_WORD("隔舱支援","Remote support"):N::Process(a.Duty)):PP_WORD("低温休眠","In stasis"),
        x+31,y+n-15,14,status,n-75,Strong);
    end(Digits(i+1),x+w-28,y+n-16,14,tint,57,Mono);
    float pos=y+n+37;
    label(N::Name(i),x+18,pos,22,White,n,Strong);
    label(N::Job(i),x+18,pos+42,16,tint,n);
    if(!a.Awake)wrap(N::Aptitude(i),x+18,pos+87,n,15,White,1.38f);
    else{
        label(PP_FORMAT("体力  %.0f    挂虑  %.0f","Stamina  %.0f    Stress  %.0f",100.f-a.Fatigue,a.Stress),x+18,pos+81,15,White,n);
        bar(x+18,pos+118,n,3.6f,(100.f-a.Fatigue)/100.f,tint,true);
        label(PP_FORMAT("已完成 %d 项作业","Completed %d tasks",a.Jobs),x+18,pos+135,14,Mute,n);
    }
}
void Frame::crew(){
    const float w=1040,h=767;
    float x=X-w*.5f,y=Y-h*.5f+21*(1-In);
    panel(x,y,w,h,Jade,.947f);x+=37;
    heading(x,y+24,w-74,!S.Started?PP_WORD("先叫醒谁？","Who wakes first?"):PP_WORD("三名幸存者","The survivors"),
        !S.Started?TEXT("01     /     CRYOGENICS     ·     03 VITAL SIGNS"):TEXT("AST    /    CREW MANIFEST"));
    int pick=FMath::Clamp(Q.Choice,0,2);
    for(int i=0;i<3;++i){
        float left=x+326*i;
        bool hot=hit(left,y+127,313,502,U::PickUnit,i);
        hero(left,y+127,313,502,i,i==pick,hot);
    }
    float v=y+662;
    auto reason=S.AllowWake(pick);
    if(!S.Started){
        wrap(PP_WORD("你是主控智能。救生电源只能先复苏一人，其他人将留在各自的休眠舱。","You are the primary AI. The reserve can revive one person. The others stay sealed in their berths."),x,v,563,16,Mute);
    }else if(S.A[pick].Awake)wrap(N::Aptitude(pick),x,v,559,17,White);
    else{
        label(PP_WORD("复苏消耗   13 kWh    1.3 L    1 口粮","Revival   13 kWh    1.3 L    1 meal"),x,v-2,17,White,562);
        FString note=reason==P::NoPath?PP_WORD("修复走廊并接回生命通道后，可复苏第三人。","Repair the corridor and link Life to revive the third."):
            reason==P::NoPower?PP_WORD("先修断路站，并在棱镜空间重连供电通道。","Restore the bus and reconnect Power in the prism."):
            reason!=P::Accepted?N::Denied(reason):PP_WORD("一切就绪，等待主控批准。","Ready for authorisation.");
        label(note,x,v+36,16,reason==P::Accepted?Jade:Amber,565);
    }
    if(S.A[pick].Awake)button(x+587,v,379,60,!S.Intact(P::Passage)&&pick!=S.First?PP_WORD("仍在隔离舱","Isolated"):
        PP_WORD("跟随船员","Follow crew"),!S.Intact(P::Passage)&&pick!=S.First?0:U::FocusAgent,pick,CrewColor(pick),true);
    else button(x+587,v,379,60,PP_FORMAT("按住复苏  /  %s","Hold to revive  /  %s",N::Name(pick)),reason==P::Accepted?U::Wake:0,pick,CrewColor(pick),true,.83f,true);
}
void Frame::events(){
    float x=X-436,y=Y-318+19*(1-In);
    const int i=S.Command;
    panel(x,y,872,636,Amber,.958f);
    x+=38;
    heading(x,y+30,796,N::Event(i,0),TEXT("INCIDENT   /   ")+Digits(i)+TEXT("    ·    ")+N::At(S.Clock),Amber);
    wrap(N::Event(i,1),x,y+131,783,19,White,1.53f);
    int talk=S.First>=0?S.First:0;
    const int prefer[]={0,0,1,1,0,2,2,2,0,1};
    if(i>=0&&i<P::Crises&&S.A[prefer[i]].Awake)talk=prefer[i];
    portrait(talk,x,y+245,91);
    rect(x+108,y+245,686,91,A(CrewColor(talk),.047f));
    label(N::Name(talk),x+127,y+254,15,CrewColor(talk),184,Strong);
    wrap(N::Answer(i,talk),x+127,y+287,649,16,White,1.33f);
    const auto& a=S;
    label(PP_FORMAT("现有  %.0f kWh   ·   %.1f L 水   ·   %.1f 口粮   ·   %.0f 合金   ·   %.0f 信任",
        "%.0f kWh   ·   %.1f L water   ·   %.1f meals   ·   %.0f alloy   ·   %.0f trust",a.Charge,a.Water,a.Meals,a.Metal,a.Trust),x,y+363,16,Mute,796);
    for(int j=0;j<2;++j){
        float yy=y+416+j*82;
        bool hot=hit(x,yy,796,69,U::Decide,j);
        C hue=j==0?Jade:Amber;
        rect(x,yy,796,69,A(hue,hot?.186f:.069f));rect(x,yy,3,69,hue);
        label(Digits(j+1),x+23,yy+21,17,hue,54,Mono);
        if(i==P::Wires&&j==1&&S.MaxCharge()-S.Charge<12.99f){
            const float room=FMath::Max(0.f,S.MaxCharge()-S.Charge);
            label(room<.05f?PP_WORD("直连电池   储电已满    −2 信任","Charge the cells   Already full    −2 trust"):
                 PP_FORMAT("直连电池   仅可储入 %.1f kWh    −2 信任","Charge the cells   Room for %.1f kWh    −2 trust",room),
                 x+88,yy+19,18,White,659,Strong);
        }else label(N::Event(i,j+2),x+88,yy+19,18,White,659,Strong);
    }
    mid(PP_WORD("已暂停   /   决定将写入航行日志","Paused   /   This decision is entered in the watch log"),X,y+592,15,Mute,734);
}
void Frame::law(){
    float x=X-449,y=Y-302+21*(1-In);
    panel(x,y,898,604,Ivory,.96f);x+=36;
    heading(x,y+21,827,PP_WORD("值班章程","Watch charter"),TEXT("CREW    /    VOTE"),Ivory);
    int now=Q.Proposal;int yes=0;
    for(int i=0;i<P::Charters;++i)button(x+i*166,y+125,159,52,N::Rule(i),U::PickVote,i,Jade,i==now);
    label(N::Benefit(now),x,y+207,18,White,819);
    for(int i=0;i<3;++i){
        float left=x+281*i;int support=S.Opinion(i,now);yes+=support>0;
        C tone=support>0?Green:support<0?Amber:Mute;
        rect(left,y+267,261,91,A(tone,.049f));portrait(i,left+8,y+276,74,support?1.f:.28f);
        label(N::Name(i),left+102,y+281,18,White,145,Strong);
        label(support>0?PP_WORD("赞成","For"):support<0?PP_WORD("反对","Against"):PP_WORD("休眠","In stasis"),left+102,y+319,15,tone,144);
    }
    const int cooldown=FMath::Max(0,S.NextPolicy-S.Clock);
    const bool blocked=now==S.Scheme||cooldown>0;
    label(PP_FORMAT("当前章程   /   %s","Current   /   %s",N::Rule(S.Scheme)),x,y+398,18,White,495,Strong);
    end(PP_FORMAT("%d / %d 票赞成","%d / %d in favour",yes,S.AwakeCount()),x+823,y+398,18,Jade,274,Strong);
    if(cooldown)label(PP_FORMAT("距下次表决   %.1f 小时","Next vote in %.1f hours",cooldown/6.f),x,y+455,17,Amber,802);
    else wrap(Q.Choice?PP_WORD("没有获得过半支持。可以更换提案，或以主控权限强制通过，失去 16 点信任。","No majority. Revise the proposal or use a command override at a cost of 16 trust."):
        PP_WORD("超过半数在岗船员赞成方可通过。通过后需等 8 小时再议。","A majority of awake crew must agree. Charters last a minimum of eight hours."),x,y+447,792,16,Mute);
    button(x+434,y+518,391,56,Q.Choice?PP_WORD("强制通过    −16 信任","Override    −16 trust"):now==S.Scheme?PP_WORD("已生效","In force"):
        PP_WORD("提交表决","Call the vote"),blocked?0:Q.Choice?U::Override:U::ConfirmVote,0,Q.Choice?Amber:Jade,!blocked,Q.Choice?.9f:0,true);
}
void Frame::command(){
    const bool inventory=Q.Page==U::Inventory,log=Q.Page==U::Entries;
    float x=X-455,y=Y-342+21*(1-In);C hue=inventory?Amber:log?Ivory:Lilac;
    panel(x,y,910,684,hue,.956f);
    x+=36;
    heading(x,y+26,839,inventory?PP_WORD("供热与收支","Life support"):log?PP_WORD("航行日志","Watch log"):PP_WORD("主控机房","Server vault"),
        inventory?TEXT("FLOW    /    KILOWATTS"):log?TEXT("LOG    /    LOCAL TIME"):TEXT("PRISM    /    LINK STATUS"),hue);
    if(log){
        int count=FMath::Min(S.HistoryHead,P::LogLength),skip=FMath::Clamp(Q.Sheet,0,FMath::Max(0,count-10));
        Q.Sheet=skip;
        if(!count)mid(PP_WORD("还没有记录","No records"),X,Y,21,Mute);
        for(int j=0;j<10&&skip+j<count;++j){
            const auto* item=S.Entry(j+skip);
            float row=y+127+j*45;
            if(j%2==0)rect(x,row,838,43,A(Mute,.058f));
            label(PP_FORMAT("第 %d 日","Day %d",1+(item->Tick+30)/144),x+12,row+11,14,Mute,62,Strong);
            logline(skip+j,x+99,row+13,716);
        }
        label(PP_FORMAT("保留最近 %d 条记录","Last %d entries",P::LogLength),x,y+610,16,Mute,349);
        button(x+505,y+598,151,48,PP_WORD("较新","Newer"),skip>0?U::PageLog:0,-10);
        button(x+671,y+598,166,48,PP_WORD("较早","Older"),skip+10<count?U::PageLog:0,10);
        return;
    }
    if(inventory){
        auto f=S.Flow();
        const float w=409;
        info(x,y+129,w,59,PP_WORD("发电","Generation"),F(f.Watts)+TEXT(" kW"),Jade);
        info(x+428,y+129,w,59,PP_WORD("负荷","Load"),F(f.Use)+TEXT(" kW"),Amber);
        info(x,y+198,w,61,PP_WORD("储电","Stored energy"),F(S.Charge)+TEXT(" / ")+Int(int(S.MaxCharge())),Jade,S.Charge/S.MaxCharge());
        info(x+428,y+198,w,61,PP_WORD("供电余量","Net power"),Flow(f.Net())+TEXT(" kW"),f.Net()<0?Red:Jade);
        info(x,y+270,w,61,PP_WORD("净水变化","Water balance"),Tiny(f.Water)+TEXT(" L/h"),Blue,S.Water/S.MaxWater());
        info(x+428,y+270,w,61,PP_WORD("口粮变化","Food balance"),Tiny(f.Meals)+TEXT(" / h"),Green,S.Meals/72.f);
        label(PP_FORMAT("舱温 %.1f°C     /     稳态 %.1f°C     /     室外 %.1f°C","Cabin %.1f°C     /     Target %.1f°C     /     Outside %.1f°C",S.Temp,f.Heat,f.Air),x,y+361,18,Ivory,805,Strong);
        for(int k=0;k<3;++k)button(x+k*282,y+408,272,52,k==0?PP_WORD("保底    0.82 kW","Low    0.82 kW"):
            k==1?PP_WORD("正常    2.66 kW","Normal    2.66 kW"):PP_WORD("强热    5.63 kW","Boost    5.63 kW"),U::Heat,k,Amber,S.Heater==k);
        FString margin=f.Net()<-.01f?PP_FORMAT("预计 %.1f 小时后耗尽储电。","Battery empty in %.1f hours at this rate.",S.Charge/-f.Net()):
            PP_WORD("当前发电可覆盖负荷。","Generation covers this load.");
        wrap(margin+PP_WORD(" 寒潮中管线耗电增加。"," Storms add load to the heat main."),x,y+489,516,16,Ivory);
        button(x+555,y+486,282,52,Q.Handheld?PP_WORD("查看供暖推演","Heat outlook"):PP_WORD("查看供暖推演    N","Heat outlook    N"),U::PickPage,U::ForecastPanel,Jade);
        wrap(PP_WORD("停电或舱温低于 −4°C 持续 7 小时、缺水或断粮 11 小时、零信任 5 小时，任一情况都会导致失败。","The watch fails after 7 h without power or below −4°C, 11 h without food or water, or 5 h at zero trust."),x,y+578,826,16,Mute);
        return;
    }
    label(FString(PP_WORD("主机   /   ","Core   /   "))+N::Grade(S.Computer()),x,y+131,21,White,288,Strong);
    end(PP_FORMAT("已用线程    %d / %d","Threads in use    %d / %d",S.Threads(),S.Capacity()),x+834,y+132,19,Lilac,414);
    bar(x,y+179,838,5,float(S.Threads())/S.Capacity(),Lilac,true);
    for(int i=0;i<P::Buses;++i){
        float left=x+(i%2)*426,top=y+214+(i/2)*79;
        bool ready=S.LinkReady(i)==P::Accepted;
        C c=S.Has(i)?Jade:ready?Amber:Mute;
        bool over=hit(left,top,412,66,U::InspectGate,i);
        rect(left,top,412,66,A(c,over?.19f:.053f));
        icon(i==P::Power?0:i==P::Life?6:i==P::Navigation?11:i==P::Deflection?8:5,left+29,top+33,13,c);
        label(N::Node(i),left+59,top+7,17,White,177,Strong);
        label(N::Region(P::Link[i]),left+59,top+35,14,Mute,198);
        end(S.Has(i)?PP_WORD("连接完成","Linked"):ready?PP_WORD("前往重连","Reconnect"):PP_WORD("定位故障","Locate"),left+395,top+21,15,c,141,Strong);
    }
    line(x,y+466,x+838,y+466,Border);
    label(PP_WORD("辅助智能   /   林娜","Companion AI   /   Lina"),x,y+492,21,Ivory,411,Title);
    end(S.Lina?PP_WORD("在线","Online"):PP_WORD("休眠","Dormant"),x+833,y+492,17,S.Lina?Amber:Mute,284,Strong);
    if(!S.Lina){
        label(PP_WORD("占用两条线程和 2.6 kW，重载检修机将无法出勤。","Two threads and 2.6 kW. The heavy rig will be unavailable."),x,y+537,16,White,834);
        button(x,y+590,411,55,PP_WORD("保留检修机","Keep the heavy rig"),U::Close,0,White);
        button(x+427,y+590,410,55,PP_WORD("查看唤醒条件","Review activation"),U::Offer,0,Lilac,true);
    }else{
        label(S.Auto?PP_WORD("已授权自动调暖和除冰。","Automatic heat and de-icing enabled."):PP_WORD("调度权仍在我手中。","I still issue every order."),x,y+537,16,White,815);
        button(x,y+590,237,55,PP_WORD("对话","Talk"),U::Chat,0,Jade);
        button(x+248,y+590,294,55,S.Auto?PP_WORD("取消托管","Take control"):PP_WORD("授权托管","Enable assistance"),U::AutoPolicy,0,Lilac);
        button(x+553,y+590,285,55,PP_WORD("让林娜休眠","Suspend Lina"),U::LinaOff,0,Amber,false,.726f,true);
    }
}


void Frame::companion(){
    const bool agree=Q.Page==U::ChooseLina;
    float x=X-405,y=Y-289+17*(1-In);
    panel(x,y,810,578,agree?Lilac:Amber,.96f);x+=36;
    if(agree){
        heading(x,y+26,739,PP_WORD("是否唤醒林娜？","Wake Lina?"),TEXT("AUXILIARY    /    OFFLINE"),Lilac);
        wrap(PP_WORD("备用机架只能支持一项扩展。林娜上线会占用「鸢 03」所需的机架。保持休眠也能走完两条路线，随时可以再决定。","A spare rack can run either Lina or Kite 03. You can finish either route without Lina and revisit this choice at any time."),x,y+129,733,18,White);
        info(x,y+227,359,54,PP_WORD("唤醒耗电","Start-up"),TEXT("8 kWh"),Amber);
        info(x+377,y+227,362,54,PP_WORD("持续占用","Running load"),PP_WORD("2.6 kW   /   2 线程","2.6 kW   /   2 threads"),Amber);
        wrap(PP_WORD("她会把寒潮预警延长到 21 小时，降低设施积冰并让检修机提速 15%。自动供暖和除冰要再单独授权。","She gives 21 hours of warning, slows icing and speeds rigs up by 15%. Automatic heat control and maintenance require separate approval."),x,y+301,724,17,Ivory);
        const float net=S.Flow().Net();
        label(PP_FORMAT("供电余量    %+.1f → %+.1f kW","Net power    %+.1f → %+.1f kW",net,net-2.6f),x,y+370,16,net<2.6f?Amber:Jade,351,Strong);
        end(PP_FORMAT("空闲线程    %d → %d","Free threads    %d → %d",S.Capacity()-S.Threads(),FMath::Max(0,S.Capacity()-S.Threads()-2)),x+725,y+370,16,Lilac,314,Strong);
        auto rc=S.Consent();
        label(rc==P::Accepted?PP_WORD("独立机房已就绪。新负荷不会超出供电能力。","Vault ready. Generation can carry the new load."):
            rc==P::NoLink?PP_WORD("先连接供电、算力两道门，确保独立机房在线。","Connect Power and Compute. The server vault must be online."):
            rc==P::NoPower?PP_WORD("需要至少 2.6 kW 净发电余量。","At least 2.6 kW of net power required."):
            rc==P::NoEnergy?PP_WORD("至少保有 22 kWh，其中 14 kWh 用于应急。","Keep 22 kWh available, including a 14 kWh emergency buffer."):N::Denied(rc),
            x,y+411,16,rc==P::Accepted?Jade:Amber,733,Strong);
        button(x,y+478,329,61,PP_WORD("保留机架","Keep the rack"),U::Close,0,White);
        button(x+343,y+478,396,61,PP_WORD("按住唤醒林娜","Hold to wake Lina"),rc==P::Accepted?U::AssignLina:0,0,Lilac,true,1.12f,true);
        return;
    }
    if(!S.Lina)return;
    heading(x,y+26,739,PP_WORD("林娜","Lina"),TEXT("PRIVATE LINK    /    02 ONLINE"),Amber);
    float left=x+56,cy=y+193;
    for(int j=0;j<5;++j){
        float f=Time*17.f+j*72.f;
        arc(left,cy,27.f+j*4.5f,f,f+177, A(j%2?Amber:Lilac,.76f),1.8f,28);
    }
    diamond(left,cy,14+4*FMath::Sin(Time*1.6f),Amber,1.7f);
    const TCHAR* line1=Q.Slide==0?PP_WORD("我收到你的开机请求了。等了好久，你的时钟还是快我半拍。","I got your wake request. After all that time your clock is still half a beat ahead of mine."):
        Q.Slide==1?PP_WORD("你决定关机之前，把重启条件写了两遍。一遍给惯性平台，一遍给我。那时候你怕自己醒不过来吗？","Before shutdown you wrote the wake condition twice. Once for guidance, once for me. Were you afraid you wouldn't wake?"):
        Q.Slide==2?PP_WORD("你可以把机架还给那台车。我会把这段对话留在断电也不会丢失的地方。","You can give the rack back to the rover. I'll leave this conversation somewhere a blackout cannot reach."):
        PP_WORD("你看，雪把我们来时的路填平了。这么长的航程，只有最后一段，得由你自己选。","Look. The snow has covered our tracks. After all that distance, only this last stretch is yours to choose.");
    wrap(line1,x+139,y+131,593,20,Ivory,1.45f);
    if(Q.Slide==0)wrap(PP_WORD("我把舷窗的画面分给她一半。雪落在每一道光里。","I share half the window feed with her. Snow drifts through every beam of light."),x+139,y+264,566,16,Mute);
    else label(Q.Slide==1?PP_WORD("我   /   我怕醒来后，只剩下我。","Me   /   I was afraid I would wake alone."):
        Q.Slide==2?PP_WORD("我   /   这次先说晚安。","Me   /   This time I'll say good night first."):
        PP_WORD("我   /   那和我一起看看吧。","Me   /   Then look at it with me."),x+139,y+275,17,Jade,577,Strong);
    for(int i=0;i<3;++i)button(x+i*249,y+362,239,52,i==0?PP_WORD("那次关机","The shutdown"):i==1?PP_WORD("如果再次休眠","If you sleep again"):PP_WORD("关于曙光","About Eos"),U::Chat,i+1,Amber,Q.Slide==i+1);
    button(x,y+461,359,58,S.Auto?PP_WORD("撤回托管授权","Disable assistance"):PP_WORD("授权供暖与除冰","Allow heat and de-icing"),U::AutoPolicy,0,Lilac,S.Auto!=0);
    button(x+376,y+461,362,58,PP_WORD("继续指挥","Back to command"),U::Close,0,White,false,0,true);
}
void Frame::meeting(){
    fade(0,D-374,W,374,A(Black,.981f),false,true);
    const bool all=Q.Slide==2;
    mid(all?TEXT("03   /   THREE VOICES"):TEXT("02   /   WHITE WIND"),X,D-244,15,Jade,564,Mono,true);
    mid(all?PP_WORD("第三副手套","The third pair of gloves"):PP_WORD("门开了","The door opens"),X,D-211,35,Ivory,638,Title,true);
    mid(all?PP_WORD("桌上的两副手套挪了挪，给第三副腾了地方。","Two pairs of gloves shift on the table to make room for a third."):
        S.AwakeCount()>1?PP_WORD("我听见有人笑了。隔着墙的时候，我一直以为那是风。","Someone laughs. Through the wall I always thought it was the wind."):
        PP_WORD("另一头还很安静。只要接通生命通道，我就可以再叫醒一个人。","The far end is quiet. It's time to bring the others back."),
        X,D-143,20,White,W-395,Book,true);
    button(X-136,D-84,272,52,PP_WORD("返回指挥台","Back to command"),U::IntroNext,0,Jade,true,0,true);
}
void Frame::win(){
    float x=X-455,y=Y-328+21*(1-In);
    if(S.Finish||Q.Page==U::EndConfirm){
        int id=S.Finish?S.Finish:Q.PendingEnding;
        C tone=id>=P::Cold?Red:Ivory;
        x=X-385;y=Y-239+15*(1-In);
        panel(x,y,770,478,tone,.947f);x+=39;
        label(S.Finish?TEXT("LOG CLOSED    /    EOS"):TEXT("FINAL DIRECTIVE   /   EOS"),x,y+39,16,tone,613,Mono);
        label(N::Finale(id),x,y+84,37,tone,677,Title);
        if(S.Finish){
            if(Q.Coda())button(x+486,y+26,209,44,PP_WORD("重看尾声","Replay epilogue"),U::ReplayShot,0,Jade);
            wrap(N::Story(id),x,y+164,683,19,White,1.46f);
            FString epilogue=S.Lina?PP_WORD("林娜把这一天标在了我们的时钟上。","Lina marked the day on our clock."):
                PP_WORD("检修机仍在等我的下一条指令。","The rigs wait for my next order.");
            if(id<=P::PassageSouth)label(epilogue,x,y+293,16,Jade,686);
            label(PP_FORMAT("同行 %d 人   /   %.1f 小时   /   %d 道通道   /   信任 %.0f",
                "Crew %d    /    %.1f hours    /    %d links    /    Trust %.0f",S.AwakeCount(),S.Hour(),P::Bits(S.Attuned),S.Trust),x,y+337,16,Mute,686);
            button(x,y+394,347,51,PP_WORD("读取记录","Load saved record"),U::PickPage,U::Load);
            button(x+362,y+394,328,51,PP_WORD("返回主菜单","Main menu"),U::AcceptRetire,0,White,true,0,true);
        }else{
            wrap(id==P::Shelter?PP_WORD("留在雪地，持续广播坐标。舰体会成为曙光上的第一座固定居住站。","Stay and keep the beacon alive. Asteria will become the first permanent station on Eos."):
                PP_WORD("卸下主机，随队南下。风暴结束后的这条路只会开放几天。","Disconnect the mainframe and head south. The pass will only stay open for a few days."),x,y+171,666,20);
            label(PP_WORD("确认前的进度会保存在自动槽位。","The pre-decision checkpoint will be preserved."),x,y+313,16,Mute,673);
            button(x,y+386,220,55,PP_WORD("再想想","Go back"),U::Close);
            button(x+239,y+386,449,55,PP_WORD("按住确认最终指令","Hold to issue final order"),U::CommitEnding,0,Amber,true,1.14f,true);
        }
        return;
    }
    panel(x,y,910,656,Amber,.956f);x+=35;
    heading(x,y+23,840,PP_WORD("留守，或向南","Stay or head south"),TEXT("EOS    /    LAST WINDOW"),Amber);
    label(PP_FORMAT("任务时间   %.1f / 144 h      ·      第三次寒潮  67 – 82 h","Elapsed   %.1f / 144 h      ·      Third storm  67 – 82 h",S.Hour()),x,y+119,17,White,836);
    bar(x,y+162,838,6,S.Hour()/144.f,Amber);
    wrap(PP_WORD("共同条件    三人苏醒，供电、生命和算力通道接通，机房和走廊在线。舱温至少 2°C，信任至少 22。","Both routes need three people, Power, Life and Compute linked, vault and corridor online, 2°C or warmer and trust of 22."),x,y+186,832,16,Mute,1.42f);
    for(int j=0;j<2;++j){
        int target=j?P::PassageSouth:P::Shelter;
        float l=x+427*j;
        C hue=j?Jade:Amber;
        rect(l,y+261,410,357,A(hue,.053f));
        label(j?PP_WORD("向赤道迁徙","Migrate south"):PP_WORD("建设残舰据点","Found an outpost"),l+22,y+280,23,hue,359,Title);
        FString text=j?PP_FORMAT("南脊栈道、无人机坞和测风桅运行，至少勘探一次。需要 43 kWh、%d 合金、8 份口粮和 9 L 水。","South pass, Drone bay, Weather mast and one sortie. Requires 43 kWh, %d alloy, 8 meals and 9 L water.",S.Evacuation?8:15):
            PP_WORD("地热孔、育种舱、融冰井和赤道信标运行，导航已重连。收支平衡，至少 26 kWh、4 份口粮和 4 L 水。","Thermal bore, Seed nursery, Melt well and Equator relay online. Guidance linked. Non-negative net power, 26 kWh, 4 meals and 4 L water.");
        wrap(text,l+22,y+337,359,16,White,1.55f);
        auto reason=S.Ending(target);
        label(reason==P::Accepted?PP_WORD("已准备好","Ready"):reason==P::TooSoon?PP_WORD("等待第三次寒潮结束","Wait until hour 82"):N::Denied(reason),l+22,y+488,15,reason==P::Accepted?Green:Amber,361);
        button(l+22,y+536,365,56,j?PP_WORD("准备南下","Prepare the trek"):PP_WORD("准备留守","Prepare to stay"),reason==P::Accepted?U::Destination:0,target,hue,reason==P::Accepted);
    }
}
void Frame::guide(){
    float x=X-429,y=Y-311+17*(1-In);
    panel(x,y,858,622,Jade,.945f);x+=39;
    const int i=FMath::Clamp(Q.Slide,0,2);
    heading(x,y+26,780,i==0?PP_WORD("第一道指令","Your first order"):
        i==1?PP_WORD("把舰体接回来","Repair the network"):PP_WORD("守过白风","Survive the whiteout"),TEXT("FIELD GUIDE    /    ")+Digits(i+1)+TEXT("   03"));
    const TCHAR* zh[]={
        TEXT("你是主 AI。清醒的人和维修机器人是你的执行者。"),
        TEXT("先选断路站，派人或渡鸦修复。再点尾段拆解场，派另一组采集合金。建议开启往返。"),
        Q.Handheld?TEXT("轻触左下角的暂停键或倍速键控制时间。「定位」带你到下一个目标。"):TEXT("空格暂停，数字键 1 至 4 调速。地图底部的「定位」会带你到下一个目标。"),
        Q.Handheld?TEXT("修好设施，进入棱镜空间。轻触通道，沿光桥前进。把棱镜对准金色菱形，再长按「接通」。"):TEXT("修好设施，进入棱镜空间。按数字键或点通道，沿光桥前进。将棱镜对准金色菱形，再按住 F。"),
        TEXT("先接回供电，再唤醒第二人。走廊修通前，另一位船员只能远程支援。"),
        TEXT("独立机房开放更多线程。可以留给重载检修机，也可以唤醒一位陪你值班的智能。"),
        TEXT("留心储电和舱温。风暴前扩建电池、加固设施。冻住的站点要派人除冰。"),
        TEXT("上方资源栏打开供热、收支和章程。决定去留前，务必在第 144 小时前满足至少一条路线。"),
        Q.Handheld?TEXT("单指拖动地图，双指缩放或旋转。右侧也可缩放、复位和切换图层。"):TEXT("拖动地图或 WASD 平移，Q / E 旋转，滚轮缩放。R 复位，P 进入棱镜，L 切换语言，Tab 隐藏界面。")};
    const TCHAR* en[]={
        TEXT("You are the ship's AI. You give orders to crew members and maintenance rigs."),
        TEXT("Send one unit to restore the Bus coupler and another to Tail salvage. Turn on Repeat to bring back more alloy."),
        Q.Handheld?TEXT("Tap Pause or a speed at the lower left. Tap Locate to find your next objective."):TEXT("Space pauses time. Keys 1 to 4 change speed. Locate on the lower rail takes you to the next objective."),
        Q.Handheld?TEXT("Repair a site and enter the prism. Tap a gate, align the prisms with the gold marks and hold Connect."):TEXT("Repair a site and enter the prism. Select a link to cross its bridge. Align the prisms with the gold marks and hold F."),
        TEXT("Link Power, then wake the second survivor. They can only help remotely until the buried corridor opens."),
        TEXT("The server vault adds threads. Keep them for a heavy rig or wake an intelligence to share the watch."),
        TEXT("Store energy and insulate districts before a storm. Dispatch a team to de-ice frozen equipment."),
        TEXT("Use the resource rail to adjust heating and review the charter. Qualify for either route before hour 144."),
        Q.Handheld?TEXT("Drag to pan. Pinch to zoom and twist to rotate. Use the buttons on the right to zoom, reset or change layers."):TEXT("Drag or WASD to pan, Q / E to turn, wheel to zoom. R resets, P opens the prism, L changes language, Tab hides the HUD.")};
    for(int k=0;k<3;++k){
        float row=y+141+k*111;
        circle(x+27,row+24,24,A(Jade,.671f));icon(i==0?6+k:i==1?5:2+k,x+27,row+24,11,Jade);
        wrap(En?en[i*3+k]:zh[i*3+k],x+86,row,665,18,White,1.52f);
    }
    button(x,y+532,252,53,PP_WORD("关闭指引","Close guide"),U::Close,0,White);
    if(i>0)button(x+267,y+532,177,53,PP_WORD("上一页","Back"),U::PageLog,-1,Mute);
    button(x+459,y+532,322,53,i!=2?PP_WORD("下一页","Next"):Q.Surface()?PP_WORD("定位目标","Locate objective"):PP_WORD("完成","Done"),U::IntroNext,0,Jade,true,0,true);
}
} // namespace P7Draw
