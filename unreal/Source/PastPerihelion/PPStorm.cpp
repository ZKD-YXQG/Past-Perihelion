#include "PPShip.h"
#include "RiftParticles.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Components/PointLightComponent.h"
#include "RiftMap.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

void APPShip::Scatter(){
    auto* Stones=NewObject<UProceduralMeshComponent>(this);
    DriftRocks=Stones;AddInstanceComponent(Stones);Stones->SetupAttachment(RootComponent);
    Stones->SetLightingChannels(true,true,false);
    Stones->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Stones->SetCollisionResponseToAllChannels(ECR_Block);
    const bool survey=bSurveyOnly&&SurveyTiles.Num()>1;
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
                // Only terrain owns the impact mask. Snow on boulders has
                // a local projection, so it must not stamp another fissure.
                C.Add(FColor(12,13,0,0));
            }
        };
        for(int Cluster=0;Cluster<418;Cluster++){
            const double X0=Stream.FRandRange(-35300,35300),Y0=Stream.FRandRange(-35300,35300);
            for(int Piece=0;Piece<6;Piece++){
                const double X=X0+Stream.FRandRange(-421,421),Y=Y0+Stream.FRandRange(-421,421);
                const double R=Stream.FRandRange(44,275)/(1+.47*Piece);
                if((X>-5200&&X<4900&&Y>-1240&&Y<3180) || (FMath::Abs(Y+1460-.62*X)<610 && X>-2500 && X<2100)
                    || FVector::Dist2D(FVector(X,Y,0),Beacon())<690 || (FMath::Abs(X-1221)<560 && Y>-2950) || Rift(X,Y)<165 || NearSurvey(X,Y))continue;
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
        Stones->SetMaterial(Layer,Layer?Snowfield.Get():RockMaterial.Get());
        if(survey){
            // Reuse the original silhouette verbatim. One ring vertex may
            // carry several face normals on a walk, but from high overhead
            // a single averaged normal is sufficient for that exact position.
            // The snow and basalt rings never share a shading normal.
            const int32 stride=Layer?24:96;
            TArray<FVector> pts,avg;
            TArray<FVector2D> tc;
            TArray<int32> idx;
            TArray<FColor> coat;
            TMap<FVector,int32> index;
            index.Reserve(25);idx.Reserve(I.Num());
            for(int32 k=0;k<I.Num();++k){
                if(k%stride==0)index.Reset();
                const int32 src=I[k];
                const FVector here=V[src];
                int32& id=index.FindOrAdd(here,INDEX_NONE);
                if(id==INDEX_NONE){
                    id=pts.Add(here);avg.Add(N[src]);tc.Add(UV[src]);coat.Add(C[src]);
                }else avg[id]+=N[src];
                idx.Add(id);
            }
            for(FVector& n:avg)n=n.GetSafeNormal();
            check(pts.Num()==V.Num()/stride*(Layer?9:24));
            Stones->CreateMeshSection(Layer+2,pts,idx,avg,tc,coat,{},false);
            Stones->SetMaterial(Layer+2,Layer?Snowfield.Get():RockMaterial.Get());
            Stones->SetMeshSectionVisible(Layer+2,false);
            UE_LOG(LogTemp,Display,TEXT("KEPLER_DRIFT layer=%d near=%d overhead=%d faces=%d"),Layer,V.Num(),pts.Num(),idx.Num()/3);
        }
        Stream.Reset();
    }
    Stones->RegisterComponent();
    Flurries=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Flurries);Flurries->SetupAttachment(RootComponent);
    Flurries->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flurries->SetCastShadow(false);Flurries->SetMaterial(0,Puff);
    Flurries->RegisterComponent();
    Dust=NewObject<UProceduralMeshComponent>(this);
    AddInstanceComponent(Dust);Dust->SetupAttachment(RootComponent);
    Dust->SetCollisionEnabled(ECollisionEnabled::NoCollision);Dust->SetTranslucentSortPriority(-1);
    Dust->SetCastShadow(false);Dust->SetMaterial(0,Puff);Dust->RegisterComponent();
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    constexpr int Count=1260;
#else
    constexpr int Count=4860;
