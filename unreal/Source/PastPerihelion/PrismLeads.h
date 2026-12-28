// SPDX-License-Identifier: MIT
#pragma once
#include "PrismLeads.inc"

// Trace individual consumers, including the double-height bay. Index 114 is its
// D08 gallery. Both its feeders terminate at the equipment addressed on D09.
namespace PPLeads {
inline FVector At(uint16 vertex){
    const auto& p=Anchors[vertex];
    return {p.X,p.Y,p.Z};
}
inline FVector Along(Span s,int i){return At(Via[s.First+i]);}
inline FVector EndPoint(const Entry& room,int mode,int port){
    if(port==3)return Along(room.Return,room.Return.Size-1);
    const auto path=mode==2?room.Power:room.Inlet;
    return Along(path,port==1?0:path.Size-1);
}
inline void Locate(const Entry& room,int mode,int port,FVector& centre,float& range){
    if(port){
        centre=EndPoint(room,mode,port);
        range=port==2?54.f:110.f;
        return;
    }
    FBox limits(ForceInit);
    auto follow=[&](Span path){
        for(int k=0;k<path.Size;++k)limits+=Along(path,k);
    };
    if(mode==2)follow(room.Power);
    else{follow(room.Inlet);follow(room.Return);}
    const auto span=limits.GetSize();
    // 52 degree elevation. Leave vertical clearance for the section legend
    // at the bottom and horizontal clearance for the source / load tags.
    const double height=.7881*span.Y+.6157*span.Z;
    const double depth=.6157*span.Y+.7881*span.Z;
    range=float(FMath::Max3(100.,1.38*span.X+.5*depth,4.13*height+.5*depth));
    centre=limits.GetCenter();
    centre.Z-=range*.022;
}
}
