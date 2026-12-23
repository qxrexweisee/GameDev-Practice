
#include "PaperPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "PaperHUD.h"
#include "PaperHero.h"
#include "InputCoreTypes.h"

APaperPlayerController::APaperPlayerController()
{
    bShowMouseCursor = false;
}

void APaperPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // Обычный режим управления игрой
    SetInputMode(FInputModeGameOnly());

    // Создаём HUD
    if (HUDClass)
    {
        HUDWidget = CreateWidget<UPaperHUD>(
            this, HUDClass);

        if (HUDWidget)
        {
            HUDWidget->AddToViewport(0);
        }

        // Пробуем подключить персонажа
        TryBindHero(Cast<APaperHero>(GetPawn()));
    }
}

void APaperPlayerController::TryBindHero(APaperHero* Hero)
{
    if (!HUDWidget || !Hero)
    {
        return;
    }

    HUDWidget->BindToHealthComponent(
        Hero->GetHealthComponent());

    HUDWidget->SetCoins(
        Hero->GetCoins());
}

void APaperPlayerController::TogglePause()
{
    const bool bPaused = !IsPaused();

    SetPause(bPaused);

    if (bPaused)
    {
        FInputModeGameAndUI Mode;

        if (HUDWidget)
        {
            Mode.SetWidgetToFocus(
                HUDWidget->TakeWidget());
        }

        Mode.SetLockMouseToViewportBehavior(
            EMouseLockMode::DoNotLock);

        SetInputMode(Mode);
        bShowMouseCursor = true;
    }
    else
    {
        SetInputMode(FInputModeGameOnly());
        bShowMouseCursor = false;
    }
}


void APaperPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    FInputKeyBinding& PauseBinding =
        InputComponent->BindKey(
            EKeys::P,
            IE_Pressed,
            this,
            &APaperPlayerController::TogglePause
        );

    PauseBinding.bExecuteWhenPaused = true;
}
