
#include "PaperHUD.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "HealthComponent.h"
#include "GameFramework/PlayerController.h"
#include "PaperPlayerController.h"

void UPaperHUD::NativeConstruct()
{
    Super::NativeConstruct();

    if (PauseButton)
    {
        PauseButton->OnClicked.AddUniqueDynamic(
            this, &UPaperHUD::HandlePauseClicked);
    }

    SetCoins(0);
}

void UPaperHUD::NativeDestruct()
{
    if (PauseButton)
    {
        PauseButton->OnClicked.RemoveDynamic(
            this, &UPaperHUD::HandlePauseClicked);
    }

    BindToHealthComponent(nullptr);

    Super::NativeDestruct();
}

void UPaperHUD::BindToHealthComponent(
    UHealthComponent* InHealth)
{
    if (BoundHealth)
    {
        BoundHealth->OnHealthChanged.RemoveDynamic(
            this, &UPaperHUD::HandleHealthChanged);

        BoundHealth->OnDied.RemoveDynamic(
            this, &UPaperHUD::HandleDied);
    }

    BoundHealth = InHealth;

    if (BoundHealth)
    {
        BoundHealth->OnHealthChanged.AddUniqueDynamic(
            this, &UPaperHUD::HandleHealthChanged);

        BoundHealth->OnDied.AddUniqueDynamic(
            this, &UPaperHUD::HandleDied);

        HandleHealthChanged(
            BoundHealth->GetCurrentHealth(),
            BoundHealth->GetMaxHealth());
    }
}

void UPaperHUD::HandleHealthChanged(
    float NewHealth, float MaxHealth)
{
    const float Percent = MaxHealth > 0.f
        ? FMath::Clamp(NewHealth / MaxHealth, 0.f, 1.f)
        : 0.f;

    if (PB_Health)
    {
        PB_Health->SetPercent(Percent);

        PB_Health->SetFillColorAndOpacity(
            FLinearColor::LerpUsingHSV(
                FLinearColor::Red,
                FLinearColor::Green,
                Percent));
    }

    if (TXT_HealthValue)
    {
        TXT_HealthValue->SetText(
            FText::FromString(FString::Printf(
                TEXT("%d / %d"),
                FMath::RoundToInt(NewHealth),
                FMath::RoundToInt(MaxHealth))));
    }
}

void UPaperHUD::HandleDied(AActor* DeadActor)
{
    if (PB_Health)
    {
        PB_Health->SetPercent(0.f);
    }

    if (TXT_HealthValue)
    {
        TXT_HealthValue->SetText(
            FText::FromString(TEXT("DEAD")));
    }
}

void UPaperHUD::SetCoins(int32 InCoins)
{
    if (ScoreText)
    {
        ScoreText->SetText(
            FText::FromString(FString::Printf(
                TEXT("Score: %d"), InCoins)));
    }
}


void UPaperHUD::HandlePauseClicked()
{
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (APaperPlayerController* PaperPC =
            Cast<APaperPlayerController>(PC))
        {
            PaperPC->TogglePause();
        }
    }
}

