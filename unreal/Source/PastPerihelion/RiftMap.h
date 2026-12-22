#pragma once
#include "CoreMinimal.h"

// One set of coordinates for field art, navigation, audio, collision exclusions
// and terrain levelling. Distances are local to the wreck origin, in cm.
namespace PPField {
enum Site : int32 {
    Uplink,Recorder,Transformer,Refuge,Cache,Mast,
    WestPump,EastPump,Brine,Column,High,Low,
    LogA,LogB,LogC,LogD,Kit,Feed,Valve,Mech,Geo,Air,DriveHead,CoreHead,WinchHead,Salvage,Count
};
inline const FVector2D XY[]={
    {-4850,-5680}, {-11840,-9130}, {-6750,-14350}, {-1110,-9420}, {4750,-11920}, {7140,-18200},
    {8040,-4960}, {12470,-7890}, {5050,-19320}, {13250,-14170}, {14710,-5960}, {18540,-15690},
    {-16240,-5120}, {-15740,-15820}, {13710,-21290}, {2670,-25460},
    {-5900,-8590}, {-8200,-16500}, {-6100,-18700},
    {-12010,-20970}, {-5650,-24450}, {-760,-22810},
    {-14380,-23070}, {-6560,-27150}, {1380,-24310}, {-12400,-12250}
};
static_assert(UE_ARRAY_COUNT(XY)==Count);
inline FQuat TubeRotation(){return FRotator(-3.6,0.,2.3).Quaternion();}
inline bool InTubeFootprint(double X,double Y){
    return FMath::Abs(X-XY[Salvage].X)<228 && FMath::Abs(Y-XY[Salvage].Y)<990;
}
inline double Distance(int32 i,const FVector& P){return FVector2D::Distance(XY[i],FVector2D(P.X,P.Y));}
inline double Nearest(double X,double Y){
    double Near=MAX_dbl;
    for(auto Pt:XY)Near=FMath::Min(Near,FVector2D::DistSquared(Pt,FVector2D(X,Y)));
    return FMath::Sqrt(Near);
}
inline double TrailDistanceSquared(double X,double Y){
    double NearestLine=MAX_dbl;
    const FVector2D P(X,Y);
    const FVector2D Out(1160,-2040);
    auto Close=[&](FVector2D A,FVector2D B){
        const FVector2D D=B-A;
        const double T=FMath::Clamp(((P-A)|D)/D.SizeSquared(),0.,1.);
        NearestLine=FMath::Min(NearestLine,(P-A-D*T).SizeSquared());
    };
    for(int i:{Uplink,Transformer,Refuge,Cache,WestPump,Brine,High,Mast})Close(Out,XY[i]);
    FVector2D TubeEntry=XY[Salvage]+FVector2D(0,1310);
    Close(XY[Recorder],TubeEntry);Close(TubeEntry,XY[Transformer]);
    // A snow bridge on the eastern fracture connects both service runs.
    Close(Out,XY[Kit]);Close(XY[Kit],XY[Feed]);Close(XY[Feed],XY[Valve]);
    for(int n=Mech;n<=Air;n++){
        Close(XY[Valve],XY[n]); Close(XY[n],XY[n+3]);
        Close(XY[n+3],XY[Kit]);Close(XY[n+3],Out);
    }
    Close(FMath::Lerp(Out,XY[WestPump],.684),XY[Mast]);
    Close(FMath::Lerp(Out,XY[WestPump],.898),XY[Mast]);
    for(auto AB:{FIntPoint(Uplink,Recorder),FIntPoint(Recorder,Transformer),FIntPoint(Transformer,Refuge),
        FIntPoint(Refuge,Cache),FIntPoint(Cache,Mast),FIntPoint(WestPump,EastPump),FIntPoint(Brine,Column),
        FIntPoint(EastPump,Cache),FIntPoint(Column,Cache),FIntPoint(Mast,Refuge),FIntPoint(High,Low),FIntPoint(Low,Mast),FIntPoint(Column,Mast),FIntPoint(EastPump,Mast)}){
        Close(XY[AB.X],XY[AB.Y]);
    }
    return NearestLine;
}
inline bool Path(double X,double Y){return TrailDistanceSquared(X,Y)<345.*345.;}
inline double Exposure(double X,double Y){return FMath::SmoothStep(154.,755.,FMath::Sqrt(TrailDistanceSquared(X,Y)));}
}
