// SPDX-License-Identifier: MIT
#pragma once

class APrismPawn;

// Only an explicit, isolated, offscreen Windows check can run this code.
// No save slots, console, test scenario files or input injection are involved.
namespace PrismVerify {
#if PLATFORM_WINDOWS
bool Active();
void Tick(APrismPawn& Game);
#else
inline bool Active(){return false;}
inline void Tick(APrismPawn&){}
#endif
}
