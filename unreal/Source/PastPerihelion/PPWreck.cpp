#include "PPShip.h"
#include "PPIndexedSurface.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace {
// The film and the game share a mesh in ship coordinates, but Blender
// and Unreal have opposite handedness. Reverse only the raised registry
// on each shoulder. The surrounding tiles, deck and the older UE stencils
// already face the right way. Dimensions in cm from KeplerHull.py, bay 7.
struct FRegistryPlane {
    const FTransform Frame;
    const FVector Axis;
    const bool Ground;
    explicit FRegistryPlane(bool ground):Frame(APPShip::DeckFrame()),
        Axis(Frame.GetUnitAxis(EAxis::X)),Ground(ground){}
    bool Align(FVector (&p)[3],uint32 slot)const{
        if(slot!=1&&slot!=3)return false;
        if(p[0].Z<1600.||FMath::Abs(p[0].X)>4200.)return false;
        for(const auto& q:p){
            const FVector r=Ground?Frame.InverseTransformPosition(q)+FVector(0,-4540,190):q;
            if(FMath::Abs(r.X-1300.)>=1960.||FMath::Abs(r.Y)<=3390.||FMath::Abs(r.Y)>=3760.||
                r.Z<=2510.||r.Z>=2980.)return false;
        }
        for(auto& q:p){
            if(Ground)q+=Axis*(2.*(1300.-FVector::DotProduct(q-Frame.GetLocation(),Axis)));
            else q.X=2600.-q.X;
        }
        Swap(p[1],p[2]); // Reflection changes the sign of the winding.
        return true;
    }
};

