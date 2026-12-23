
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PaperHUD.generated.h"

class UProgressBar;
class UTextBlock;
class UButton;
class UHealthComponent;

UCLASS()
class PAPERPRACTICE_API UPaperHUD : public UUserWidget
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable, Category = "HUD")
    void BindToHealthComponent(UHealthComponent* InHealth);

    UFUNCTION(BlueprintCallable, Category = "HUD")
    void SetCoins(int32 InCoins);

protected:

    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UFUNCTION()
    void HandleHealthChanged(float NewHealth, float MaxHealth);

    UFUNCTION()
    void HandleDied(AActor* DeadActor);

    UFUNCTION()
    void HandlePauseClicked();


    UPROPERTY(meta = (BindWidget), BlueprintReadOnly, Category = "HUD")
    TObjectPtr<UProgressBar> PB_Health;

    UPROPERTY(meta = (BindWidget), BlueprintReadOnly, Category = "HUD")
    TObjectPtr<UTextBlock> ScoreText;

    UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "HUD")
    TObjectPtr<UButton> PauseButton;

    UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "HUD")
    TObjectPtr<UTextBlock> TXT_HealthValue;


private:

    UPROPERTY(Transient)
    TObjectPtr<UHealthComponent> BoundHealth;
};
