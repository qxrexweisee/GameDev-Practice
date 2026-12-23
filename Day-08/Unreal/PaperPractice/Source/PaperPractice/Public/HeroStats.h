
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "HeroStats.generated.h"

UCLASS()
class PAPERPRACTICE_API UHeroStats : public UObject
{
    GENERATED_BODY()

public:

    UPROPERTY()
    int32 Level = 1;

    UPROPERTY()
    int32 Experience = 0;

    UFUNCTION()
    void AddExperience(int32 Amount);
};
