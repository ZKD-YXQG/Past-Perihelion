// SPDX-License-Identifier: MIT
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PrismSourceTools.generated.h"

// Authoring only. Rebuild the Interchange pipeline from the recipe instead
// of serialising factory node names containing an absolute workstation path.
UCLASS()
class UPrismSourceTools : public UBlueprintFunctionLibrary {
    GENERATED_BODY()
public:
#if WITH_EDITOR
    UFUNCTION(BlueprintCallable,Category="Prism|Authoring")
    static bool UsePortableImport(class UTexture2D* Texture,const FString& Filename);
#endif
};
