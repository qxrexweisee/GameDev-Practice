
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PaperGameMode.generated.h"

UCLASS()
class PAPERPRACTICE_API APaperGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    APaperGameMode();

    UFUNCTION(BlueprintCallable, Category = "Game")
    void HandleHeroDeath();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "Game")
    float RestartDelay = 1.5f;
};
