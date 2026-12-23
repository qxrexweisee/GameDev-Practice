
#include "BulletPoolComponent.h"

#include "PaperBullet.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"


UBulletPoolComponent::UBulletPoolComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UBulletPoolComponent::InitializePool(
    TSubclassOf<APaperBullet> InBulletClass,
    int32 InitialSize)
{
    if (bInitialized || !InBulletClass)
    {
        return;
    }

    BulletClass = InBulletClass;

    for (int32 i = 0; i < InitialSize; i++)
    {
        CreateBullet();
    }

    bInitialized = true;

    UE_LOG(LogTemp, Warning,
        TEXT("BULLET POOL INITIALIZED: %d"),
        Bullets.Num());
}

void UBulletPoolComponent::CreateBullet()
{
    if (!GetWorld() || !BulletClass)
    {
        return;
    }

    FActorSpawnParameters SpawnParams;

    SpawnParams.Owner = GetOwner();
    SpawnParams.Instigator = Cast<APawn>(GetOwner());

    APaperBullet* Bullet = GetWorld()->SpawnActor<APaperBullet>(
        BulletClass,
        FTransform::Identity,
        SpawnParams
    );

    if (!Bullet)
    {
        return;
    }

    Bullet->SetPool(this);
    Bullet->DeactivateBullet();

    Bullets.Add(Bullet);
}

APaperBullet* UBulletPoolComponent::GetBullet()
{
    for (APaperBullet* Bullet : Bullets)
    {
        if (IsValid(Bullet) && !Bullet->IsActive())
        {
            return Bullet;
        }
    }

    UE_LOG(LogTemp, Warning,
        TEXT("BULLET POOL EXPANDED"));

    CreateBullet();

    if (Bullets.Num() > 0)
    {
        return Bullets.Last();
    }

    return nullptr;
}

void UBulletPoolComponent::ReturnBullet(APaperBullet* Bullet)
{
    if (!IsValid(Bullet))
    {
        return;
    }

    Bullet->DeactivateBullet();
}
