// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/CompositeFont.h"

// FCanvasTextItem asks the UFont for its cache type, even when using a
// custom Slate typeface. Measure and draw through that same runtime cache.
// Pixel sizes are resolved *before* queuing geometry. No bitmap is rescaled.
class FPPGlyphRun final : public FCanvasTextItem {
public:
    FPPGlyphRun(UCanvas& Target, TSharedPtr<const FCompositeFont> Face,
                const FString& Value, int32 PixelHeight, const FLinearColor& Tint)
        : FCanvasTextItem(FVector2D::ZeroVector,FText::FromString(Value),
              FSlateFontInfo(Face,12.f),Tint)
        , DPI(FMath::Max(.125f,Target.GetDPIScale())) {
        Font=GEngine->GetMediumFont();
        Raster(PixelHeight);
    }
    int32 HeightPx()const{return Height;}
    float Grid(float Value)const{return float(FMath::RoundToDouble(Value*DPI)/DPI);}
    float Width(FStringView Run)const{
        if(Run.IsEmpty())return 0;
        return float(GetTextSizeInternal(Run,DPI).X)/DPI;
    }
    float Width()const{return float(GetTextSize(DPI).X)/DPI;}
    float Fit(float Available){
        float Span=Width();
        if(Available>0 && Span>Available && Height>1){
            const int32 Trial=FMath::Clamp(FMath::FloorToInt(Height*Available/Span),1,Height-1);
            Raster(Trial);
            Span=Width();
            while(Span>Available && Height>1){
                Raster(Height-1);
                Span=Width();
            }
            // Integer advances often share a width at two adjacent sizes.
            // Reclaim the last fitting pixel when the estimate undershoots.
            if(Height==Trial){
                Raster(Trial+1);
                const float Larger=Width();
                if(Larger<=Available)Span=Larger;
                else Raster(Trial);
            }
        }
        return Span;
    }
    void Place(float X,float Y,float Span,int Align){
        const float Offset=Align==1?Span*.5f:Align==2?Span:0.f;
        Position=FVector2D(Grid(X-Offset),Grid(Y));
    }
private:
    void Raster(int32 Pixels){
        Height=FMath::Max(1,Pixels);
        // Slate's measurements use a 96-dpi point, i.e. 72 / 96 px per pt.
        SlateFontInfo.GetValue().Size=.75f*Height/DPI;
    }
    int32 Height=1;
    float DPI;
};
