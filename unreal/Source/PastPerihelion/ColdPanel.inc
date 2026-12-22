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
const TCHAR* Head=Board?TEXT("01    /    应急配电"):Valve?TEXT("07    /    舱压调节"):TEXT("05    /    记录器抢救");
FString Reading=Break?TEXT("主线短路"):Board?FString::Printf(TEXT("%d  /  3 A"),Load):
    Valve?FString::Printf(TEXT("%d   /   96 kPa"),P):TEXT("仅余   1   路");
DrawRect(Shade,Side,Top,324*K,49*K);
DrawRect(Mark,Side,Top,3*K,49*K);
Txt(Head,Side+15*K,Top+13*K,Paper,1.02f);
Txt(Reading,Side+192*K,Top+14*K,Mark,.98f);
if(Board&&!Break){
    for(int j=0;j<3;j++)DrawRect(j<Load?Mark:Line,Side+(193+j*26)*K,Top+38*K,22*K,2*K);
}
FString Hint=Break?TEXT("先把红色手柄拉到隔离位，再更换熔毁的线束。"):
    Board?TEXT("给循环泵和门锁供电。点选插口接线，再点一次即可拔出。"):
    Valve?TEXT("让读数与休眠区的 96 kPa 一致，再解除门锁。"):
          TEXT("记录器还剩三段缓存。电芯自检前，只来得及抢救一段。");
if(!Pilot->Feedback.IsEmpty())Hint=Pilot->Feedback;
if(Busy){
    if(Board)Hint=Break?TEXT("断开主线…"):Pilot->ToolKey==4?TEXT("正在合闸…"):
        (T.Links&(1<<(Pilot->ToolKey-1)))?TEXT("收回跨接线…"):TEXT("插入跨接线…");
    if(Valve)Hint=Pilot->ToolKey==1?TEXT("补气中…"):Pilot->ToolKey==2?TEXT("回泄中…"):TEXT("核对两侧压力…");
    if(Bench==3)Hint=Pilot->ToolKey==1?TEXT("“检修机回不来，就让它把最后一张线路表传回来。”"):
                     Pilot->ToolKey==2?TEXT("“把种子挪到回水管旁边。停了暖气，那里还能撑一晚上。”"):
                                       TEXT("“收回左翼，抬高休眠区。剩下的推力都给我。”");
}
const float Row=H-98*K;
const float Span=(Break?332.f:Board?211.f:Valve?233.f:282.f)*K;
const float RowW=Span*Keys+(Keys-1)*9*K;
const float Start=X-RowW*.5f;
const float HintW=FMath::Max(RowW,668*K);
DrawRect(Shade,X-HintW*.5f,Row-43*K,HintW,38*K);
Txt(Hint,X-HintW*.5f+16*K,Row-35*K,Pilot->Feedback.IsEmpty()?White:Mark,.93f);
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
    const TCHAR* Choice=Break?TEXT("隔离主线"):
        Board?(i==0?TEXT("A    循环泵"):i==1?TEXT("B    加热器"):i==2?TEXT("C    舱门"):TEXT("合闸")):
        Valve?(i==0?TEXT("补气    +7"):i==1?TEXT("回泄    -4"):TEXT("解锁舱门")):
              i==0?TEXT("机械师    /    中继表"):i==1?TEXT("地质学家    /    余温"):TEXT("驾驶员    /    迫降");
    FString Caption=Break?TEXT("拉下手柄"):
        Board?(i==3?FString(Valid?TEXT("允许送电"):TEXT("检查负载")):
        FString::Printf(TEXT("%d A     %s"),PPCold::Demand(1<<i),Linked?TEXT("已接 • 拔出"):TEXT("接入"))):
        Valve?(i==0?TEXT("顺时针调节"):i==1?TEXT("逆时针调节"):Valid?TEXT("压差归零"):TEXT("联锁保护")):
              i==0?TEXT("遥控范围增加 25 米"):i==1?TEXT("户外热损耗降低 19%"):TEXT("断桅处锁定更快");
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
Txt(Pilot->LeavingBench?TEXT("收起工具…"):TEXT("收起工具"),BackX+17*K,Top+13*K,OverExit||Pilot->Focus==Keys?Amber:White,.94f);
