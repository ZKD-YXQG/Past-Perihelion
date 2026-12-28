#pragma once
#if defined(PLATFORM_OHOS) && PLATFORM_OHOS
// Hand-off between the UE game thread and the ArkUI Video controller. A ticket
// protects a new game against late completion messages from an old player.
namespace PPFilm {
    int Begin(int Clip=0,float StartAt=0);
    float Time(int Ticket);
    void Hold(int Ticket,bool Paused);
    int Event(int Ticket);
    void Close(int Ticket);
    void GameFrame();
}
#endif
