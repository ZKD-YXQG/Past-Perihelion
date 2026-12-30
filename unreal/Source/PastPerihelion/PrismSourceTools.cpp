// SPDX-License-Identifier: MIT
#include "PrismSourceTools.h"
#if WITH_EDITOR
#include "Engine/Texture2D.h"
#include "EditorFramework/AssetImportData.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
bool UPrismSourceTools::UsePortableImport(UTexture2D* Texture,const FString& Filename){
    if(!IsRunningCommandlet()||!FParse::Param(FCommandLine::Get(),TEXT("RiftAuthor")))return false;
    if(!Texture)return false;
    const bool meridian=Texture->GetPathName().StartsWith(TEXT("/Game/Prism/T_M11_"));
    const bool zenith=Texture->GetPathName().StartsWith(TEXT("/Game/Prism/T_Z12_"));
    if(!meridian&&!zenith&&!Texture->GetPathName().StartsWith(TEXT("/Game/Prism/T_P7_")))return false;
    const FString file=FPaths::ConvertRelativePathToFull(Filename);
    const FString bank=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(zenith?TEXT("ZenithIn"):meridian?TEXT("MeridianIn"):TEXT("PrismIn")));
    if(!FPaths::FileExists(file)||FPaths::GetBaseFilename(file)!=Texture->GetName()||!FPaths::IsUnderDirectory(file,bank))return false;
    Texture->Modify();
    auto* data=NewObject<UAssetImportData>(Texture);
    data->Update(file);
    Texture->AssetImportData=data;
    return true;
}
#endif
