// Mount the instructions at the edges. Leave the switches and cable sweep visible.
const auto& T=Ship->Trail;
const int Bench=Pilot->Workstation;
const bool Board=Bench==1, Break=Board&&T.Aux<2, Valve=Bench==2;
const bool Busy=Pilot->ToolKey!=0;
const bool Valid=Board?PPCold::Live(T.Links):Valve?T.Pressure==PPCold::Target:false;
if(Pilot->LeavingBench&&Pilot->Lean<.32f)return;
const int Keys=Break?1:Board?4:3;
const int Load=PPCold::Demand(T.Links);
const int P=Busy&&Valve?FMath::RoundToInt(FMath::Lerp(float(T.Pressure),float(PPCold::Nudge(T.Pressure,Pilot->ToolKey)),
    FMath::SmoothStep(.167f,.779f,Pilot->ToolTime/Pilot->ToolDuration))):T.Pressure;
const float Side=26*K,Top=22*K;
const FLinearColor Hot(1.f,.356f,.162f);
const FLinearColor Shade(.006f,.015f,.024f,.84f);
const FLinearColor Paper(.91f,.95f,.937f);
const FLinearColor Mark=Board&&Load>3?Hot:Valid?Cyan:Amber;
const TCHAR* Head=Board?PP_WORD("01    /    应急配电","01    /    RESERVE POWER"):Valve?PP_WORD("07    /    舱压调节","07    /    PRESSURE"):PP_WORD("05    /    记录器抢救","05    /    RECORDER RECOVERY");
FString Reading=Break?PP_WORD("主线短路","Main short"):Board?FString::Printf(TEXT("%d  /  3 A"),Load):
    Valve?FString::Printf(TEXT("%d   /   96 kPa"),P):PP_WORD("仅余   1   路","1   buffer left");
DrawRect(Shade,Side,Top,324*K,49*K);
DrawRect(Mark,Side,Top,3*K,49*K);
Txt(Head,Side+15*K,Top+13*K,Paper,1.02f,171*K);
Txt(Reading,Side+192*K,Top+14*K,Mark,.98f,124*K);
if(Board&&!Break){
    for(int j=0;j<3;j++)DrawRect(j<Load?Mark:Line,Side+(193+j*26)*K,Top+38*K,22*K,2*K);
}
FString Hint=Break?PP_WORD("先把红色手柄拉到隔离位，再更换熔毁的线束。","Pull the red isolator down before replacing the burnt harness."):
    Board?PP_WORD("给循环泵和门锁供电。点选插口接线，再点一次即可拔出。","Wire the pump and latch. Select a socket again to unplug it."):
    Valve?PP_WORD("让读数与休眠区的 96 kPa 一致，再解除门锁。","Match the cryo bay at 96 kPa to release the hatch."):
          PP_WORD("记录器还剩三段缓存。电芯自检前，只来得及抢救一段。","Three buffers survived. Save one before the cell runs its self-test.");
