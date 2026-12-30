// SPDX-License-Identifier: MIT
// A valid 0.1.0 archive in a disposable profile. Never consult the player's files.
if(FParse::Param(FCommandLine::Get(),TEXT("MeridianBranches"))){
    auto action=[&](int op,int arg=0){
        for(auto b:Buttons){
            if(b.Op==op&&b.Arg==arg){
                WasHeld=false;HoldTime=0;
                Hold(op,arg,b.Aux,b.Hold,.84f+b.Hold);
                return;
            }
        }
        fail(TEXT("continuation not offered"));
    };
    auto prior=[](int version,int lead,bool lina){
        P::Journey old;old.BeginVoyage(412755);old.Change(P::SelfCheck);old.Change(P::Field);
        old.S.Started=1;old.S.First=lead;old.S.Stage=2;old.S.Clock=83*P::Hours;
        for(int i=0;i<P::Sites;++i){old.S.D[i]={};old.S.D[i].Tier=1;}
        old.S.D[P::Switchyard].Tier=2;
        for(auto& unit:old.S.A){unit={};unit.Awake=1;}
        old.S.Attuned=63;old.S.Seen=(1<<P::Crises)-1;old.S.Returns=1;
        old.S.Charge=146;old.S.Water=24;old.S.Meals=21;old.S.Metal=40;
        old.S.Scheme=P::Reserve;old.S.Temp=10;old.S.Trust=74;
        if(lina)old.S.SetCompanion(true);
        old.Optics.Migrate(old.S);
        if(!old.Valid()||old.S.Ending(P::Shelter)!=P::Accepted||old.S.Ending(P::PassageSouth)!=P::Accepted)return false;
        auto* r=NewObject<UPrismRecord>();
        r->Schema=version;r->Phase=P::Field;
        FMemoryWriter stream(r->Bytes,true);
        auto store=[&](auto&... values){((stream<<values),...);};
        old.Fields(store,version>=702,version>=703,version>=704);
        r->Checksum=int32(FCrc::MemCrc32(r->Bytes.GetData(),r->Bytes.Num()));
        return UGameplayStatics::SaveGameToSlot(r,TEXT("PrismVerificationOnly_2"),0);
    };
    if(TickCount==11){
        if(!prior(704,P::Geologist,true)||!ReadSlot(2)||!s.Lina||s.First!=P::Geologist){fail(TEXT("704 field record"));return;}
        for(int schema=701;schema<=703;++schema)if(!prior(schema,P::Geologist,true)||!ReadSlot(2)||!J.Valid()){
            fail(TEXT("early archive"));return;
        }
        if(!prior(704,P::Geologist,true)||!ReadSlot(2)){fail(TEXT("704 restore"));return;}
        Open(U::Ending);Act(U::Destination,P::Shelter);Act(U::CommitEnding);Act(U::EndShot);
    }
    if(TickCount==28)still(TEXT("01-Shelter"));
    if(TickCount==32){
        action(U::NextMeridian);
        if(J.Planet.Stage!=M11::Hail||J.Planet.Origin||!J.Planet.Lina||J.Planet.First!=P::Geologist){fail(TEXT("shelter origin"));return;}
    }
    if(TickCount==52)still(TEXT("02-North"));
    if(TickCount==56){
        if(!ReadSlot(0)||s.Finish||s.First!=P::Geologist){fail(TEXT("ice slot overwritten"));return;}
        if(s.Lina)s.SetCompanion(false);
        Open(U::Ending);Act(U::Destination,P::PassageSouth);Act(U::CommitEnding);Act(U::EndShot);
    }
    if(TickCount==84)still(TEXT("03-South"));
    if(TickCount==87){
        action(U::NextMeridian);
        if(Page!=U::Fresh||J.Planet.Active()){fail(TEXT("overwrite gate"));return;}
    }
    if(TickCount==105)still(TEXT("04-Confirm"));
    if(TickCount==108){action(U::Close);if(Page!=U::EndConfirm){fail(TEXT("cancel overwritten"));return;}}
    if(TickCount==120)action(U::NextMeridian);
    if(TickCount==138){
        action(U::AcceptFresh);
        if(J.Planet.Stage!=M11::Hail||!J.Planet.Origin||J.Planet.Lina||J.Planet.First!=P::Geologist){fail(TEXT("south origin"));return;}
        if(J.Shore!=2+412755){fail(TEXT("landing site changed"));return;}
    }
    if(TickCount==157)still(TEXT("05-Trek"));
    if(TickCount==159){
        if(!ReadSlot(2)||s.Finish||!s.Lina||!ReadSlot(4)||J.Planet.Origin!=1||J.Planet.Lina){fail(TEXT("cross-branch save"));return;}
        Act(U::AcceptRetire);
    }
    if(TickCount==183)still(TEXT("06-Both"));
    if(TickCount==186)action(U::QuickMeridian,1);
    if(TickCount==209)action(U::AcceptFresh);
    if(TickCount==223){
        if(J.Planet.Origin||J.Planet.Stage!=M11::Hail||!ReadSlot(0)||s.Finish||!ReadSlot(2)||!s.Lina){fail(TEXT("restart isolation"));return;}
        UE_LOG(LogTemp,Display,TEXT("MERIDIAN_ARCHIVES_OK 701 702 703 704 705 both campaigns, both witnesses"));
        pass();
    }
    return;
}
