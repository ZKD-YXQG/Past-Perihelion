#include "CoreMinimal.h"
#include "ColdCinema.h"
#include "PPText.h"
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
#include <atomic>
namespace {
    std::atomic<bool> ReadyForFilm(false);
    // Playback handles always start at Generation. The three small negative
    // states belong to the UI cover, irrespective of the paused handle sign.
    constexpr int Startup=-1,TransferChinese=-2,TransferEnglish=-3;
    constexpr int StartWithCaptions=1<<14,Generation=StartWithCaptions<<1;
    constexpr int MaxGeneration=15000;
    static_assert((MaxGeneration+1)*Generation-1<=INT32_MAX/4);
    std::atomic<int> Request(Startup);
    int FramesToPresent=3; // game thread, just like Begin and Close
    std::atomic<int> Reply(0);
    int LastFilmId=0;
    std::atomic<int> PlaybackMs(0);
    // N-API can run on a non-game thread. Bind a change to this ticket and
    // drain it on UE's thread; stale callbacks cannot edit the next reel.
    std::atomic<int> CaptionChange(0);
    void ApplyCaptions(int ticket){
        int value=CaptionChange.load();
        if((value>>2)==ticket&&(value&3)&&CaptionChange.compare_exchange_strong(value,ticket<<2))
            PPText::SetMovieCaptions((value&3)==2);
    }
}

extern "C" __attribute__((visibility("default"))) int PPFilmRequest(){
    ReadyForFilm.store(true);
    return Request.load();
}
extern "C" __attribute__((visibility("default"))) void PPFilmNotify(int Ticket,int Event){
    const int Active=Request.load();
    if(Ticket<=0||FMath::Abs(Active)!=Ticket)return;
    if(Event>=10000&&Event<=370000){PlaybackMs.store(Event-10000);return;}
    if(Event==4||Event==5){
        int prior=CaptionChange.load();
        while((prior>>2)==Ticket&&!CaptionChange.compare_exchange_weak(prior,(Ticket<<2)|(Event-3))){}
        return;
    }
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
        // Bits 4..13 are the existing decisecond seek field. Bit 14 carries
        // the initial preference. ArkUI keeps the handle stable when toggled.
        const int offset=Clip?FMath::Clamp(FMath::RoundToInt(StartAt*10.f),0,1023):0;
        LastFilmId=(LastFilmId/Generation%MaxGeneration+1)*Generation+
            (PPText::MovieCaptions()?StartWithCaptions:0)+offset*16+Clip*2+(PPText::English()?1:0);
        CaptionChange.store(LastFilmId<<2);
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
        ApplyCaptions(Ticket);
        const int Value=Reply.load();
        return Value>>2==Ticket?Value&3:0;
    }
    void Close(int Ticket){
        if(Ticket>=Generation && FMath::Abs(Request.load())==Ticket){
            ApplyCaptions(Ticket);
            FramesToPresent=3;
            Request.store((Ticket&1)?TransferEnglish:TransferChinese);
        }
    }
    void GameFrame(){
        if(!FramesToPresent)return;
        const int state=Request.load();
        if(state!=Startup&&state!=TransferChinese&&state!=TransferEnglish)return;
        // Wait for two completed HUD frames and a third submission. Counting
        // here includes time spent loading the world or compiling pipelines,
        // unlike an ArkUI timeout that can elapse during a cold GPU stall.
        if(!--FramesToPresent)Request.store(0);
    }
}
#endif
