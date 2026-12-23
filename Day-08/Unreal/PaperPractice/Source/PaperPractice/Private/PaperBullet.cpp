
#include "PaperBullet.h"

#include "Components/SphereComponent.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "HealthComponent.h"
#include "PaperEnemy.h"
#include "BulletPoolComponent.h"
#include "TimerManager.h"
#include "PaperHero.h"

APaperBullet::APaperBullet()
{
    PrimaryActorTick.bCanEverTick = false;

    Collision = CreateDefaultSubobject<USphereComponent>(
        TEXT("Collision"));

    RootComponent = Collision;

    Collision->InitSphereRadius(12.f);
    Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Collision->SetCollisionObjectType(ECC_WorldDynamic);
    Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
    Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Collision->SetGenerateOverlapEvents(true);

    Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(
        TEXT("Sprite"));

    Sprite->SetupAttachment(RootComponent);
    Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ProjectileMovement =
        CreateDefaultSubobject<UProjectileMovementComponent>(
            TEXT("ProjectileMovement"));

    ProjectileMovement->SetUpdatedComponent(Collision);
    ProjectileMovement->InitialSpeed = 1200.f;
    ProjectileMovement->MaxSpeed = 1200.f;
    ProjectileMovement->ProjectileGravityScale = 0.f;
    ProjectileMovement->bRotationFollowsVelocity = false;
    ProjectileMovement->bShouldBounce = false;

    Collision->OnComponentBeginOverlap.AddDynamic(
        this,
        &APaperBullet::HandleOverlap);
}

void APaperBullet::BeginPlay()
{
    Super::BeginPlay();

    if (Sprite && BulletSprite)
    {
        Sprite->SetSprite(BulletSprite);
    }

    DeactivateBullet();
}

void APaperBullet::SetPool(UBulletPoolComponent* Pool)
{
    BulletPool = Pool;
}

bool APaperBullet::IsActive() const
{
    return bActive;
}

void APaperBullet::ActivateBullet(
    const FVector& Location,
    const FVector& Direction,
    AActor* BulletOwner)
{
    if (bActive)
    {
        return;
    }

    bActive = true;

    SetOwner(BulletOwner);

    SetActorLocation(Location);
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);

    Collision->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly);

    ProjectileMovement->Velocity =
        Direction.GetSafeNormal() * ProjectileMovement->InitialSpeed;

    ProjectileMovement->Activate(true);

    SetActorTickEnabled(true);

    GetWorldTimerManager().SetTimer(
        LifeTimer,
        this,
        &APaperBullet::ReturnToPool,
        LifeTime,
        false
    );
}

void APaperBullet::DeactivateBullet()
{
    bActive = false;

    GetWorldTimerManager().ClearTimer(LifeTimer);

    if (ProjectileMovement)
    {
        ProjectileMovement->StopMovementImmediately();
        ProjectileMovement->Deactivate();
    }

    if (Collision)
    {
        Collision->SetCollisionEnabled(
            ECollisionEnabled::NoCollision);
    }

    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    SetActorTickEnabled(false);
}

void APaperBullet::HandleOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (!bActive || !IsValid(OtherActor) || OtherActor == GetOwner())
    {
        return;
    }

    APaperEnemy* Enemy = Cast<APaperEnemy>(OtherActor);

    if (!Enemy)
    {
        return;
    }

    UHealthComponent* EnemyHealth =
        Enemy->FindComponentByClass<UHealthComponent>();

    if (EnemyHealth && EnemyHealth->IsAlive())
    {
        EnemyHealth->ApplyDamage(Damage);

        if (APaperHero* Hero = Cast<APaperHero>(GetOwner()))
        {
            Hero->OnBulletHitEnemy();
        }

        UE_LOG(LogTemp, Warning,
            TEXT("POOL BULLET DAMAGE: %f"), Damage);
    }

    ReturnToPool();
}

void APaperBullet::ReturnToPool()
{
    if (!bActive)
    {
        return;
    }

    if (BulletPool)
    {
        BulletPool->ReturnBullet(this);
    }
    else
    {
        DeactivateBullet();
    }
}