if(!Pilot->Feedback.IsEmpty())Hint=Pilot->Feedback;
if(Busy){
    if(Board)Hint=Break?PP_WORD("断开主线…","Isolating…"):Pilot->ToolKey==4?PP_WORD("正在合闸…","Closing breaker…"):
        (T.Links&(1<<(Pilot->ToolKey-1)))?PP_WORD("收回跨接线…","Removing jumper…"):PP_WORD("插入跨接线…","Fitting jumper…");
    if(Valve)Hint=Pilot->ToolKey==1?PP_WORD("补气中…","Filling…"):Pilot->ToolKey==2?PP_WORD("回泄中…","Venting…"):PP_WORD("核对两侧压力…","Checking pressure…");
    if(Bench==3)Hint=Pilot->ToolKey==1?PP_WORD("“检修机回不来，就让它把最后一张线路表传回来。”","“If the rover can't get back, have it send the wiring plan.”"):
                     Pilot->ToolKey==2?PP_WORD("“把种子挪到回水管旁边。停了暖气，那里还能撑一晚上。”","“Move the seeds by the return pipe. They'll last the night there.”"):
                                       PP_WORD("“应急姿态预案，避免休眠区直接承受撞击。”","“Emergency trim profile. Roll the cryo deck away from impact.”");
}
const float Row=H-98*K;
const float Span=(Break?332.f:Board?211.f:Valve?233.f:282.f)*K;
const float RowW=Span*Keys+(Keys-1)*9*K;
const float Start=X-RowW*.5f;
const float HintW=FMath::Max(RowW,668*K);
DrawRect(Shade,X-HintW*.5f,Row-43*K,HintW,38*K);
Txt(Hint,X-HintW*.5f+16*K,Row-35*K,Pilot->Feedback.IsEmpty()?White:Mark,.93f,HintW-30*K);
for(int i=0;i<Keys;++i){
    const float L=Start+(Span+9*K)*i;
    const bool Over=Region(L,Row,Span,71*K,120+i);
    const bool Linked=Board&&!Break&&i<3&&(T.Links&(1<<i));
    bool Current=Busy?i+1==Pilot->ToolKey:Over||i==Pilot->Focus;
    const FLinearColor Accent=Linked?Cyan:Current?Amber:Muted;
    DrawRect(Current?FLinearColor(.027f,.082f,.119f,.95f):Shade,L,Row,Span,71*K);
    DrawRect(Linked?Cyan:Current?Amber:Line,L,Row,Span,2*K);
    DrawRect(Line,L+12*K,Row+17*K,31*K,35*K);
    Txt(FString::FromInt(1+i),L+22*K,Row+22*K,Accent,1.06f);
    const TCHAR* Choice=Break?PP_WORD("隔离主线","Isolate"):
        Board?(i==0?PP_WORD("A    循环泵","A    Pump"):i==1?PP_WORD("B    加热器","B    Heater"):i==2?PP_WORD("C    舱门","C    Hatch"):PP_WORD("合闸","Energize")):
        Valve?(i==0?PP_WORD("补气    +7","Fill    +7"):i==1?PP_WORD("回泄    -4","Vent    -4"):PP_WORD("解锁舱门","Unlock")):
              i==0?PP_WORD("机械师    /    中继表","Mechanic   /   Relay"):i==1?PP_WORD("地质学家    /    余温","Geologist   /   Heat"):PP_WORD("驾驶员    /    姿态","Pilot   /   Trim");
    FString Caption=Break?PP_WORD("拉下手柄","Pull lever"):
        Board?(i==3?FString(Valid?PP_WORD("允许送电","Ready"):PP_WORD("检查负载","Check load")):
        FString::Printf(TEXT("%d A     %s"),PPCold::Demand(1<<i),Linked?PP_WORD("已接 • 拔出","Unplug"):PP_WORD("接入","Connect"))):
        Valve?(i==0?PP_WORD("顺时针调节","Clockwise"):i==1?PP_WORD("逆时针调节","Counterclockwise"):Valid?PP_WORD("压差归零","Equalized"):PP_WORD("联锁保护","Interlock")):
              i==0?PP_WORD("遥控范围增加 25 米","Add 25 m of remote range"):i==1?PP_WORD("户外热损耗降低 19%","Lose 19% less heat outside"):PP_WORD("断桅处锁定更快","Lock onto the mast faster");
    Txt(Choice,L+57*K,Row+10*K,Paper,1.02f);
    Txt(Caption,L+57*K,Row+39*K,Accent,.85f);
    if(Busy&&i+1==Pilot->ToolKey)DrawRect(Cyan,L,Row+68*K,Span*Pilot->ToolTime/Pilot->ToolDuration,3*K);
}
// Keep mouse/touch hit boxes attached to the real hardware. These are extra
// hit regions, not extra entries in the keyboard focus order.
if(Pilot->CanAdjust()){
    auto Hit=[&](FVector Position,double R,double Ht,int Key){
        FVector2D Point,TopEdge;
        if(!PlayerOwner->ProjectWorldLocationToScreen(Ship->GetActorLocation()+Ship->Deck(Position),Point) ||
           !PlayerOwner->ProjectWorldLocationToScreen(Ship->GetActorLocation()+Ship->Deck(Position+FVector(0,0,10)),TopEdge))return;
        const double Cm=FVector2D::Distance(Point,TopEdge)*.1;
        const FVector2D SpanPx(FMath::Max(R*Cm,25.*K),FMath::Max(Ht*Cm,24.*K));
        FBox2D RectPx(Point-SpanPx,Point+SpanPx);
        Pilot->Hardware.Add({RectPx,119+Key});
        if(RectPx.IsInside({MX,MY})){
            for(float I:{-1.f,1.f})for(float J:{-1.f,1.f}){
                const float U=Point.X+I*SpanPx.X,V=Point.Y+J*SpanPx.Y;
                DrawLine(U,V,U-I*9*K,V,Cyan,1.5f*Hair);
                DrawLine(U,V,U,V-J*9*K,Cyan,1.5f*Hair);
            }
        }
    };
    if(Board){
        if(!Break)for(int j=0;j<3;++j)Hit({-76.+j*26,-220,143},11.55,25,1+j);
        Hit({6,-208,144},14,22,Break?1:4);
    }
    if(Valve){
        Hit({341,169,97},11,11,1);
        Hit({341,217,97},11,11,2);
        Hit({338,193,135},23,21,3);
    }
}
const float BackX=W-Side-141*K;
const bool OverExit=Region(BackX,Top,141*K,49*K,0);
DrawRect(Shade,BackX,Top,141*K,49*K);
Txt(Pilot->LeavingBench?PP_WORD("收起工具…","Packing up…"):PP_WORD("收起工具","Stow tools"),BackX+17*K,Top+13*K,OverExit||Pilot->Focus==Keys?Amber:White,.94f);
