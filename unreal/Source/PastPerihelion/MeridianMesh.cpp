// SPDX-License-Identifier: MIT
#include "MeridianStage.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Math/Float16.h"
#include "Serialization/MemoryReader.h"

namespace M11Art {
void CoastBatch::Send(Proc* mesh,bool shadows,bool update){
    if(!mesh)return;
    mesh->SetCastShadow(shadows);
    if(!P.Num()){mesh->ClearAllMeshSections();return;}
    if(update&&mesh->GetNumSections()&&mesh->GetProcMeshSection(0)->ProcVertexBuffer.Num()==P.Num()){
        mesh->UpdateMeshSection(0,P,N,Tile,Finish,Metal,{},Pigment,{});
    }else mesh->CreateMeshSection(0,P,Faces,N,Tile,Finish,Metal,{},Pigment,{},false);
}
void CoastBatch::Quad(V a,V b,V c,V d,float strength,float phase){
    int k=P.Num();P.Append({a,b,c,d});
    const FVector n=FVector::CrossProduct(c-a,b-a).GetSafeNormal();
    for(int i=0;i<4;++i){N.Add(n);Finish.Add({phase,strength});Pigment.Add(FColor::White);}
    Tile.Append({UV(0,0),UV(0,1),UV(1,1),UV(1,0)});
    Faces.Append({k,k+1,k+2,k,k+2,k+3});
}
bool Rig::Load(bool thermalOnly){
    TArray<uint8> blob;
    if(!FFileHelper::LoadFileToArray(blob,*(FPaths::ProjectContentDir()/TEXT("Geometry/Flotilla.m11"))))return false;
    if(blob.Num()<12||FMemory::Memcmp(blob.GetData(),"MRD11A01",8))return false;
    FMemoryReader reader(blob);
    reader.Seek(8);
    int32 count=0;reader<<count;
    if(count<=0||count>128)return false;
    for(int j=0;j<count;++j){
        if(reader.TotalSize()-reader.Tell()<52)return false;
        char name[33]={};float pivot[3];
        reader.Serialize(name,32);reader.Serialize(pivot,12);
        Part part;part.First=Points.Num();part.Begin=Indices.Num();part.Origin=V(pivot[0],pivot[1],pivot[2]);
        reader<<part.Num<<part.Faces;
        if(!name[0]||name[31]||part.Num<3||part.Num>600000||part.Faces<=0||part.Faces>2400000||part.Faces%3||
           reader.TotalSize()-reader.Tell()<int64(part.Num)*28+int64(part.Faces)*4||part.Origin.ContainsNaN())return false;
        const FName key(UTF8_TO_TCHAR(name));

        if(thermalOnly&&key!=TEXT("ZThermion")&&key!=TEXT("ZColdSide")){
            reader.Seek(reader.Tell()+int64(part.Num)*28+int64(part.Faces)*4);
            continue;
        }
        if(Library.Contains(key))return false;
        Library.Add(key,part);
        for(int32 i=0;i<part.Num;++i){
            float v[3];int16 n[3];uint8 c[4],coeff[2];FFloat16 uv[2];
            reader.Serialize(v,12);reader.Serialize(n,6);reader.Serialize(c,4);reader.Serialize(uv,4);reader.Serialize(coeff,2);
            V p(v[0],v[1],v[2]);
            if(p.ContainsNaN()||p.GetAbsMax()>400.f||!FMath::IsFinite(float(uv[0]))||!FMath::IsFinite(float(uv[1])))return false;
            Points.Add(p);
            Normals.Emplace(n[0]/32767.,n[1]/32767.,n[2]/32767.);
            Tint.Emplace(c[0],c[1],c[2],255);
            Tile.Emplace(float(uv[0]),float(uv[1]));
            Coat.Emplace(c[3],coeff[0]/255.);
            Metal.Emplace(coeff[1]/255.,0.);
        }
        Indices.AddUninitialized(part.Faces);
        reader.Serialize(Indices.GetData()+part.Begin,part.Faces*sizeof(int32));
        for(int i=part.Begin;i<Indices.Num();++i)if(Indices[i]<0||Indices[i]>=part.Num)return false;
    }
    if(thermalOnly&&Library.Num()!=2)return false;
    UE_LOG(LogTemp,Display,TEXT("MERIDIAN_MESH sections=%d faces=%d"),Library.Num(),Indices.Num()/3);
    return reader.AtEnd()&&!reader.IsError();
}
V Rig::Socket(const TCHAR* key)const{
    const auto* part=Library.Find(FName(key));
    return part?part->Origin:V::ZeroVector;
}
void Rig::Stamp(CoastBatch& out,const TCHAR* key,V at,Rot face,V scale,float shade)const{
    const Part* part=Library.Find(FName(key));
    if(!part){UE_LOG(LogTemp,Error,TEXT("MERIDIAN_MESH_MISSING %s"),key);return;}
    const FQuat turn=face.Quaternion();
    const int32 start=out.P.Num();
    const V inv=V::OneVector/scale;
    const bool stretch=!FMath::IsNearlyEqual(scale.GetMax(),scale.GetMin(),.00001);
    for(int j=part->First;j<part->First+part->Num;++j){
        out.P.Add((at+turn.RotateVector(Points[j]*scale))*100.);
        out.N.Add(turn.RotateVector(stretch?(Normals[j]*inv).GetSafeNormal():Normals[j]));
        out.Tile.Add(Tile[j]);out.Finish.Add(Coat[j]);out.Metal.Add(Metal[j]);
        FColor c=Tint[j];
        if(shade!=1.f){
            c.R=uint8(FMath::Min(255.f,c.R*shade));c.G=uint8(FMath::Min(255.f,c.G*shade));c.B=uint8(FMath::Min(255.f,c.B*shade));
        }
        out.Pigment.Add(c);
    }
    const int offset=out.Faces.AddUninitialized(part->Faces);
    for(int j=0;j<part->Faces;++j)out.Faces[offset+j]=start+Indices[part->Begin+j];
}
} // namespace M11Art

FMeridianStage::Proc* FMeridianStage::Place(AActor* parent,const TCHAR* key,V at,Rot rotation,V scale,bool shadow){
    M11Art::CoastBatch shape;Models.Stamp(shape,key);
    Proc* mesh=Q.Triangles(parent,Paint);
    mesh->SetRelativeTransform(FTransform(rotation,at*100.,scale));
    shape.Send(mesh,shadow);
    return mesh;
}
