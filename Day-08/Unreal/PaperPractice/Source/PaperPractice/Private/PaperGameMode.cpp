
#include "PaperGameMode.h"

#include "Kismet/GameplayStatics.h"
#include "PaperHero.h"
#include "PaperPlayerController.h"
#include "TimerManager.h"

APaperGameMode::APaperGameMode()
{
    DefaultPawnClass = APaperHero::StaticClass();
    PlayerControllerClass = APaperPlayerController::StaticClass();
}

void APaperGameMode::HandleHeroDeath()
{
    UE_LOG(LogTemp, Warning,
        TEXT("HANDLE HERO DEATH: TIMER STARTED"));

    FTimerHandle RestartTimer;

    GetWorldTimerManager().SetTimer(
        RestartTimer,
        [this]()
        {
            UE_LOG(LogTemp, Warning,
                TEXT("RESTART TIMER FIRED"));

            const FString LevelName =
                UGameplayStatics::GetCurrentLevelName(this, true);

            UE_LOG(LogTemp, Warning,
                TEXT("RESTARTING LEVEL: %s"),
                *LevelName);

            UGameplayStatics::OpenLevel(
                this,
                FName(*LevelName)
            );
        },
        RestartDelay,
        false
    );
}
