#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AcademyWorkshop.generated.h"

UCLASS()
class UAcademyWorkshop : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Workshop")
 static bool ImportSection(const FString& Section);
 UFUNCTION(BlueprintCallable,Category="Workshop")
 static AActor* PlaceAssembly(UWorld* World,UStaticMesh* Mesh);
};
