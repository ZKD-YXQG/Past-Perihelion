#include "PPShip.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

void APPShip::Scatter(){
    auto* Stones=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Stones);Stones->SetupAttachment(RootComponent);
    Stones->SetLightingChannels(true,true,false);
    Stones->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Stones->SetCollisionResponseToAllChannels(ECR_Block);
    FRandomStream Stream(78331);
    for(int Layer=0;Layer<2;Layer++){
        TArray<FVector> V,N;
        TArray<int32> I;
        TArray<FVector2D> UV;
        TArray<FColor> C;
        auto Face=[&](FVector A,FVector B,FVector D){
            FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
            for(FVector P:{A,D,B}){
                I.Add(V.Add(P));N.Add(Normal);
                UV.Add(FVector2D(P.X+P.Z*.44,P.Y+P.Z*.76)/186.);
                C.Add(FColor(12,13,0,255));
            }
        };
        for(int Cluster=0;Cluster<195;Cluster++){
            const double X0=Stream.FRandRange(-14700,14700),Y0=Stream.FRandRange(-14700,14700);
            for(int Piece=0;Piece<7;Piece++){
                const double X=X0+Stream.FRandRange(-421,421),Y=Y0+Stream.FRandRange(-421,421);
                const double R=Stream.FRandRange(44,275)/(1+.47*Piece);
                if((X>-5200&&X<4900&&Y>-1240&&Y<3180) || (FMath::Abs(Y+1460-.62*X)<610 && X>-2500 && X<2100)
                    || FVector::Dist2D(FVector(X,Y,0),Beacon())<690 || (FMath::Abs(X-1221)<560 && Y>-2950) || Rift(X,Y)<165)continue;
                const FVector Base(X,Y,Height(X,Y)-R*.25);
                const double H=Stream.FRandRange(.58,1.7)*R;
                FVector Ring[3][8];
                for(int J=0;J<8;J++){
                    const double A=(J+Stream.FRandRange(-.18,.18))*UE_DOUBLE_PI/4;
                    const FVector Radius=FVector(FMath::Cos(A),.75*FMath::Sin(A),0)*R*Stream.FRandRange(.78,1.22);
                    Ring[0][J]=Base+Radius-FVector(0,0,H*.8);
                    Ring[1][J]=Base+Radius*.89+FVector(.08*R,0,H*Stream.FRandRange(.38,.68));
                    Ring[2][J]=Base+Radius*.54+FVector(.22*R,0,H*Stream.FRandRange(.73,.91));
                }
                for(int J=0;J<8;J++){
                    const int K=(J+1)%8;
                    if(Layer==0)for(int L=0;L<2;L++){
                        Face(Ring[L][J],Ring[L][K],Ring[L+1][J]);
                        Face(Ring[L][K],Ring[L+1][K],Ring[L+1][J]);
                    }
                    if(Layer==1)Face(Ring[2][J],Ring[2][K],Base+FVector(.2*R,0,H));
                }
            }
        }
        Stones->CreateMeshSection(Layer,V,I,N,UV,C,{},true);
        Stones->SetMaterial(Layer,Layer?Snow.Get():RockMaterial.Get());
        Stream.Reset();
    }
    Stones->RegisterComponent();
    Flurries=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Flurries);Flurries->SetupAttachment(RootComponent);
    Flurries->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flurries->SetCastShadow(false);Flurries->SetMaterial(0,Sky);
    Flurries->RegisterComponent();
#if PLATFORM_ANDROID
    constexpr int Count=570;
#else
    constexpr int Count=1800;
#endif
    for(int I=0;I<Count;I++)Flakes.Add(FVector(Stream.FRandRange(-950,950),Stream.FRandRange(-950,950),Stream.FRandRange(-410,610)));
}
void APPShip::Weather(FVector Center,float Delta){
    if(!Flurries)return;
    StormClock+=Delta;
    const bool Outside=bOutside && (Center.Y < -780 || Center.X < -740 || Center.X>1410 || Center.Y>380);
    if(!Outside)Center=FVector(825,-1480,180);
    Gust+=Delta*(161.f+87.f*FMath::Sin(StormClock*.47f)+41.f*FMath::Sin(StormClock*.97f));
    TArray<FVector> V;
    TArray<int32> I;
    TArray<FColor> Colors;
    const bool First=!Flurries->GetNumSections();
    auto Wrap=[](double P,double Size){return P-Size*FMath::FloorToDouble(P/Size+.5);};
    for(int Index=0;Index<Flakes.Num();Index++){
        const FVector Seed=Flakes[Index];
        const double Speed=.61+.08*(Index%9);
        FVector P(Wrap(Seed.X+Gust*Speed-Center.X,1900),Wrap(Seed.Y+StormClock*38.-Center.Y,1900),
            Wrap(Seed.Z-StormClock*Speed*103.-Center.Z,1020)+110.);
        P+=Center;
        const double Size=.45+.19*(Index%6);
        if(P.X>-730 && P.X<1430 && P.Y>-814 && P.Y<401 && P.Z<455)P.Z+=1100;
        const int K=V.Num();
        V.Add(P);V.Add(P+FVector(Size*3.4,.2,-Size*2.5));V.Add(P+FVector(.1,Size,Size*.5));
        if(First)I.Append({K,K+1,K+2});
        const uint8 White=100+Index%132;
        for(int J=0;J<3;J++)Colors.Add(FColor(White,White,White+15,255));
    }
    if(First)Flurries->CreateMeshSection(0,V,I,{}, {},Colors,{},false);
    else Flurries->UpdateMeshSection(0,V,{}, {},Colors,{});
}