// Validate the triangle stream for both the interior light channels and
// the aerial visibility table. Missing or stale data falls back to full detail.
bool ReadSurvey(const FString& name,const TArray<uint8>& mesh,TArray<uint8>& data,
                const ANSICHAR* magic,int32 bytesPerFace){
    const FString path=FPaths::ProjectContentDir()/TEXT("Geometry")/(name+TEXT(".topo"));
    if(!FFileHelper::LoadFileToArray(data,*path)||data.Num()!=12+bytesPerFace*(mesh.Num()/40)||
        FMemory::Memcmp(data.GetData(),magic,8)!=0)return false;
    uint32 expected=0;
    FMemory::Memcpy(&expected,data.GetData()+8,4);
    uint32 stamp=2166136261u;
    for(uint8 sample:mesh)stamp=(stamp^sample)*16777619u;
    return expected==stamp;
}
// Imported triangles duplicate vertices at a material or UV seam. Give the
// curved optical laminate one continuous normal without blurring the gasket,
// sharp panel lines, or the three-way corners of the removable service boxes.
void Polish(const TArray<FVector>& Points,TArray<FVector>& Normals){
    TMap<FVector3f,int32> heads;
    TArray<int32> links;
    heads.Reserve(Points.Num()/2);links.Reserve(Points.Num());
    for(int32 i=0;i<Points.Num();++i){
        int32& first=heads.FindOrAdd(FVector3f(Points[i]),INDEX_NONE);
        links.Add(first);first=i;
    }
    const auto flat=Normals;
    for(const auto& pair:heads){
        for(int32 i=pair.Value;i>=0;i=links[i]){
            FVector total=flat[i];
            for(int32 j=pair.Value;j>=0;j=links[j]){
                const double dot=FVector::DotProduct(flat[i],flat[j]);
                if(dot>.86&&dot<.9999999)total+=flat[j];
            }
            Normals[i]=total.GetSafeNormal();
        }
    }
}
UMaterialInstanceDynamic* Laminate(APPShip* ship,UMaterialInterface* plastic,UMaterialInterface* glow,int32 i){
    static const FLinearColor shade[]={
        {.058f,.079f,.087f},{.582f,.656f,.654f},{.034f,.129f,.144f},{.768f,.209f,.042f},
        {2.82f,.274f,.047f},{.751f,.721f,.629f},{.012f,.025f,.026f},{.168f,1.34f,1.19f},
        {.31f,.364f,.377f},{.274f,.066f,.029f},{1.92f,1.28f,.69f},{.018f,.093f,.115f}};
    static const float rough[]={.57f,.471f,.526f,.4f,0,.461f,.731f,0,.383f,.513f,0,.19f};
    static const float metal[]={.09f,.018f,.047f,.051f,0,.016f,.01f,0,.55f,.32f,0,.135f};
    const bool lit=i==4||i==7||i==10;
    auto* m=UMaterialInstanceDynamic::Create(lit?glow:plastic,ship);
    m->SetVectorParameterValue(TEXT("Color"),shade[i]);
    if(!lit){
        m->SetScalarParameterValue(TEXT("Rough"),rough[i]);
        m->SetScalarParameterValue(TEXT("Metal"),metal[i]);
        m->SetScalarParameterValue(TEXT("LensSeal"),i==11?1.f:i==8?.096f:0.f);
    }
    return m;
}
FLinearColor PanelColor(int32 i){
    static const FLinearColor Pigment[]={
        {.083f,.119f,.138f},{.76f,.79f,.76f},{.095f,.204f,.243f},{.969f,.261f,.042f},
        {9,.48f,.018f},{.94f,1.,1.},{.024f,.033f,.039f},{.36f,3.8f,5.6f},
        {.313f,.379f,.413f},{.56f,.092f,.028f},{5.8f,3.38f,1.31f},{.044f,.112f,.158f}};
    return Pigment[i];
}
float PanelMetal(int i){return i==0||i==6?.73f:i==11?.54f:.29f;}
float PanelRough(int i){return i==11?.21f:i==1?.59f:.83f;}
UMaterialInstanceDynamic* Plating(APPShip* Ship,UMaterialInterface* Base,UMaterialInterface* Glow,UMaterialInterface* Snow,int i){
    auto* Mat=UMaterialInstanceDynamic::Create(i==4||i==7||i==10?Glow:i==5?Snow:Base,Ship);
    Mat->SetVectorParameterValue(TEXT("Color"),PanelColor(i));
    Mat->SetScalarParameterValue(TEXT("Metal"),PanelMetal(i));
    Mat->SetScalarParameterValue(TEXT("Rough"),PanelRough(i));
    return Mat;
}
}
void APPShip::BuildWreck(){
    struct FBatch {TArray<FColor> Climate;TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Id;};
    FBatch Parts[24];
    const FRegistryPlane mark(true);
    int32 concealed=0;
    FRandomStream Random(4473);
    for(int Kind=0;Kind<4;Kind++){
        const FString Name=Kind==0?TEXT("ArkGround"):Kind==1?TEXT("Panel"):Kind==2?TEXT("Coupling"):TEXT("SiteSail");
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"))))||!Data.Num()||Data.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Exterior mesh missing %s"),*Name);continue;
        }
        TArray<uint8> aerial;
        const bool classify=Kind==0&&bSurveyOnly&&SurveyTiles.Num()>1;
        const bool cullable=classify&&ReadSurvey(TEXT("SiteHorizon"),Data,aerial,"PPAIR008",1);
        if(classify&&!cullable){UE_LOG(LogTemp,Warning,TEXT("KEPLER_HORIZON table missing or stale"));}
        int32 aligned=0;
        const int Count=Kind==0?1:Kind==1?43:Kind==2?11:8;
        for(int Instance=0;Instance<Count;Instance++){
            FTransform Pose=FTransform::Identity;
            if(Kind){
                double X=Random.FRandRange(-17600,8130);
                double Y=Random.FRandRange(-9580,-1290);
                if(Instance%3==1)Y=Random.FRandRange(8240,10750);
                if(Instance%3==2){X=Random.FRandRange(-28100,-12800);Y=Random.FRandRange(-6400,8200);}
                if(!(Kind==2&&Instance==0) && (NearSurvey(X,Y) || FMath::Abs(X-1225)<938 || FVector::Dist2D(FVector(X,Y,0),Beacon())<470))continue;
                const double Size=Random.FRandRange(.37,1.57);
                Pose=FTransform(FRotator(Random.FRandRange(-21,21),Random.FRandRange(0,359),Random.FRandRange(-29,29)),FVector(X,Y,Height(X,Y)+(Kind==2?32:-9)*Size),FVector(Size));
            }
            if(Kind==3){
                double X=-22813-2408*(Instance%4)+Random.FRandRange(-490,390);
                double Y=-6169-(Instance/4)*4402+Random.FRandRange(-1470,2010);
                Pose=FTransform(FRotator(Random.FRandRange(-23,13),-20+Instance*27,17-Instance*4),FVector(X,Y,Height(X,Y)-47));
            }
            if(Kind==2 && Instance==0)Pose=FTransform(FRotator(8,28,13),Beacon());
            FPPIndexedSurface cache(Data.Num()/40,Kind==0);
            for(int Offset=0;Offset<Data.Num();Offset+=40){
                uint32 Slot;float Coord[9];
                FMemory::Memcpy(&Slot,Data.GetData()+Offset,4);
                FMemory::Memcpy(Coord,Data.GetData()+Offset+4,36);
                if(Slot>=12)continue;
                const bool hidden=cullable&&aerial[12+Offset/40]==0;
                const int32 partId=int32(Slot)+(hidden?12:0);
                if(hidden)++concealed;
                auto& Section=Parts[partId];
                FVector P[3];
                for(int i=0;i<3;i++)P[i]=Pose.TransformPosition(FVector(Coord[3*i],Coord[3*i+1],Coord[3*i+2]));
                if(Kind==0&&mark.Align(P,Slot))++aligned;
                const FVector Normal=FVector::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                if(Normal.IsNearlyZero())continue;
                for(const FVector& Point:P){
                    if(!cache.Emit(partId,Point,Normal,Section.V,Section.N,Section.Id))continue;
                    // Vertex channels carry abrasion, deposited snow and heat damage.
                    // Screen-space or moving textures would crawl during the descent.
                    const FVector HullPoint=ToDeck(Point)+FVector(0,-4540,190);
                    const double FireRadius=FVector::Dist(HullPoint,{-11100,-3940,380});
                    const double Fire=1.-FMath::SmoothStep(1440.,4140.,FireRadius);
                    // The same three heat loads used by ThermalWear.py.
                    const double Bow=FMath::SmoothStep(8200.,24800.,HullPoint.X);
                    const double Belly=1.-FMath::SmoothStep(-3600.,1300.,HullPoint.Z);
                    const double Port=1.-FMath::SmoothStep(-4000.,-600.,HullPoint.Y);
                    const double DepositFlux=FMath::SmoothStep(-22600.,-10100.,HullPoint.X)*
                        (1.-FMath::SmoothStep(-11300.,-2900.,HullPoint.X))*Port*
                        (1.-FMath::SmoothStep(600.,3700.,FMath::Abs(HullPoint.Z)));
                    const double Scorch=FMath::Max(Fire,Kind==0?
                        FMath::Min(.93,.13*Belly+Bow*(.32+.43*Belly)+.53*DepositFlux):.0);
                    const double Frost=FMath::SmoothStep(.36,.978,Normal.Z)*FMath::SmoothStep(0.,206.,Point.Z+97.);
                    const double Impact=1.-FMath::SmoothStep(-282.,1039.,Point.Z);
                    const double Tear=1.-FMath::SmoothStep(211.,942.,FVector::Dist(Point,{1221,-620,337}));
                    Section.Climate.Add(FColor(uint8(242*FMath::Max(Impact,Tear)),uint8(Frost*245),uint8(Scorch*255),255));
                    const FVector A=Normal.GetAbs();
                    Section.UV.Add((A.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(A.X>A.Y?Point.Y:Point.X,-Point.Z))/387.);
                }
            }
            cache.Report(*Name);
        }
        UE_LOG(LogTemp,Display,TEXT("EXTERIOR %s faces=%d"),*Name,Data.Num()/40);
        if(Kind==0)UE_LOG(LogTemp,Display,TEXT("KEPLER_STENCIL ground=%d"),aligned);
    }
    auto* Model=NewObject<UProceduralMeshComponent>(this);
    WreckSkin=Model;AddInstanceComponent(Model);Model->SetupAttachment(RootComponent);
    Model->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Model->SetCollisionResponseToAllChannels(ECR_Block);
    Model->SetLightingChannels(true,true,false);
    Model->bUseComplexAsSimpleCollision=true;
    Model->SetCastShadow(true);
    // CreateMeshSection recooks every enabled section. Accumulate the
    // material streams with collision disabled, then cook the complete hull
    // once as we submit the last populated section. The same query triangles
    // remain available for camera sweeps, coupling and the walking archive.
    int last=23;
    while(last>=0&&Parts[last].V.IsEmpty())--last;
    int32 blockFaces=0;
    for(int i=0;i<=last;i++){
        auto& Part=Parts[i];
        if(!Part.V.Num())continue;
        const int slot=i%12;
        auto* Mat=Plating(this,HullSkin,Glow,Snow,slot);
        if(slot!=4&&slot!=7&&slot!=10&&slot!=5)Mat->SetScalarParameterValue(TEXT("Exposure"),1.f);
        if(i==last)for(int j=0;j<i;++j){
            if(j%12!=4&&j%12!=7&&!Parts[j].V.IsEmpty())Model->GetProcMeshSection(j)->bEnableCollision=true;
        }
        if(slot!=4&&slot!=7)blockFaces+=Part.Id.Num()/3;
        Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,Part.Climate,{},i==last&&slot!=4&&slot!=7);
        Model->SetMaterial(i,Mat);
    }
    Model->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("KEPLER_COOK faces=%d interior=%d"),blockFaces,concealed);
    // The battered outer service layer uses its own centimetre basis. Decorative
    // hardware must not create snagging collision on the torn airlock.
