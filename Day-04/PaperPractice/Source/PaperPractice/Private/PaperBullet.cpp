
#include "PaperBullet.h"

#include "Components/SphereComponent.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "HealthComponent.h"
#include "PaperEnemy.h"

APaperBullet::APaperBullet()
{
    PrimaryActorTick.bCanEverTick = false;

    // Collision
    Collision = CreateDefaultSubobject<USphereComponent>(
        TEXT("Collision"));

    RootComponent = Collision;

    Collision->InitSphereRadius(12.f);

    Collision->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly);

    Collision->SetCollisionObjectType(
        ECC_WorldDynamic);

    Collision->SetCollisionResponseToAllChannels(
        ECR_Ignore);

    Collision->SetCollisionResponseToChannel(
        ECC_Pawn,
        ECR_Overlap);

    Collision->SetGenerateOverlapEvents(true);

    // Sprite
    Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(
        TEXT("Sprite"));

    Sprite->SetupAttachment(RootComponent);

    Sprite->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);

    // Projectile movement
    ProjectileMovement =
        CreateDefaultSubobject<UProjectileMovementComponent>(
            TEXT("ProjectileMovement"));

    ProjectileMovement->SetUpdatedComponent(Collision);

    ProjectileMovement->InitialSpeed = 1200.f;
    ProjectileMovement->MaxSpeed = 1200.f;
    ProjectileMovement->ProjectileGravityScale = 0.f;

    ProjectileMovement->bRotationFollowsVelocity = false;
    ProjectileMovement->bShouldBounce = false;

    InitialLifeSpan = 3.f;

    // Overlap
    Collision->OnComponentBeginOverlap.AddDynamic(
        this,
        &APaperBullet::HandleOverlap);
}

void APaperBullet::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Warning,
        TEXT("BULLET CLASS: %s"), *GetClass()->GetName());

    UE_LOG(LogTemp, Warning,
        TEXT("SPRITE COMPONENT: %s"),
        IsValid(Sprite) ? TEXT("VALID") : TEXT("NULL"));

    UE_LOG(LogTemp, Warning,
        TEXT("BULLET SPRITE ASSET: %s"),
        IsValid(BulletSprite) ? TEXT("VALID") : TEXT("NULL"));

    if (IsValid(Sprite) && IsValid(BulletSprite))
    {
        Sprite->SetSprite(BulletSprite);
        Sprite->SetVisibility(true);

        UE_LOG(LogTemp, Warning, TEXT("SPRITE SUCCESSFULLY SET"));
    }

    if (Collision && GetOwner())
    {
        Collision->IgnoreActorWhenMoving(GetOwner(), true);
    }
}



void APaperBullet::HandleOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    UE_LOG(LogTemp, Warning,
        TEXT("BULLET OVERLAP WITH: %s"),
        *GetNameSafe(OtherActor));

    if (!IsValid(OtherActor) || OtherActor == GetOwner())
    {
        return;
    }

    APaperEnemy* Enemy = Cast<APaperEnemy>(OtherActor);

    if (!Enemy)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("OVERLAP ACTOR IS NOT PAPER ENEMY"));
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("ENEMY FOUND!"));

    UHealthComponent* EnemyHealth =
        Enemy->FindComponentByClass<UHealthComponent>();

    if (!EnemyHealth)
    {
        UE_LOG(LogTemp, Error,
            TEXT("ENEMY HEALTH COMPONENT NOT FOUND!"));
        Destroy();
        return;
    }

    EnemyHealth->ApplyDamage(Damage);

    UE_LOG(LogTemp, Warning,
        TEXT("BULLET DAMAGE APPLIED: %f"), Damage);

    Destroy();
}