#endif
    for(int I=0;I<Count;I++)Flakes.Add(FVector(Stream.FRandRange(-1440,1440),Stream.FRandRange(-1440,1440),Stream.FRandRange(-648,648)));
}
void APPShip::Weather(FVector Center,float Delta,bool mapView){
    if(!Flurries)return;
    StormClock+=Delta;
    const double T=StormClock;
    const float Wave=.29f+.15f*FMath::Sin(T*.274)+.081f*FMath::Sin(T*.85)+.051f*FMath::Sin(T*1.656);
    const float Front=.4f*FMath::SmoothStep(.31f,.77f,float(FMath::Sin(T*.069-1.8)));
    StormLevel=FMath::FInterpTo(StormLevel,FMath::Clamp(Wave+Front+Tempest,.13f,1.f),Delta,1.7f);
    const double Wind=StormLevel;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    FRotator Eye=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraRotation():FRotator::ZeroRotator;
    const FVector Right=FRotationMatrix(Eye).GetUnitAxis(EAxis::Y);
    const FVector Up=FRotationMatrix(Eye).GetUnitAxis(EAxis::Z);
    const FVector Look=Eye.Vector();
    const bool Cabin=Inside(Center);
    SetAir(0.f,StormLevel);
    Gust+=Delta*(234.+Wind*806.);
    auto Wrap=[](double V,double Range){return V-Range*FMath::FloorToDouble(V/Range+.5);};
    if(Cabin)Center=FVector(865,-1580,405);
    Firmament->SetRelativeLocation(Cabin?PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation()-GetActorLocation():Center:Center);
    FPPBillboards Crystal,Mist;
    const FVector WindDir=FVector(1.,-.34+.13*FMath::Sin(T*.22),0).GetSafeNormal();
    // At command altitude the map's ground-aligned gusts replace the
    // helmet-scale snow. Keep the engine plume visible at both distances.
    Flurries->SetVisibility(!mapView);
    const int32 count=mapView?0:Flakes.Num();
    for(int j=0;j<count;j++){
        const FVector Seed=Flakes[j];
        const double Speed=.68+.058*(j%10);
        const double Travel=Gust*Speed;
        const FVector D(Wrap(Seed.X+Travel-Center.X,2880),Wrap(Seed.Y-Travel*.294+36*FMath::Sin(T*1.31+j)-Center.Y,2880),
                        Wrap(Seed.Z-T*(56+Speed*80)+26*Wind*FMath::Cos(T*2.15+j)-Center.Z,1296));
        const FVector P=D+Center;
        const double Radius=(.48+(j%9)*.076)*(j%11==0?1.72:1.);
        const FVector V=WindDir*(1.16+Wind*Wind*7.4)-FVector(0,0,1.35);
        const double Fade=(1.-FMath::SmoothStep(944.,1432.,D.Size()))*FMath::SmoothStep(42.,191.,D.Size());
        const double Bright=FMath::Clamp((Wind+.16-(j%17)*.042)*2.,0.,1.)*Fade;
        const bool Protected=(PPField::InTubeFootprint(P.X,P.Y)&&P.Z<APPShip::Height(P.X,P.Y)+342)||(P.Y>-730&&P.Y<2760&&P.X>-3380&&P.X<2630&&Inside(P))||
            (FMath::Abs(P.X+1110)<322&&P.Y>-9590&&P.Y<-9065&&P.Z<Height(-1110,-9420)+329);
        // Retain stable vertex indices when the storm thickens.
        Crystal.Quad(P,(Look^V).GetSafeNormal()*Radius,V*Radius,FColor(183,211,244,Protected?0:uint8(223*Bright)),1);
    }
    for(int j=0;j<count/24;j++){
        const auto Seed=Flakes[j];
        double X=Center.X+Wrap(4.21*Seed.X+Gust*(.42+.13*(j%4))-Center.X,11300);
        double Y=Center.Y+Wrap(4.21*Seed.Y-Gust*(.16+.04*(j%4))-Center.Y,11300);
        const double D=FVector2D(X-Center.X,Y-Center.Y).Size();
        const double Fade=FMath::SmoothStep(303.,673.,D)*(1.-FMath::SmoothStep(3300.,5530.,D));
        const bool OverDeck=(FMath::Abs(X+12400)<652&&FMath::Abs(Y+12250)<1376)||(X>-1550 && X<3200 && Y>-1620 && Y<620) || (FMath::Abs(X+1110)<742 && FMath::Abs(Y+9420)<626);
        const double Density=OverDeck?0.:Fade*(.2+.8*Wind);
        const double Width=452.+159.*(j%5),Lift=63.+27*(j%4)+88*Wind;
        const FVector P(X,Y,Height(X,Y)+Lift*.42);
        const FVector U=WindDir*(Width*.84)+Right*FMath::Sign(Right|WindDir)*Width*.42;
        Mist.Quad(P,U,FVector(0,0,Lift),FColor(156,184,207,uint8(104*Density)),0,j*.775);
    }
    // Near-ground saltation travels faster than the fog bank and follows local relief.
    for(int j=0;j<count/18;j++){
        const FVector Seed=Flakes[j];
        const double Phase=FMath::Frac(T*(.33+.05*(j%4))+j*.1947);
        const double X=Center.X+Wrap(Seed.X*2.3+Gust*.93-Center.X,6200.);
        const double Y=Center.Y+Wrap(Seed.Y*2.3-Gust*.245-Center.Y,6200.);
        const bool Enclosed=PPField::InTubeFootprint(X,Y)||(X>-3260&&X<3980&&Y>-845&&Y<3105)||PPField::Distance(PPField::Refuge,{X,Y,0})<397;
        const float Lift=FMath::Sin(Phase*UE_DOUBLE_PI);
        const float Alpha=Enclosed?0.f:Lift*FMath::SmoothStep(.09,.75,Wind)*.76;
        const double Length=12.+(j%11)*4.8+Wind*85.;
        const FVector P(X,Y,Height(X,Y)+13.+(18+24*Wind)*Lift);
        Mist.Quad(P,WindDir*Length,Up*(.85+j%4),FColor(197,221,235,uint8(151*Alpha)),1);
    }
    // Frost from the split coolant conduit and dark smoke from the torn power block.
    for(int j=0;j<42;j++){
        const bool Steam=j<15;
        const double Age=FMath::Frac(T*(Steam?.27:.088)+j*.619);
        const FVector P=Steam?Deck(FVector(1022,-551,191))+FVector(-218*Age,Age*-312,104*Age):
            Deck(FVector(-11100,520,948))+FVector(Age*(1830+2200*Wind),-930*Age,Age*6000);
        const double Span=Steam?29+113*Age:397+1330*Age;
        const uint8 Opacity=uint8((Steam?119:204)*FMath::Sin(Age*UE_DOUBLE_PI));
        Mist.Quad(P+Right*(.31*Span*FMath::Sin(4*j+Age*5)),Right*Span,Up*Span,Steam?FColor(163,193,211,Opacity):FColor(17,20,27,Opacity),0,2.38*j);
    }
    // A continuous stream of wind-bent soot rises from the hot side of the broken drive.
    for(int j=0;j<24;j++){
        const double Age=FMath::Frac(T*.17+j*.0617);
        const FVector Origin=Deck(FVector(-11100,520,948));
        const FVector SmokeCentre=Origin+WindDir*(Age*Age*2740.*Wind)+FVector(0,0,Age*2320.);
        const double Size=147.+Age*659.;
        const double K=FMath::Sin(Age*UE_DOUBLE_PI);
        Mist.Quad(SmokeCentre+Right*FMath::Sin(5*j+T*.87)*Size*.41,Right*Size,Up*Size,FColor(52,52,61,uint8(145*K)),0,j*1.714);
        if(j<12){
            const FVector Flame=Origin+WindDir*(Age*366.)+FVector(0.,0.,Age*461.);
            Mist.Quad(Flame+Right*56.*FMath::Cos(j*8+T*2.37),Right*(72.+121.*Age),Up*(113.+207.*Age),FColor(243,135,66,uint8(164*K)),2,j*.563);
        }
    }
    if(Jam && !bAirlock)for(int j=0;j<17;j++){
        const double Age=FMath::Frac(T*1.57+j*.079);
        const double Arc=FMath::Sin(T*3.1);
        const auto P=Deck(FVector(1110+Age*(37+j*4),-312+Age*(17+4*j),181+Age*(45+j*2)-Age*Age*234));
        Mist.Quad(P,Right*.77,FVector(.7,1,2.7),FColor(255,105,19,Arc>.61?uint8(249*(1.-Age)):0),3);
    }
    if(!mapView)Crystal.Flush(Flurries);
    Mist.Flush(Dust);
}
