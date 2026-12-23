
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BulletPoolComponent.generated.h"

class APaperBullet;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PAPERPRACTICE_API UBulletPoolComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UBulletPoolComponent();

    void InitializePool(
        TSubclassOf<APaperBullet> InBulletClass,
        int32 InitialSize
    );

    APaperBullet* GetBullet();

    void ReturnBullet(APaperBullet* Bullet);

private:

    UPROPERTY()
    TArray<TObjectPtr<APaperBullet>> Bullets;

    TSubclassOf<APaperBullet> BulletClass;

    void CreateBullet();

    bool bInitialized = false;
};