#if !PLATFORM_ANDROID && !(defined(PLATFORM_OHOS) && PLATFORM_OHOS)
    MountModel(this,TEXT("SiteScars"));
#endif
    MountModel(this,TEXT("SiteGroundBreach"));
    // Flight coordinates use the vessel axis. The local origin on the ruined
    // deck is (0, -4540, 190) cm in the same frame (Art/Ark.py).
    if(auto* jets=MountModel(this,TEXT("SiteRCS"))){
        const auto rest=DeckFrame();
        jets->SetRelativeLocationAndRotation(rest.TransformPosition(FVector(0,4540,-190)),rest.GetRotation());
        jets->SetCastShadow(!bSurveyOnly);
    }
    if(bSurveyOnly)MountModel(this,TEXT("SiteIcefall"));
    Shape(Cube,Beacon()+FVector(0,0,104),FVector(9,9,149),FLinearColor(.07f,.08f,.09f));
    auto* Signal=Shape(Cube,Beacon()+FVector(0,0,180),FVector(25,25,48),FLinearColor::White);
    auto* Light=UMaterialInstanceDynamic::Create(Glow,this);
    Light->SetVectorParameterValue(TEXT("Color"),FLinearColor(9,.64f,.04f));
    Signal->SetMaterial(0,Light);
    Lamp(Beacon()+FVector(0,0,165),FLinearColor(1,.26f,.045f),4400,430);
}

