// SPDX-License-Identifier: MIT
#pragma once
#include "Meridian.h"
#include "PPText.h"
namespace MeridianText {
enum Control {Camera,Desk,Sense,Lean,ResetPlot,Ledger,NextEvent,ProjectPage,Broadcast,TraceSample,OpenChart,SetAnchor,ClearAnchor,ScaleChart,PlotLink};
const TCHAR* Charter(int32 job);
const TCHAR* Port(int32 i);
const TCHAR* Craft(int32 i);
const TCHAR* Cargo(int32 i);
const TCHAR* Goods(int32 i);
const TCHAR* Study(int32 i);
const TCHAR* Region(int32 i);
const TCHAR* Deny(M11::Reply r);
const TCHAR* Goal(const M11::Network& state);
const TCHAR* FieldTask(const M11::Network& state);
const TCHAR* Intake(int32 i);
const TCHAR* Finding(int32 site,int32 craft);
FString Cost(M11::Account a);
double LengthKm(float north,float east);
FVector2D Course(float north,float east,double u);
}
