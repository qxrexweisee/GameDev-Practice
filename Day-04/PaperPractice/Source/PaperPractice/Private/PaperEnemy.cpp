
#include "PaperEnemy.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "PaperHero.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"

APaperEnemy::APaperEnemy()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(28.f, 50.f);

    Flipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(
        TEXT("Flipbook"));

    Flipbook->SetupAttachment(GetCapsuleComponent());

    Flipbook->SetRelativeLocation(FVector(0.f, 0.f, -50.f));

    Health = CreateDefaultSubobject<UHealthComponent>(
        TEXT("Health"));

    GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;
    GetCharacterMovement()->bOrientRotationToMovement = false;
}

void APaperEnemy::BeginPlay()
{
    Super::BeginPlay();

    StartLocation = GetActorLocation();

    GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;

    if (Flipbook && Anims.Run)
    {
        Flipbook->SetFlipbook(Anims.Run);
        Flipbook->SetLooping(true);
        Flipbook->Play();
    }

    if (Health)
    {
        Health->OnHealthChanged.AddDynamic(
            this, &APaperEnemy::HandleDamaged);

        Health->OnDied.AddDynamic(
            this, &APaperEnemy::HandleDied);
    }
    
}


void APaperEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Таймер контактного урона
    if (CooldownLeft > 0.f)
    {
        CooldownLeft -= DeltaSeconds;
    }

    if (bIsDead || !Health || !Health->IsAlive())
    {
        return;
    }

    // Проверяем расстояние до игрока
    APaperHero* Hero = Cast<APaperHero>(
        UGameplayStatics::GetPlayerCharacter(this, 0)
    );

    if (Hero && CooldownLeft <= 0.f)
    {
        const float Distance = FMath::Abs(
            GetActorLocation().X -
            Hero->GetActorLocation().X
        );

        const float HeightDifference = FMath::Abs(
            GetActorLocation().Z - Hero->GetActorLocation().Z
        );

        if (Distance <= 75.f && HeightDifference <= 100.f)
        {
            if (UHealthComponent* HeroHealth =
                Hero->FindComponentByClass<UHealthComponent>())
            {
                HeroHealth->ApplyDamage(ContactDamage);
                CooldownLeft = DamageCooldown;

                UE_LOG(LogTemp, Warning,
                    TEXT("ENEMY DAMAGE: %f"), ContactDamage);
            }
        }
    }

    // Патрулирование
    const float Offset =
        GetActorLocation().X - StartLocation.X;

    if (bGoingRight && Offset >= PatrolDistance)
    {
        bGoingRight = false;
    }
    else if (!bGoingRight && Offset <= 0.f)
    {
        bGoingRight = true;
    }

    AddMovementInput(
        FVector::ForwardVector,
        bGoingRight ? 1.f : -1.f
    );

    if (Flipbook)
    {
        Flipbook->SetRelativeRotation(
            FRotator(0.f, bGoingRight ? 0.f : 180.f, 0.f)
        );
    }
}



void APaperEnemy::HandleCapsuleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    UE_LOG(LogTemp, Warning,
        TEXT("ENEMY CAPSULE OVERLAP: %s"),
        *GetNameSafe(OtherActor));

    if (bIsDead || CooldownLeft > 0.f)
    {
        return;
    }

    APaperHero* Hero = Cast<APaperHero>(OtherActor);

    if (!Hero)
    {
        return;
    }

    UHealthComponent* HeroHealth =
        Hero->FindComponentByClass<UHealthComponent>();

    if (!HeroHealth)
    {
        UE_LOG(LogTemp, Error, TEXT("HEALTH NOT FOUND"));
        return;
    }

    HeroHealth->ApplyDamage(ContactDamage);
    CooldownLeft = DamageCooldown;

    UE_LOG(LogTemp, Warning, TEXT("DAMAGE APPLIED"));
}

//void APaperEnemy::NotifyActorBeginOverlap(AActor* OtherActor)
//{
//    Super::NotifyActorBeginOverlap(OtherActor);
//
//    if (bIsDead || CooldownLeft > 0.f)
//    {
//        return;
//    }
//
//    if (APaperHero* Hero = Cast<APaperHero>(OtherActor))
//    {
//        if (UHealthComponent* HeroHealth =
//            Hero->FindComponentByClass<UHealthComponent>())
//        {
//            HeroHealth->ApplyDamage(ContactDamage);
//            CooldownLeft = DamageCooldown;
//        }
//    }
//}

void APaperEnemy::HandleDamaged(
    float NewHealth,
    float MaxHealth)
{
    if (bIsDead || NewHealth <= 0.f)
    {
        return;
    }

    // Эффект попадания
    if (HitEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this,
            HitEffect,
            GetActorLocation(),
            FRotator::ZeroRotator,
            FVector(1.f),
            true
        );
    }

    if (Anims.Hit && Flipbook)
    {
        Flipbook->Stop();
        Flipbook->SetFlipbook(Anims.Hit);
        Flipbook->SetLooping(false);
        Flipbook->PlayFromStart();

        GetWorldTimerManager().SetTimer(
            HitTimer,
            [this]()
            {
                if (!bIsDead && Anims.Run && Flipbook)
                {
                    Flipbook->SetFlipbook(Anims.Run);
                    Flipbook->SetLooping(true);
                    Flipbook->Play();
                }
            },
            0.2f,
            false
        );
    }

    if (HitSound)
    {
        UGameplayStatics::SpawnSoundAtLocation(
            this, HitSound, GetActorLocation());
    }
}

void APaperEnemy::HandleDied(AActor* DeadActor)
{
    if (bIsDead)
    {
        return;
    }

    bIsDead = true;

    GetWorldTimerManager().ClearTimer(HitTimer);

    GetCharacterMovement()->DisableMovement();

    GetCapsuleComponent()->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);

    if (Flipbook && Anims.Death)
    {
        Flipbook->Stop();
        Flipbook->SetFlipbook(Anims.Death);
        Flipbook->SetLooping(false);
        Flipbook->PlayFromStart();
    }

    if (DeathEffect)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            this,
            DeathEffect,
            GetActorLocation(),
            FRotator::ZeroRotator,
            FVector(1.f),
            true
        );
    }

    if (DeathSound)
    {
        UGameplayStatics::SpawnSoundAtLocation(
            this, DeathSound, GetActorLocation());
    }

    SetLifeSpan(1.2f);
}
