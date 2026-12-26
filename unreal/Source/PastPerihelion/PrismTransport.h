// SPDX-License-Identifier: MIT
#pragma once

namespace PP7 {
// Electra may exhaust its video sample queue before the media timeline ends.
// A real end-of-stream notification wins over that last sample timestamp.
// Retain the short grace period for platform readers without notifications.
constexpr bool CompletedFilm(bool live,bool ended,bool failed,bool playing,float length,float position,float quiet){
    if(!live||failed)return false;
    if(ended)return true;
    if(length<=1.f)return false;
    if(position>=length-.001f)return true;
    return !playing&&position>=length-.22f&&quiet>=.24f;
}
}
