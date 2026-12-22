#include "CoreMinimal.h"
#include "ColdCinema.h"
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
#include <atomic>
namespace {
    std::atomic<bool> ReadyForFilm(false);
    std::atomic<int> Request(0);
    std::atomic<int> Reply(0);
    int LastFilmId=0;
}

extern "C" __attribute__((visibility("default"))) int PPFilmRequest(){
    ReadyForFilm.store(true);
    return Request.load();
}
extern "C" __attribute__((visibility("default"))) void PPFilmNotify(int Ticket,int Event){
    const int Active=Request.load();
    if(Ticket<=0||FMath::Abs(Active)!=Ticket||Event<1||Event>3)return;
    int Prior=Reply.load();
    do {
        if((Prior>>2)!=Ticket || (Prior&3)>1) return;
    } while(!Reply.compare_exchange_weak(Prior,(Ticket<<2)|Event));
}
namespace PPFilm {
    int Begin(){
        if(!ReadyForFilm.load())return 0;
        LastFilmId=LastFilmId%1000000+1;
        Reply.store(LastFilmId<<2);
        Request.store(LastFilmId);
        return LastFilmId;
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
