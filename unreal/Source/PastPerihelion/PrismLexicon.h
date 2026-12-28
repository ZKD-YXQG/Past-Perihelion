// SPDX-License-Identifier: MIT
#pragma once
#include "PrismJourney.h"
#include "PPText.h"

namespace EosText {
struct Pair {const TCHAR* Zh;const TCHAR* En;const TCHAR* Get()const{return PPText::English()?En:Zh;}};
const TCHAR* Name(int32 i);
const TCHAR* Job(int32 i);
const TCHAR* Aptitude(int32 i);
const TCHAR* Node(int32 i);
const TCHAR* Region(int32 i);
const TCHAR* Plant(int32 i);
const TCHAR* Sector(int32 i);
const TCHAR* Process(int32 i);
const TCHAR* Act(int32 i);
const TCHAR* Rule(int32 i);
const TCHAR* Benefit(int32 i);
const TCHAR* Goal(int32 i);
const TCHAR* Denied(int32 i);
const TCHAR* Grade(int32 i);
const TCHAR* Event(int32 i,int32 part);
const TCHAR* Answer(int32 i,int32 role);
const TCHAR* Finale(int32 i);
const TCHAR* Story(int32 i);
const TCHAR* Chapter(int32 i);
FString At(int32 ticks);
FString Contact(const PP7::Journey& journey,int32 id);
FString LogLine(const PP7::Log& record,const PP7::Journey& journey);
struct FlightCue {int32 Reel;float A,B;const TCHAR* Track;const TCHAR* Zh;const TCHAR* En;};
const FlightCue* LogCue(int32 id,int32 index);
const TCHAR* Cue(int32 id,float seconds,FString& tag);
}
