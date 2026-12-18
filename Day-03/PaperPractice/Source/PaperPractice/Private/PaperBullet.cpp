
#include "PaperBullet.h"
#include "Components/SceneComponent.h"

APaperBullet::APaperBullet()
{
    PrimaryActorTick.bCanEverTick = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(
        TEXT("Root")
    );
}
