
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PaperPlayerController.generated.h"

class UPaperHUD;
class APaperHero;

UCLASS()
class PAPERPRACTICE_API APaperPlayerController : public APlayerController
{
    GENERATED_BODY()

public:

    APaperPlayerController();
    virtual void SetupInputComponent() override;
    UPaperHUD* GetHUDWidget() const
    {
        return HUDWidget;
    }

    // Связывает HUD с персонажем
    void TryBindHero(APaperHero* Hero);

    UFUNCTION(BlueprintCallable, Category = "UI")
    void TogglePause();

protected:

    virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UPaperHUD> HUDClass;

    UPROPERTY(Transient)
    TObjectPtr<UPaperHUD> HUDWidget;
};
