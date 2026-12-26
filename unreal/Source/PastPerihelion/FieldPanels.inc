// Each action is available to a mouse, digital keys, and touch. All geometry
// follows the same safe-area scale as the visor.
{
    const auto Page=Pilot->Panel;
    const auto& T=Ship->Trail;
    const bool Chart=Page==Panel::Chart;
    const bool Coolant=Page==Panel::Coolant;
    const bool Tune=Page==Panel::Tuner;
    const bool Cell=Page==Panel::Grid;
    const float Half=Chart?531.f:389.f;
    const float A=X-Half*K,B=Y-305*K;
    auto Rect=[&](float U,float V,float Width,float Length,FLinearColor Color){DrawRect(Color,A+U*K,B+V*K,Width*K,Length*K);};
    auto Stroke=[&](float U,float V,float U2,float V2,FLinearColor Color,float Thick=1){
        DrawLine(A+U*K,B+V*K,A+U2*K,B+V2*K,Color,Thick*Hair);
    };
    auto Label=[&](float U,float V,const FString& Text,FLinearColor Color,float Ratio=1.f){Txt(Text,A+U*K,B+V*K,Color,Ratio,(Chart&&U>650?1037-U:Half*2-U-14)*K);};
    auto Button=[&](int Number,float U,float V,float Width,float Height,const FString& Text,bool Live=false){
        bool Over=Region(A+U*K,B+V*K,Width*K,Height*K,Number);
        bool Mark=Over||Pilot->Focus==Pilot->Buttons.Num()-1;
        Rect(U,V,Width,Height,Mark?FLinearColor(.054f,.245f,.30f,.85f):Live?FLinearColor(.052f,.129f,.166f,.80f):FLinearColor(.018f,.052f,.078f,.81f));
        Stroke(U,V+Height,U+Width,V+Height,Mark?Cyan:Line);
        if(Mark||Live)Rect(U,V,2,Height,Mark?Cyan:Amber);
        Txt(Text,A+(U+14)*K,B+(V+Height*.5f-11)*K,Mark?White:Live?Amber:Muted,.97f,(Width-19)*K);
    };
    DrawRect(FLinearColor(.001f,.006f,.014f,.56f),0,0,W,H);
    Rect(0,0,Half*2,610,FLinearColor(.004f,.013f,.026f,.947f));
    Rect(0,0,102,2,Cyan);
    const TCHAR* Heading=Coolant?PP_WORD("冷却液旁路","Coolant bypass"):Chart?PP_WORD("冰原测绘仪","Ice survey"):Tune?PP_WORD("校准接收阵列","Tune array"):Cell?PP_WORD("隔离主电芯","Isolate main cell"):PP_WORD("选择应急供电回路","Reserve circuit");
    Label(32,27,Heading,White,1.54f);
    Label(Half*2-211,34,Coolant?TEXT("HEAT   /   LOOP   05"):Chart?TEXT("EVA    /    MAP    04"):Tune?TEXT("RF    /    RELAY    02"):Cell?TEXT("DC    /    BUS    62"):TEXT("LIFE    /    UNIT    04"),Cyan,.84f);
    Stroke(32,78,Half*2-32,78,Line);
    if(Chart){
        const float Gain=.00942f;
        // +X east, +Y south. The window follows the wearer outside the crash basin.
        const FVector Local=Pilot->ViewPosition()-Ship->GetActorLocation();
        float OX=329,OY=386;
        OX-=FMath::Clamp(float(Local.X)*Gain+OX-FMath::Clamp(float(Local.X)*Gain+OX,68.f,591.f),-310.f,310.f);
        OY-=FMath::Clamp(float(Local.Y)*Gain+OY-FMath::Clamp(float(Local.Y)*Gain+OY,121.f,544.f),-310.f,310.f);
        auto MP=[&](FVector V){return FVector2D(OX+V.X*Gain,OY+V.Y*Gain);};
        auto OnMap=[](const FVector2D& V){return V.X>=40&&V.X<612&&V.Y>99&&V.Y<563;};
        Rect(31,94,600,485,FLinearColor(.006f,.033f,.048f,.97f));
        for(int y=0;y<=10;++y)Stroke(31,101+y*47,631,101+y*47,Line,.49f);
        for(int x=-6;x<=6;++x)Stroke(330+x*47,94,330+x*47,579,Line,.49f);
        // Cache contour segments in world space; samples come from the actual collision surface.
        static TArray<FVector4> Topo;
        if(Topo.IsEmpty()){
            constexpr int N=121;
            static float Elevation[N*N];
            for(int j=0;j<N;j++)for(int i=0;i<N;i++)
                Elevation[j*N+i]=APPShip::Height((i-60)*640.,(j-60)*640.);
            for(int j=0;j<N-1;j++)for(int i=0;i<N-1;i++){
                int a=j*N+i;
                float Hs[]={Elevation[a],Elevation[a+1],Elevation[a+1+N],Elevation[a+N]};
                FVector2D Corner[]={{0,0},{1,0},{1,1},{0,1}};
                for(int h=-1000;h<2800;h+=205){
                    FVector2D Last=FVector2D::ZeroVector;
                    bool Have=false;
                    for(int k=0;k<4;k++){
                        int n=(k+1)%4;if((Hs[k]<h)==(Hs[n]<h))continue;
                        FVector2D U=640.*(FVector2D(i-60,j-60)+Corner[k]+(Corner[n]-Corner[k])*((h-Hs[k])/(Hs[n]-Hs[k])));
                        if(Have)Topo.Emplace(Last.X,Last.Y,U.X,U.Y);
                        Last=U;Have=!Have;
                    }
                }
            }
        }
        for(auto& S:Topo){
            auto P=MP({S.X,S.Y,0}),Q=MP({S.Z,S.W,0});
            if(OnMap(P)&&OnMap(Q))Stroke(P.X,P.Y,Q.X,Q.Y,FLinearColor(.11f,.35f,.39f,.49f),.82f);
        }
        auto Segment=[&](FVector P,FVector Q,FLinearColor Color,float Weight){
            auto U=MP(P),V=MP(Q);
            if(OnMap(U)&&OnMap(V))Stroke(U.X,U.Y,V.X,V.Y,Color,Weight);
        };
        for(int j=-11;j<=11;j++){
            double u=j*1830;
            Segment({u,1750,0},{u,6380,0},FLinearColor(.18f,.34f,.39f),12);
        }
        Segment({-22300,4300,0},{23500,4300,0},Muted,2);
        const auto Vessel=MP({-3790,8400,0});
        if(OnMap(Vessel))Label(Vessel.X,Vessel.Y,PP_WORD("星舰    07","Ark   07"),Muted,.83f);
        const int Active=Ship->Landmark();
        for(int i=-1;i<PPField::Count;i++){
            const bool Journal=i>=PPField::LogA && i<PPField::Kit;
            if(i>=PPField::WestPump&&!Journal&&i!=Active)continue;
            const bool Done=Journal&&(T.Records&(1<<(i-PPField::LogA)));
            auto U=MP(i<0?FVector(1215,-1680,0):Ship->Station(i));
            if(!OnMap(U))continue;
            auto C=i==Active?Amber:Journal?Cyan:Muted;
            float D=i==Active?5:3;
            Rect(U.X-D,U.Y-D,2*D,2*D,Done?Muted:C);
            if(i==Active)Ring(A+U.X*K,B+U.Y*K,12*K,1,Amber);
            const TCHAR* Sites[]={PP_WORD("中继","Relay"),PP_WORD("记录器","Recorder"),PP_WORD("电芯","Cell"),PP_WORD("逃生舱","Pod"),PP_WORD("14 号箱","Crate 14"),PP_WORD("断桅","Mast")};
            const FString Name=Journal?FString::Printf(TEXT("%c"),TCHAR('A'+i-PPField::LogA)):i<0?FString(PP_WORD("破口","Breach")):i<6?FString(Sites[i]):i==PPField::Salvage?FString(PP_WORD("07 断廊","Tube 07")):i==PPField::Kit?FString(PP_WORD("后备箱","Spare kit")):i==PPField::Feed?FString(PP_WORD("上游阀","Inlet")):i==PPField::Valve?FString(PP_WORD("下游阀","Outlet")):i>=PPField::DriveHead?FString(PP_WORD("取芯","Core")):FString(PP_WORD("协作","Assist"));
            if(U.X<570)Label(U.X+8,U.Y-9,Name,Done?Muted:C,.77f);
        }
        if(Ship->Partner && Ship->Mission>=7){
            const auto Mate=MP(Ship->Partner->Anchor());
            if(OnMap(Mate)){Ring(A+Mate.X*K,B+Mate.Y*K,6*K,1,Cyan);if(Mate.X<557)Label(Mate.X+7,Mate.Y+7,PP_WORD("同伴","Crew"),Cyan,.77f);}
        }
        FVector2D P=MP(Local);
        auto Tgt=MP(Local+(Pilot->Rover&&!Pilot->bDrone?Pilot->Rover->GetActorForwardVector():Pilot->GetControlRotation().Vector())*1300);
        Stroke(P.X,P.Y,Tgt.X,Tgt.Y,White,2.6f);
        Ring(A+P.X*K,B+P.Y*K,7*K,1,White);
        Rect(P.X-2,P.Y-2,4,4,White);
        Label(44,111,TEXT("N"),Cyan,.94f);Stroke(49,133,49,158,Cyan,1.7f);
        Stroke(45,139,49,133,Cyan);Stroke(53,139,49,133,Cyan);
        Stroke(46,561,46+5000*Gain,561,White,2);Label(104,550,TEXT("50 m"),White,.8f);
        FString Task,Detail;FVector Goal;
        Pilot->Guide(Task,Goal,Detail);
        Label(663,102,PP_WORD("当前任务","OBJECTIVE"),Cyan,.81f);
        Label(663,131,Task,White,1.13f);
        Label(663,167,Detail,Muted,.91f);
        if(!Ship->bOutside)Goal=Ship->Deck(Goal);
        Label(663,206,PP_FORMAT("距离   %.0f m    /    储热   %.0f%%","%.0f m    /    Heat   %.0f%%",FVector::Dist2D(Goal,Local)*.01,T.Heat),Amber);
        if(T.Shunt==2)Label(663,250,PP_FORMAT("中继增程   /   遥控范围 %.0f 米","Relay   /   Range %.0f m",Pilot->Reach()*.01),Muted,.87f);
        else Label(663,250,T.Shunt==1?PP_WORD("保温层供能   /   热损耗减半","Suit heating   /   Half heat loss"):PP_WORD("白色为当前位置，橙色为目标","White marks you, orange your goal"),Muted,.87f);
        Stroke(663,289,1028,289,Line);
        Label(663,308,PP_FORMAT("存储匣   /   %d  已修复，共 4 份","Logs   /   %d of 4 recovered",T.Count()),Cyan,.86f);
        for(int j=0;j<4;j++){
            if(T.Records&(1<<j))Button(71+j,663+93*j,344,81,41,FString::Printf(TEXT("  %c"),TCHAR('A'+j)),Pilot->SelectedLog==j);
            else Label(688+93*j,354,FString::Printf(TEXT("%c  -"),TCHAR('A'+j)),Muted,.84f);
        }
        const int Record=Pilot->SelectedLog;
        FString Content=Pilot->RecordLine((Record==5&&Ship->bSurveyed)||(Record==4&&T.History)||(Record>=0&&Record<4&&(T.Records&(1<<Record)))?Record:INDEX_NONE);
        FString L,R;Content.Split(TEXT("\n"),&L,&R);
        Label(663,410,L,White,.89f);Label(663,442,R,White,.89f);
        if(Ship->bSurveyed)Button(69,663,473,174,42,PP_WORD("坠毁航迹","Flight path"),Record==5);
        else Label(663,481,PP_WORD("在救生舱残段内恢复储热","Warm up in the broken escape pod"),Muted,.84f);
        if(T.History)Button(89,847,473,180,42,PP_WORD("船员手记","Crew notes"),Record==4);
        Button(0,663,529,364,49,PP_WORD("关闭地图    /    M","Close map    /    M"));
        return;
    }

    if(Coolant){
        Label(32,103,PP_WORD("旋转接头，让冷却液从左侧泵组流到右侧换热器。青色管道中已有液体。","Rotate the joints to link the pump to the exchanger. Cyan pipes carry coolant."),Muted,.94f);
        int Flow=T.Flow();
        Label(37,260,PP_WORD("泵组","Pump"),Cyan);
        Label(660,260,PP_WORD("换热器","Exchanger"),T.Cooled()?Cyan:Muted);
        Stroke(94,277,177,277,Cyan,5);Stroke(601,277,650,277,T.Cooled()?Cyan:Line,5);
        for(int i=0;i<12;i++){
            float U=230+(i%4)*106,V=183+(i/4)*94;
            bool Over=Region(A+(U-49)*K,B+(V-43)*K,98*K,86*K,75+i);
            bool Mark=Over||Pilot->Focus==i;
            Rect(U-49,V-43,98,86,Mark?FLinearColor(.071f,.195f,.233f):FLinearColor(.017f,.046f,.073f));
            FLinearColor C=(Flow&(1<<i))?Cyan:Muted;
            if(Mark){Rect(U-49,V-43,20,2,Amber);Rect(U-49,V-43,2,20,Amber);}
            int Mask=T.Fitting(i);
            for(int j=0;j<4;++j)if(Mask&(1<<j)){
                float DX=j==1?53:j==3?-53:0,DY=j==0?-47:j==2?47:0;
                Stroke(U,V,U+DX,V+DY,C,5);
                Stroke(U+DX*.68f-DY*.13f,V+DY*.68f-DX*.12f,U+DX*.68f+DY*.13f,V+DY*.68f+DX*.12f,C,3);
            }
            Ring(A+U*K,B+V*K,11*K,1,Mark?Amber:C);
        }
        Button(87,32,468,436,48,T.Cooled()?PP_WORD("回路闭合   /   开泵","Start pump"):PP_WORD("试压","Pressure test"),T.Cooled());
        Button(88,481,468,113,48,PP_WORD("复位","Reset"));
        Button(0,606,468,138,48,PP_WORD("离开","Leave"));
        Label(33,548,Pilot->Feedback.IsEmpty()?PP_WORD("点击旋转     方向键移动     ENTER  确认     ESC  离开","Click to rotate    Arrows to move    ENTER to confirm    ESC to exit"):Pilot->Feedback,Pilot->Feedback.IsEmpty()?Muted:Amber,.9f);
        return;
    }
    if(Tune){
        Label(32,103,PP_WORD("转动一列，右侧相邻的旋钮也会前进一格。让三束信号同时对齐。","Align all three beams. Each dial also turns its right neighbor one step."),Muted,.97f);
        for(int i=0;i<3;i++){
            const float U=151+i*238;
            const int D=T.Phase[i],Goal=FTraverse::Goal()[i];
            const FLinearColor Lock=D==Goal?Cyan:Amber;
            Ring(A+U*K,B+258*K,75*K,1,Line);
            Ring(A+U*K,B+258*K,67*K,.98f,Line);
            for(int n=0;n<32;n++){
                const double Angle=n*.19634954085;
                const float C=FMath::Cos(Angle),S=FMath::Sin(Angle);
                float Length=n%8?80:86;
                Stroke(U+75*S,258-75*C,U+Length*S,258-Length*C,n%8?Line:White,1.3f);
                if(n==D*8)Stroke(U+20*S,258-20*C,U+61*S,258-61*C,Lock,3.1f);
                if(n==Goal*8){
                    Ring(A+(U+62*S)*K,B+(258-62*C)*K,6*K,1,Cyan);
                    Ring(A+(U+62*S)*K,B+(258-62*C)*K,3*K,1,Cyan);
                }
            }
            Label(U-6,244,FString::Printf(TEXT("%d"),D+1),White,1.26f);
            Label(U-62,356,PP_FORMAT("目标  %d     %s","Target  %d     %s",Goal+1,D==Goal?PP_WORD("锁定","Locked"):PP_WORD("偏移","Offset")),Lock,.95f);
            Button(50+i,U-99,401,198,48,PP_FORMAT("  %d     旋转 90°"," %d     Turn 90°",i+1));
        }
        Button(53,32,468,436,48,PP_WORD("接收定位脉冲","Locate beacon"),T.Phase==FTraverse::Goal());
        Button(54,481,468,113,48,PP_WORD("重置","Reset"));
        Button(0,606,468,138,48,PP_WORD("离开","Leave"));
    }else if(Cell){
        Label(32,103,PP_WORD("切换电池组，让两个母排分别达到 6 格。过载会触发断路保护。","Bring each bus to six units. An overload trips the breaker."),Muted,.97f);
        const auto Pair=T.Total();
        for(int i=0;i<2;i++){
            int Level=i?Pair.Y:Pair.X;
            Label(38,172+62*i,i?PP_WORD("B    隔离","B   Isolate"):PP_WORD("A    预热","A   Warm up"),White,.99f);
            for(int j=0;j<10;j++){
                Rect(164+j*46,171+i*62,39,24,Level>j?(j<6?Cyan:Amber):Line);
                if(j==5)Stroke(164+j*46+42,166+i*62,164+j*46+42,202+i*62,White,1.5);
            }
            Label(650,168+62*i,FString::Printf(TEXT("%02d / 06"),Level),Level==6?Cyan:Amber,1.07f);
        }
        for(int i=0;i<5;i++){
            FIntPoint Load=FTraverse::Load(i);bool On=(T.Grid&(1<<i))!=0;
            const float U=32+i*145;
            Rect(U,309,132,64,FLinearColor(.026f,.076f,.092f,.63f));
            Label(U+13,327,FString::Printf(TEXT("A %d    B %d"),Load.X,Load.Y),On?White:Muted);
            Button(55+i,U,375,132,55,FString::Printf(TEXT("%d    %s"),i+1,On?PP_WORD("接通","On"):PP_WORD("断开","Off")),On);
        }
        Button(60,32,468,549,48,PP_WORD("锁定两路母排，释放电芯","Lock buses and release cell"),Pair==FIntPoint(6,6));
        Button(0,594,468,150,48,PP_WORD("离开","Leave"));
    }else{
        Label(32,103,PP_WORD("救生舱还有一个能用的插口。电芯预热后，只能长期给一组设备供电。","The pod has one socket. After preheating, it can power one system."),Muted,.97f);
        for(int i=0;i<2;i++){
            float V=159+146*i;
            Button(61+i,32,V,711,58,i?PP_WORD("2     接入设备增程器","2     Boost remote range"):PP_WORD("1     接入航天服保温层","1     Heat the suit"));
            Label(49,V+72,i?PP_WORD("检修机遥控距离从 68 米提高到 116 米，无人机和检修机提速。","Rover range rises from 68 to 116 m. Both vehicles move faster."):PP_WORD("舱外热量消耗减半，适合徒步寻找散落的存储匣。","Halve heat loss outside. Useful for tracking down logs on foot."),White,.91f);
            Stroke(32,V+119,743,V+119,Line);
        }
        Button(0,32,468,711,48,PP_WORD("暂不决定","Decide later"));
    }
    Label(33,548,Pilot->Feedback.IsEmpty()?PP_WORD("数字键操作     ↑  ↓  选择     ENTER  确认     ESC  返回","Number keys    Up/Down  Select     ENTER  Confirm    ESC  Back"):Pilot->Feedback,Pilot->Feedback.IsEmpty()?Muted:Amber,.9f);
    return;
}