UProceduralMeshComponent* APPShip::MountModel(AActor* Vehicle,FString Name,int32 Suit,TArray<uint8> Data){
    const FLinearColor Paint[]={{.43f,.52f,.61f},{4.7f,5.2f,5.5f},{.55f,1.58f,2.15f},{7.f,1.48f,.13f},
        {4.f,.38f,.025f},{.78f,.91f,1.f},{.09f,.1f,.12f},{.22f,3.8f,5.f}};
    struct FBatch {TArray<FColor> Lighting;TArray<FVector> V,N;TArray<FVector2D> UV,Finish,RG,Blue;TArray<int32> Id;};
    FBatch Parts[12];
    const bool flight=Name==TEXT("ArkFlight")||Name==TEXT("SiteRelay");
    const bool tower=bSurveyOnly&&SurveyTiles.Num()>1&&Name.StartsWith(TEXT("SiteQuarter"));
    UMaterialInterface* facade=nullptr;
    const FRegistryPlane mark(false);
    int32 aligned=0;
    const bool IsArk=flight||Name.StartsWith(TEXT("Site"));
    const bool icefall=Name==TEXT("SiteIcefall");
    TMap<FVector2f,double> elevation;
    bool surveyed=false;
    const bool medical=Name==TEXT("SiteCradle")||Name==TEXT("SiteCleaner")||Name==TEXT("SiteRecline");
    const bool cabin=CabinSkin&&(medical||Name==TEXT("SiteCabin")||Name.StartsWith(TEXT("SiteBay0"))||
        Name==TEXT("SiteTerminalWall")||Name==TEXT("SiteSwitchboard")||Name==TEXT("SiteRailGate")||
        Name==TEXT("SiteIsolator")||Name==TEXT("SiteContactor")||Name==TEXT("SiteWard")||
        Name==TEXT("SiteMedic")||Name==TEXT("SiteGate")||Name==TEXT("SiteNursery"));
    {

        if(!Data.Num())FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Geometry")/(Name+TEXT(".meshbin"))));
        if(!Data.Num()||Data.Num()%40){
            UE_LOG(LogTemp,Error,TEXT("Exterior mesh missing %s"),*Name);return nullptr;
        }
        {
            TArray<uint8> lighting,roof;
            if(tower){
                if(ReadSurvey(Name+TEXT("Roof"),Data,roof,"PPROOF08",1)){
                    facade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prism/M_District.M_District"));
                }
                if(!facade)UE_LOG(LogTemp,Warning,TEXT("KEPLER_ROOF fallback %s"),*Name);
            }
            if(cabin&&(medical||Name==TEXT("SiteCabin")||Name.StartsWith(TEXT("SiteBay0"))||
                Name==TEXT("SiteTerminalWall")||Name==TEXT("SiteSwitchboard")||Name==TEXT("SiteRailGate"))){
                surveyed=ReadSurvey(Name+TEXT("Light"),Data,lighting,"PPLIGHT1",9);
                if(!surveyed){UE_LOG(LogTemp,Warning,TEXT("KEPLER_LIGHT missing or stale: %s"),*Name);}
                else{UE_LOG(LogTemp,Display,TEXT("KEPLER_LIGHT surveyed=%s"),*Name);}
            }
            FTransform Pose=FTransform::Identity;
            FPPIndexedSurface cache(Data.Num()/40,flight);
            for(int Offset=0;Offset<Data.Num();Offset+=40){
                uint32 Slot;float Coord[9];
                FMemory::Memcpy(&Slot,Data.GetData()+Offset,4);
                FMemory::Memcpy(Coord,Data.GetData()+Offset+4,36);
                if(Slot>=12)continue;
                // Two streams share the coating shader. Keep each opaque
                // panel at its exact coordinates. Snow and running lights
                // retain their own passes at every camera height.
                const bool plate=facade&&Slot!=4&&Slot!=5&&Slot!=7&&Slot!=10;
                const int32 part=plate?(roof[12+Offset/40]?0:1):int32(Slot);
                auto& Section=Parts[part];
                FVector P[3];
                for(int i=0;i<3;i++)P[i]=Pose.TransformPosition(FVector(Coord[3*i],Coord[3*i+1],Coord[3*i+2]));
                if(flight&&mark.Align(P,Slot))++aligned;
                if(icefall){
                    // Align once to the actual game surface. The negative
                    // provides the silhouette and the exact settled poses.
                    for(FVector& q:P){
                        const FVector2f xy(float(q.X),float(q.Y));
                        const double* floor=elevation.Find(xy);
                        if(!floor)floor=&elevation.Add(xy,Height(q.X,q.Y));
                        q.Z+=*floor;
                    }
                }
                const FVector Normal=FVector::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                if(Normal.IsNearlyZero())continue;
                for(int j=0;j<3;j++){
                    const FVector& Point=P[j];
                    if(!cache.Emit(int32(Slot)+(plate&&part?12:0),Point,Normal,Section.V,Section.N,Section.Id))continue;
                    if(plate){
                        const auto color=PanelColor(Slot);
                        Section.RG.Emplace(color.R,color.G);
                        Section.Blue.Emplace(color.B,0.);
                        Section.Finish.Emplace(PanelRough(Slot),PanelMetal(Slot));
                    }
                    if(surveyed){
                        const uint8* tap=lighting.GetData()+12+(Offset/40)*9+3*j;
                        Section.Lighting.Emplace(tap[0],tap[1],tap[2],255);
                    }
                    const FVector A=Normal.GetAbs();
                    Section.UV.Add((A.Z>.7?FVector2D(Point.X,Point.Y):FVector2D(A.X>A.Y?Point.Y:Point.X,-Point.Z))/(cabin?110.:IsArk?387.:92.));
                }
            }
            cache.Report(*Name);
        }
        UE_LOG(LogTemp,Display,TEXT("EXTERIOR %s faces=%d"),*Name,Data.Num()/40);
        if(flight)UE_LOG(LogTemp,Display,TEXT("KEPLER_STENCIL flight=%d"),aligned);
    }
    auto* Model=NewObject<UProceduralMeshComponent>(Vehicle);
    Vehicle->AddInstanceComponent(Model);Model->SetupAttachment(Vehicle->GetRootComponent());
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetCollisionResponseToAllChannels(ECR_Block);
    Model->SetLightingChannels(true,true,false);
    Model->bUseComplexAsSimpleCollision=true;
    Model->SetCastShadow(true);
    for(int i=0;i<12;i++){
        auto& Part=Parts[i];
        if(!Part.V.Num())continue;
        if(facade&&i<2){
            check(Part.V.Num()==Part.Finish.Num()&&Part.V.Num()==Part.Blue.Num());
            Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,Part.Finish,Part.RG,Part.Blue,{}, {},false);
            Model->SetMaterial(i,facade);
            continue;
        }
        if(icefall&&(i==2||i==11)){
            auto* glaze=UMaterialInstanceDynamic::Create(Ice,this);
            glaze->SetScalarParameterValue(TEXT("Slick"),i==2?.45f:.32f);
            Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,TArray<FColor>(),{},false);
            Model->SetMaterial(i,glaze);continue;
        }
        if(IsArk){
            if(medical&&Part.N.Num()>1)Polish(Part.V,Part.N);
            auto* Mat=cabin?Laminate(this,CabinSkin,Glow,i):Plating(this,HullSkin,Glow,Snow,i);
            if(surveyed&&i!=4&&i!=7&&i!=10){
                float fill=.36f;
#if PLATFORM_ANDROID || (defined(PLATFORM_OHOS) && PLATFORM_OHOS)
                fill=1.f;
#elif WITH_EDITOR
                if(FParse::Param(FCommandLine::Get(),TEXT("PPHandheld")))fill=1.f;
#endif
                Mat->SetScalarParameterValue(TEXT("LightSurvey"),fill);
            }
            Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,Part.Lighting,{},false);
            Model->SetMaterial(i,Mat);continue;
        }
        if(i>=8)continue;
        auto* Mat=UMaterialInstanceDynamic::Create((i==4||i==7)?Glow.Get():i==5?Snow.Get():Alloy.Get(),this);
        Mat->SetVectorParameterValue(TEXT("Color"),Paint[i]);
        Mat->SetScalarParameterValue(TEXT("Rough"),.88f);
        Mat->SetScalarParameterValue(TEXT("Metal"),.51f);
        if(Suit && i==3)Mat->SetVectorParameterValue(TEXT("Color"),Suit==1?FLinearColor(6,1.35f,.19f):Suit==2?FLinearColor(.15f,3.8f,2.2f):FLinearColor(.24f,1.7f,5));
        if(Suit && i==6)Mat->SetScalarParameterValue(TEXT("Rough"),.16f);
        Model->CreateMeshSection(i,Part.V,Part.Id,Part.N,Part.UV,TArray<FColor>(),{},false);
        Model->SetMaterial(i,Mat);
    }
    if(facade){
        SurveyBlocks.Add(Model);
        UE_LOG(LogTemp,Display,TEXT("KEPLER_ROOF %s detail=%d"),*Name,Parts[1].Id.Num()/3);
    }
    Model->RegisterComponent();return Model;
}
