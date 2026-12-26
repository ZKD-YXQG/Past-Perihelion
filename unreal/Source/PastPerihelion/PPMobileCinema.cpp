#include "CoreMinimal.h"
#include "ColdCinema.h"
#include "PPText.h"
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
#include <atomic>
namespace {
    std::atomic<bool> ReadyForFilm(false);
    std::atomic<int> Request(0);
    std::atomic<int> Reply(0);
    int LastFilmId=0;
    std::atomic<int> PlaybackMs(0);
}

extern "C" __attribute__((visibility("default"))) int PPFilmRequest(){
    ReadyForFilm.store(true);
    return Request.load();
}
extern "C" __attribute__((visibility("default"))) void PPFilmNotify(int Ticket,int Event){
    const int Active=Request.load();
    if(Ticket<=0||FMath::Abs(Active)!=Ticket)return;
    if(Event>=10000&&Event<=370000){PlaybackMs.store(Event-10000);return;}
    if(Event<1||Event>3)return;
    int Prior=Reply.load();
    do {
        if((Prior>>2)!=Ticket || (Prior&3)>1) return;
    } while(!Reply.compare_exchange_weak(Prior,(Ticket<<2)|Event));
}
namespace PPFilm {
    int Begin(int Clip,float StartAt){
        if(!ReadyForFilm.load())return 0;
        // Low four bits select clip 0 (helmet) or 1-6 (Prism) and language.
        // Higher bits isolate a new request from an earlier player's callback.
        if(Clip<0||Clip>6)return 0;
        // A 10-bit start position in deciseconds covers every Prism
        // segment. The remaining generation counter stays within signed
        // int32 when Reply uses two additional state bits.
        const int offset=Clip?FMath::Clamp(FMath::RoundToInt(StartAt*10.f),0,1023):0;
        LastFilmId=(LastFilmId/16384%30000+1)*16384+offset*16+Clip*2+(PPText::English()?1:0);
        PlaybackMs.store(offset*100);
        Reply.store(LastFilmId<<2);
        Request.store(LastFilmId);
        return LastFilmId;
    }
    float Time(int Ticket){
        return Ticket&&FMath::Abs(Request.load())==Ticket?.001f*PlaybackMs.load():0.f;
    }
    void Hold(int Ticket,bool Paused){
        if(Ticket && FMath::Abs(Request.load())==Ticket)Request.store(Paused?-Ticket:Ticket);
    }
    int Event(int Ticket){
        const int Value=Reply.load();
        return Value>>2==Ticket?Value&3:0;
    }
    void Close(int Ticket){if(Ticket && FMath::Abs(Request.load())==Ticket)Request.store(0);}
}
#endif
