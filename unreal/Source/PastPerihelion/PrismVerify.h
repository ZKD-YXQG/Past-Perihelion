// SPDX-License-Identifier: MIT
#pragma once

class APrismPawn;

// Only an explicit, isolated, offscreen Windows check can run this code.
// Synthetic events are local to the game viewport. No desktop input or user saves.
namespace PrismVerify {
#if PLATFORM_WINDOWS
bool Active();
void Tick(APrismPawn& Game);
#else
inline bool Active(){return false;}
inline void Tick(APrismPawn&){}
#endif
}
