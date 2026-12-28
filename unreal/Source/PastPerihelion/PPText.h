#pragma once
#include "CoreMinimal.h"

namespace PPText {
    bool English();
    void Toggle();
    bool MovieCaptions();
    void SetMovieCaptions(bool enabled);
}

// Keep both format strings literal so the Unreal format checker sees both.
#define PP_WORD(ZH, EN) (PPText::English() ? TEXT(EN) : TEXT(ZH))
#define PP_FORMAT(ZH, EN, ...) (PPText::English() ? FString::Printf(TEXT(EN), __VA_ARGS__) : FString::Printf(TEXT(ZH), __VA_ARGS__))
