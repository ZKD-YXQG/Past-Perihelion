// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"

// Small bounded reuse table for expanded triangle streams. These exporters
// derive UVs (and wear) deterministically from position and normal within
// a section. A material, joint or normal seam remains a separate vertex.
// Replacement on a hash collision costs a missed reuse, never a bad index.
class FPPIndexedSurface {
    struct Record { int32 Section=-1,Index=-1; };
    TArray<Record> Cache;
    uint32 Mask=0;
    int32 Count=0,Unique=0;
public:
    explicit FPPIndexedSurface(int32 triangles){
        const uint32 n=FMath::RoundUpToPowerOfTwo(uint32(FMath::Clamp(triangles,128,32768)));
        Mask=n-1;Cache.SetNum(int32(n));
    }
    bool Emit(int32 section,const FVector& p,const FVector& normal,TArray<FVector>& v,TArray<FVector>& n,TArray<int32>& triangles){
        ++Count;
        const uint32 h=HashCombineFast(GetTypeHash(FVector3f(p)),HashCombineFast(GetTypeHash(FVector3f(normal)),GetTypeHash(section)));
        auto& cell=Cache[h&Mask];
        if(cell.Section==section&&v[cell.Index]==p&&n[cell.Index]==normal){
            triangles.Add(cell.Index);
            return false;
        }
        cell.Section=section;cell.Index=v.Add(p);
        n.Add(normal);triangles.Add(cell.Index);++Unique;return true;
    }
    void Report(const TCHAR* source)const{
#if WITH_EDITOR
        if(Count>=3000)UE_LOG(LogTemp,Display,TEXT("PRISM_INDEX %s raw=%d unique=%d"),source,Count,Unique);
#else
        (void)source;
#endif
    }
};
