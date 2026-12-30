// SPDX-License-Identifier: MIT
#include "PrismPawn.h"
#include "PrismVerify.h"
#include "PrismLexicon.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Crc.h"
#include "Misc/CommandLine.h"
#include "HAL/IConsoleManager.h"

namespace PrismFiles {
const TCHAR* Prefs=TEXT("Perihelion.Prism");
bool Temporary(){
    if(PrismVerify::Active())return true;
#if WITH_EDITOR
    return FParse::Param(FCommandLine::Get(),TEXT("PrismCheck"))||FParse::Param(FCommandLine::Get(),TEXT("PrismPhoto"))||
        FParse::Param(FCommandLine::Get(),TEXT("PrismBook"))||FParse::Param(FCommandLine::Get(),TEXT("PrismTransport"))||
        FParse::Param(FCommandLine::Get(),TEXT("PrismServiceProof"))||FParse::Param(FCommandLine::Get(),TEXT("PrismMedia"))||FParse::Param(FCommandLine::Get(),TEXT("PrismRoute"));
#else
    return false;
#endif
}
FString Key(int32 n){
    return FString::Printf(TEXT("%s_%d"),Temporary()?TEXT("PrismVerificationOnly"):TEXT("PerihelionPrism012"),n);
}
bool Decode(const UPrismRecord* r,PP7::Journey& j){
    if(!r||(r->Schema!=701&&r->Schema!=702&&r->Schema!=703&&r->Schema!=704&&r->Schema!=705)||r->Bytes.Num()<64||r->Bytes.Num()>16384||r->Stamp.Len()>40||
        int32(FCrc::MemCrc32(r->Bytes.GetData(),r->Bytes.Num()))!=r->Checksum)return false;
    FMemoryReader stream(r->Bytes,true);
    auto f=[&](auto&... values){((stream<<values),...);};
    j.Console={};j.Planet={};
    j.Fields(f,r->Schema>=702,r->Schema>=703,r->Schema>=704,r->Schema>=705);
    if(stream.IsError()||stream.Tell()!=stream.TotalSize()||!j.Valid()||j.PhaseId==PP7::Atrium||r->Phase!=j.PhaseId)return false;
    if(r->Schema<703&&j.IsSurface())j.Optics.Migrate(j.S);
    if(r->Schema<703&&j.PhaseId==PP7::YardFilm){
        // 701 originally used two fixed site codes and a 12 s yard scene.
        // The later HD study stored a coordinate and 40 s of assembly.
        const float original=r->Schema==702?68.f:(j.Shore<2?12.f:40.f);
        const float now=PP7::ClipDuration[0]-22.f;
        j.Seconds=j.Seconds<original?j.Seconds*now/original:
            FMath::Min(j.Seconds-original+now,PP7::ClipDuration[0]);
    }
    if(r->Schema==701&&j.IsFlight()){
        // The old camera bank was cosmetic. Do not import it as roll energy.
        j.YawSpeed=j.PitchSpeed=j.Bank=j.Throttle=j.Distance=0;
        j.Rigid={};
    }
    if(j.PhaseId==PP7::LegacyIntercept){
        j.Change(PP7::FlareFilm);
        j.SpareA=j.SpareB=0;
    }
    return true;
}
UPrismRecord* Fetch(int32 n){
    if(n<0||n>4)return nullptr;
    FString key=Key(n);
    if(!Temporary()&&!UGameplayStatics::DoesSaveGameExist(key,0))
        key=FString::Printf(TEXT("PerihelionPrism011_%d"),n);
    if(!Temporary()&&!UGameplayStatics::DoesSaveGameExist(key,0))
        key=FString::Printf(TEXT("PerihelionPrism010_%d"),n);
    if(!Temporary()&&!UGameplayStatics::DoesSaveGameExist(key,0))
        key=FString::Printf(TEXT("PerihelionPrism009_%d"),n);
    if(!Temporary()&&!UGameplayStatics::DoesSaveGameExist(key,0))
        key=FString::Printf(TEXT("PerihelionPrism007_%d"),n);
    if(!UGameplayStatics::DoesSaveGameExist(key,0))return nullptr;
    return Cast<UPrismRecord>(UGameplayStatics::LoadGameFromSlot(key,0));
}
// Both the main voyage and the helmet archive consult the same preference.
bool& Captions(){
    static bool enabled=[](){
        bool value=false; // A fresh profile or one without the new key starts clean.
        if(GConfig&&!Temporary())GConfig->GetBool(Prefs,TEXT("FilmCaptions"),value,GGameUserSettingsIni);
        return value;
    }();
    return enabled;
}
}
bool PPText::MovieCaptions(){return PrismFiles::Captions();}
void PPText::SetMovieCaptions(bool enabled){
    if(PrismFiles::Captions()==enabled)return;
    PrismFiles::Captions()=enabled;
    if(!GConfig||PrismFiles::Temporary())return;
    GConfig->SetBool(PrismFiles::Prefs,TEXT("FilmCaptions"),enabled,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void APrismPawn::RefreshFiles(){
    if(PrismVerify::Active())return;
    for(int32 i=0;i<5;++i){
        PP7::Journey check;auto* r=PrismFiles::Fetch(i);
        Occupied[i]=PrismFiles::Decode(r,check)&&(i!=4||check.Planet.Active());
        if(Occupied[i]){
            const auto& s=check.S;
            FString title=check.IsSurface()?PP_FORMAT("第 %d 日  %s   ·   %d 人","Day %d  %s   ·   Crew %d",s.Day(),*EosText::At(s.Clock),s.AwakeCount()):FString(EosText::Chapter(check.PhaseId));
            if(check.Planet.Active()){
                const auto& net=check.Planet;
                if(net.Joined)title=PP_FORMAT("子午线   ·   第 %d 日   /   接入 %d 站","Meridian   ·   Day %d   /   %d online",net.Day+1,net.Audience());
                else title=net.InPort()?PP_WORD("初阳港   ·   第一公里","Morrow   /   First mile"):
                    net.Stage==M11::Transfer?PP_WORD("子午线   ·   越极飞行","Meridian   /   The hop"):PP_WORD("子午线   ·   冰原来电","Meridian   /   Hail");
            }
            Files[i]=title+TEXT("     /     ")+r->Stamp;
        }else Files[i]=r?PP_WORD("存档校验未通过","Save could not be verified"):PP_WORD("空记录","Empty");
    }
}
bool APrismPawn::StoreSlot(int32 n,bool quiet){
    if(PrismVerify::Active())return false;
    if(n<0||n>4||!Campaign()||!J.Valid()||J.S.Finish)return false;
    PP7::Journey snapshot=J;
    if(InFilm())snapshot.Seconds=FrameLive?MediaTime:ResumeAt;
    if(InPrism())snapshot.PhaseId=PP7::Field; // no pending prism action is paid twice
    auto* r=NewObject<UPrismRecord>();
    r->Schema=705; // 701 stays the UObject default for unversioned prior slots.
    r->Phase=snapshot.PhaseId;r->Clock=snapshot.S.Clock;r->Count=snapshot.S.AwakeCount();
    r->Stamp=FDateTime::Now().ToString(TEXT("%Y-%m-%d  %H:%M"));
    FMemoryWriter stream(r->Bytes,true);
    auto write=[&](auto&... values){((stream<<values),...);};
    snapshot.Fields(write,true,true,true,true);
    r->Checksum=int32(FCrc::MemCrc32(r->Bytes.GetData(),r->Bytes.Num()));
    PP7::Journey check;
    const bool ok=!stream.IsError()&&PrismFiles::Decode(r,check)&&UGameplayStatics::SaveGameToSlot(r,PrismFiles::Key(n),0);
    if((n==0||n==4)&&ok){Occupied[n]=true;LastSaveTime=Uptime;}
    if(!quiet||!ok)Tell(ok?PP_WORD("记录已写入","Record saved"):PP_WORD("未能写入记录","Save failed"),!ok);
    if(!quiet)RefreshFiles();
    UE_LOG(LogTemp,Display,TEXT("PRISM_SAVE slot=%d phase=%d tick=%d status=%d"),n,r->Phase,r->Clock,int32(ok));
    return ok;
}
bool APrismPawn::ReadSlot(int32 n){
    PP7::Journey copy;
    if(!PrismFiles::Decode(PrismFiles::Fetch(n),copy)){
        Tell(PP_WORD("记录不存在或内容不完整","Record missing or incomplete"),true);return false;
    }
    // A copied shore record can predate a new building. Never move a
    // clear pilot and never write to the imported slot when recovering it.
    bool moved=false;
    auto& shore=copy.Planet;
    if(shore.Driving()&&!shore.Rider){
        const auto& v=shore.Car;
        if(!M11::Geo::Clear(shore.Site,v.Frame,v.X,v.Y,v.Z)){
            moved=shore.Apply(M11::Recall)==M11::Ok;
        }
    }
    CloseReel();PageStack.Reset();Page=0;Previous=0;J=copy;Selected=-1;Follow=-1;Pace=0;SimRemainder=0;
    StageHint=0;Unit=J.S.Started?J.S.First:0;Tutorial=false;Choice=0;LastClock=-1;
    Go(copy.PhaseId,true);
    if(copy.PhaseId==PP7::Field){
        MoveTo(PP7::Berths,true);
        if(J.S.Command)Open(PrismUI::Crisis);
        else if(!J.S.Started)Open(PrismUI::Crew);
    }
    if(moved)Tell(PP_WORD("原泊位已被占用，载具移回码头。","Previous position occupied. Recalled to the dock."),false,3.6f);
    UE_LOG(LogTemp,Display,TEXT("PRISM_LOAD slot=%d phase=%d tick=%d"),n,copy.PhaseId,copy.S.Clock);
    return true;
}
void APrismPawn::Stamp(){
    if(!Campaign()||J.S.Finish)return;
    StoreSlot(J.Planet.Active()?4:0,true);
}
void APrismPawn::ApplyTabletScale(){
    if(!Handheld)return;
    // Scale only the 3D scene. Keep Canvas and the native movie surface at display size.
    constexpr float fraction[]={50.f,62.f,74.f,88.f};
    if(auto* rate=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        rate->Set(fraction[FMath::Clamp(Quality,0,3)],ECVF_SetByCode);
}
void APrismPawn::ReadSettings(){
    const auto* g=UGameUserSettings::GetGameUserSettings();
    const int32 preset=g?g->GetOverallScalabilityLevel():-1;
    if(preset>=0&&preset<=3)Quality=preset;
    if(Handheld)Quality=1;
    if(GConfig&&!PrismFiles::Temporary()){
        if(Handheld){
            GConfig->GetInt(PrismFiles::Prefs,TEXT("TabletQuality"),Quality,GGameUserSettingsIni);
            Quality=FMath::Clamp(Quality,0,3);
        }
        GConfig->GetInt(PrismFiles::Prefs,TEXT("Volume"),VolumeLevel,GGameUserSettingsIni);
        GConfig->GetInt(PrismFiles::Prefs,TEXT("Music"),MusicLevel,GGameUserSettingsIni);
        GConfig->GetBool(PrismFiles::Prefs,TEXT("Interruptions"),bPauseOnNotice,GGameUserSettingsIni);
        GConfig->GetBool(PrismFiles::Prefs,TEXT("FlightAssist"),TapAssist,GGameUserSettingsIni);
        GConfig->GetBool(PrismFiles::Prefs,TEXT("Briefing"),HelpOnStart,GGameUserSettingsIni);
        GConfig->GetInt(PrismFiles::Prefs,TEXT("Film"),MoviePlan,GGameUserSettingsIni);
        MoviePlan=FMath::Clamp(MoviePlan,0,2);
        GConfig->GetInt(PrismFiles::Prefs,TEXT("InterfaceTypeSize"),InkSize,GGameUserSettingsIni);
        InkSize=FMath::Clamp(InkSize,0,2);
        GConfig->GetInt(PrismFiles::Prefs,TEXT("Limit"),FrameLimit,GGameUserSettingsIni);
        VolumeLevel=FMath::Clamp(VolumeLevel,0,10);MusicLevel=FMath::Clamp(MusicLevel,0,10);
        if(FrameLimit!=0&&FrameLimit!=30&&FrameLimit!=60&&FrameLimit!=120)FrameLimit=60;
    }
    if(auto* settings=UGameUserSettings::GetGameUserSettings();settings&&!PrismFiles::Temporary()){
        if(Handheld)settings->SetOverallScalabilityLevel(Quality);
        settings->SetFrameRateLimit(float(FrameLimit));
        settings->ApplyNonResolutionSettings();
    }
    ApplyTabletScale();
}
void APrismPawn::SaveSettings(bool saveEngine){
    if(!GConfig||PrismFiles::Temporary())return;
    if(saveEngine){
        if(auto* settings=UGameUserSettings::GetGameUserSettings())settings->SaveSettings();
    }
    if(Handheld)GConfig->SetInt(PrismFiles::Prefs,TEXT("TabletQuality"),Quality,GGameUserSettingsIni);
    GConfig->SetInt(PrismFiles::Prefs,TEXT("Volume"),VolumeLevel,GGameUserSettingsIni);
    GConfig->SetInt(PrismFiles::Prefs,TEXT("Music"),MusicLevel,GGameUserSettingsIni);
    GConfig->SetInt(PrismFiles::Prefs,TEXT("Film"),MoviePlan,GGameUserSettingsIni);
    GConfig->SetInt(PrismFiles::Prefs,TEXT("InterfaceTypeSize"),InkSize,GGameUserSettingsIni);
    GConfig->SetInt(PrismFiles::Prefs,TEXT("Limit"),FrameLimit,GGameUserSettingsIni);
    GConfig->SetBool(PrismFiles::Prefs,TEXT("Interruptions"),bPauseOnNotice,GGameUserSettingsIni);
    GConfig->SetBool(PrismFiles::Prefs,TEXT("FlightAssist"),TapAssist,GGameUserSettingsIni);
    GConfig->SetBool(PrismFiles::Prefs,TEXT("Briefing"),HelpOnStart,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
