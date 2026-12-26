// Active game time is paused while this isolated diagnostic instrument runs.
        const bool Match=Pilot->Panel==Panel::Pulse;
        const float A=X-432*K,B=Y-246*K;
        auto Type=[&](float L,float T,const FString& Caption,FLinearColor Hue,float Size=1.f){
            Txt(Caption,A+K*L,B+K*T,Hue,Size,(838-L)*K);
        };
        auto Fill=[&](float L,float T,float Span,float Tall,FLinearColor Hue){DrawRect(Hue,A+L*K,B+T*K,Span*K,Tall*K);};
        auto Button=[&](int Id,float L,float T,float Span,float Tall,const TCHAR* Caption){
            bool Hover=Region(A+L*K,B+T*K,Span*K,Tall*K,Id);
            bool Selected=Hover||Pilot->Focus==Pilot->Buttons.Num()-1;
            Fill(L,T,Span,Tall,Selected?FLinearColor(.047f,.229f,.276f,.87f):FLinearColor(.023f,.061f,.089f,.94f));
            Fill(L,T+Tall-2,Span,2,Selected?Cyan:Line);
            Type(L+18,T+Tall*.5f-11,Caption,Selected?White:Muted);
        };
        DrawRect(FLinearColor(.001f,.006f,.014f,.54f),0,0,W,H);
        Fill(0,0,864,492,Ink);Fill(0,0,137,3,Cyan);
        Type(37,33,TEXT("07     /     LIFE SUPPORT"),Cyan,.87f);
        Type(37,71,Match?PP_WORD("双人稳压","Pressure sync"):PP_WORD("最后一组余热","Last heat reserve"),White,1.644f);
        Fill(37,122,786,1,Line);
        if(Match){
            int J=FMath::Clamp(Ship->MedicalPins,0,2);
            constexpr float Centers[]={.283f,.749f,.458f};
            float Now=Pilot->Beat();
            float Half=Pilot->Missed>=3?.172f:.116f;
            bool Aligned=FMath::Abs(Now-Centers[J])<=Half;
            Type(38,146,PP_WORD("同伴正在守住另一端。光标进入青色区间时，短按 F 或点接通。","Your partner holds the far end. Tap F or Connect when the cursor enters cyan."),Muted);
            Fill(52,205,752,86,FLinearColor(.011f,.032f,.049f,.89f));
            Fill(52+752*(Centers[J]-Half),206,1504*Half,84,FLinearColor(.048f,.375f,.388f,.72f));
            for(int i=0;i<=60;i++)Fill(52+752*i/60.f,208,1.f,(i%5==0?16:8),Line);
            for(int i=0;i<154;++i){
                float u=i/154.f;
                float Echo=(u-Now)*25;
                float Amp=FMath::Exp(-Echo*Echo*.18f)*FMath::Cos(5.28f*Echo)*22;
                Fill(52+u*752,256+Amp,3,3,Aligned?White:Cyan);
            }
            Fill(50+752*Now,195,4,105,Aligned?White:Amber);
            Type(41,313,PP_FORMAT("回路    %d    /    3","Circuit    %d    /    3",Ship->MedicalPins),Cyan);
            Type(241,313,Pilot->Feedback.IsEmpty()?PP_WORD("每次接通后目标位置都会变化","The target moves after each connection"):Pilot->Feedback,Muted,.91f);
            Button(102,38,393,581,61,PP_WORD("F     接通","F    Connect"));
        }else{
            Type(38,148,PP_WORD("第三座休眠舱已稳定。余热只够再开一组设备，接通后无法改接。","Pod three is stable. Power one more system. The choice is final."),Muted);
            Button(105,38,200,376,67,PP_WORD("1    苗床与供暖","1    Seed bed and heating"));
            Button(106,439,200,376,67,PP_WORD("2    远程信标","2    Long-range beacon"));
            Type(51,288,PP_WORD("启动第一批耐寒作物的育苗灯。","Light the first cold-tolerant seedlings."),White,.938f);
            Type(51,326,PP_WORD("舱外热量损失再降低 38%。","Cut heat loss outside by another 38%."),Cyan,.917f);
            Type(453,288,PP_WORD("重启野外信标，监听赤道回波。","Listen for echoes near the equator."),White,.938f);
            Type(453,326,PP_WORD("检修机有效距离增加至 160 米。","Extend rover range to 160 m."),Cyan,.917f);
        }
        Button(0,641,393,174,61,PP_WORD("返回","Back"));
