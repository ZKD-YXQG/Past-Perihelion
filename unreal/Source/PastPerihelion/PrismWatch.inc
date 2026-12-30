// SPDX-License-Identifier: MIT
// Run an entire watch in the editor. No test writes gameplay resources,
// story flags, the civil clock or the contents of a district.
if(QA&&FParse::Param(FCommandLine::Get(),TEXT("PrismWatch"))){
    const bool pair=FParse::Param(FCommandLine::Get(),TEXT("PrismPair"));
    const int route=pair?P::PassageSouth:P::Shelter;
    if(TickCount>23200){fail(TEXT("watch stalled"));return;}
    if(!Check){
        StartRun(true);Act(U::FastForward);Act(U::Boot);Act(U::Wake,pair?P::Pilot:P::Geologist);
        ++Check;return;
    }
    if(!pair&&(s.Lina||s.Auto||s.LinaEver)){fail(TEXT("unrequested companion"));return;}
    if(s.Finish){
        if(s.Finish!=route||s.AwakeCount()!=3||s.Stage!=2||s.LinaEver!=int(pair)||!J.Optics.ClosedBy){
            fail(TEXT("route failed"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("PRISM_COMPLETE ending=%d first=%d t=%d links=%d choice=%d auto=%d flights=%d trusts=%.1f"),
            route,s.First,s.Clock,s.Attuned,s.LinaEver,s.Auto,s.Returns,s.Trust);
        if(!ReadSlot(0)||s.Finish||s.Ending(route)!=P::Accepted){fail(TEXT("checkpoint lost"));return;}
        pass();return;
    }
    if(Page==U::Help){Act(U::Close);return;}
    if(Page==U::Editorial){Act(U::IntroNext);return;}
    if(Page==U::Talk){
        if(!pair||s.Auto){fail(TEXT("automation not voluntary"));return;}
        Act(U::Chat,1);Act(U::AutoPolicy);Act(U::Close);return;
    }
    if(Page==U::Crisis){
        int choice=s.Command==P::Wires||s.Command==P::Signal||s.Command==P::GreySky?1:0;
        Act(U::Decide,choice);if(s.Command)Act(U::Decide,1-choice);
        if(s.Command){fail(TEXT("decision locked"));return;}
        return;
    }
    if(Page==U::Router){
        for(int j=0;!Grid.Ready()&&j<9;++j)Act(U::TipNode);
        if(!Grid.Ready()){fail(TEXT("router hint"));return;}
        Act(U::Rebuild);
        if(!s.Has(Gate)){fail(TEXT("portal not connected"));return;}
        return;
    }
    if(InPrism())return;
    if(Page==U::Ending){Act(U::Close);return;}
    if(Page||!Surface()){fail(TEXT("unexpected story modal"));return;}
    if(s.Ending(route)==P::Accepted){
        Act(U::PickPage,U::Ending);Act(U::Destination,route);Act(U::CommitEnding);
        if(s.Finish!=route){fail(TEXT("ending disabled"));return;}
        return;
    }
    if(s.Clock==LastCheck){if(!Pace)Act(U::Speed,8);return;}
    for(int g=0;g<P::Buses;++g)if(s.LinkReady(g)==P::Accepted){
        Act(U::PickPage,U::Machine);Act(U::InspectGate,g);return;
    }
    if(s.AwakeCount()<3&&s.Charge>35&&s.Meals>5&&s.Water>4){
        for(int h=0;h<3;++h)if(s.AllowWake(h)==P::Accepted){
            Act(U::PickPage,U::Crew);Act(U::PickUnit,h);Act(U::Wake,h);return;
        }
    }
    if(pair&&!s.Lina&&s.On(P::Thermion)&&s.Consent()==P::Accepted){
        Act(U::PickPage,U::Machine);Act(U::Offer);Act(U::AssignLina);
        if(!s.Lina){fail(TEXT("authorised wake refused"));return;}
        return;
    }
    if(s.A[P::Pilot].Awake&&s.Clock>=s.NextFlight&&s.Charge>46&&s.Returns<10&&s.A[P::Pilot].Duty==P::Idle){
        auto probe=s;
        int site=s.Meals<12?P::Stores:P::Causeway;
        if(probe.Fly(site)==P::Accepted){Act(U::SelectSite,site);Act(U::Drone);}
    }
    const int heat=s.Flow().Storm>.32f&&s.Charge>32?2:s.Charge<33?0:1;
    if(heat!=s.Heater)Act(U::Heat,heat);
    if(s.Scheme!=P::Reserve&&s.Hour()>10&&s.Clock>=s.NextPolicy){
        Act(U::PickPage,U::Bill);Act(U::PickVote,P::Reserve);Act(U::ConfirmVote);
        if(Page==U::Bill)Act(U::Close);
    }
    // Use the same camera gate as the field UI. If a robot completes
    // the generator, a separate human visit still has to close its breaker.
    bool problem=false;
    if(RelayPending()&&P::CanScout(s,s.First,P::Switchyard)==P::Accepted){
        Act(U::SelectSite,P::Switchyard);Act(U::PickUnit,s.First);Act(U::ScanSector);
        if(s.A[s.First].Duty!=P::Recon){fail(TEXT("breaker visit rejected"));return;}
    }
    P::ReferenceOrders(s,pair,[&](int who,int site,int kind){
        const bool survey=!Located(site)&&site!=P::Switchyard;
        if(site==P::Switchyard&&RelayPending())return false;
        if(survey){
            if(P::CanScout(s,who,site)!=P::Accepted)return false;
            for(const auto& a:s.A)if(a.Duty==P::Recon&&a.Target==site)return false;
        }
        Act(U::SelectSite,site);Act(U::PickUnit,who);
        if(survey){Act(U::ScanSector);kind=P::Recon;}else Act(U::Work,kind);
        if(s.A[who].Target!=site||s.A[who].Duty!=kind)problem=true;
        return true;
    });
    if(problem){fail(TEXT("order not delivered"));return;}
    if(s.Clock%(P::Hours*12)==0){
        UE_LOG(LogTemp,Display,TEXT("PRISM_WATCH t=%d kWh=%.1f C=%.1f metal=%.1f crew=%d threads=%d links=%d"),
            s.Clock,s.Charge,s.Temp,s.Metal,s.AwakeCount(),s.Threads(),s.Attuned);
    }
    LastCheck=s.Clock;Act(U::Speed,8);++Check;return;
}
