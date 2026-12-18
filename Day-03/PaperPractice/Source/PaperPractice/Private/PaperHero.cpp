
#include "PaperHero.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HealthComponent.h"
#include "InputActionValue.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "HeroStats.h"
#include "PaperBullet.h"

APaperHero::APaperHero()
{
    PrimaryActorTick.bCanEverTick = true;

    // Размер капсулы персонажа
    GetCapsuleComponent()->InitCapsuleSize(30.f, 60.f);

    // Настройка движения
    UCharacterMovementComponent* Move = GetCharacterMovement();

    Move->bConstrainToPlane = true;
    Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));

    Move->MaxWalkSpeed = 600.f;
    Move->JumpZVelocity = 900.f;
    Move->AirControl = 0.6f;
    Move->GravityScale = 1.75f;

    bUseControllerRotationYaw = false;

    GetCapsuleComponent()->SetGenerateOverlapEvents(true);

    // Flipbook персонажа
    Flipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(
        TEXT("Flipbook"));

    Flipbook->SetupAttachment(RootComponent);

    Flipbook->SetRelativeLocation(
        FVector(0.f, 0.f, -60.f));

    Flipbook->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);

    Flipbook->SetCastShadow(false);

    // Камера
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(
        TEXT("CameraBoom"));

    CameraBoom->SetupAttachment(RootComponent);

    CameraBoom->TargetArmLength = 1000.f;
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bUsePawnControlRotation = false;

    CameraBoom->SetRelativeRotation(
        FRotator(0.f, -90.f, 0.f));

    SideViewCamera = CreateDefaultSubobject<UCameraComponent>(
        TEXT("SideViewCamera"));

    SideViewCamera->SetupAttachment(CameraBoom);

    SideViewCamera->ProjectionMode =
        ECameraProjectionMode::Orthographic;

    SideViewCamera->OrthoWidth = 2048.f;
    SideViewCamera->bUsePawnControlRotation = false;

    // Здоровье
    Health = CreateDefaultSubobject<UHealthComponent>(
        TEXT("Health"));
}

void APaperHero::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    if (Flipbook && IdleFlipbook)
    {
        Flipbook->SetFlipbook(IdleFlipbook);
        CurrentFlipbook = IdleFlipbook;
    }
}

void APaperHero::BeginPlay()
{
    Super::BeginPlay();

    // Создание объекта статистики персонажа
    Stats = NewObject<UHeroStats>(
        this,
        UHeroStats::StaticClass()
    );

    if (IsValid(Stats))
    {
        UE_LOG(LogTemp, Log,
            TEXT("HeroStats successfully created! Level: %d, XP: %d"),
            Stats->Level,
            Stats->Experience
        );
    }

    // Создание актора в игровом мире
    if (BulletClass)
    {
        FActorSpawnParameters Params;

        Params.Owner = this;

        Params.SpawnCollisionHandlingOverride =
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        FTransform SpawnTransform = GetActorTransform();

        APaperBullet* Bullet = GetWorld()->SpawnActor<APaperBullet>(
            BulletClass,
            SpawnTransform,
            Params
        );

        if (Bullet)
        {
            UE_LOG(LogTemp, Log, TEXT("PaperBullet successfully spawned!"));
        }
    }

    // Подключение системы здоровья
    if (Health)
    {
        Health->OnHealthChanged.AddDynamic(
            this, &APaperHero::HandleHealthChanged);

        Health->OnDied.AddDynamic(
            this, &APaperHero::HandleDied);
    }

    ApplyDefaultMappingContext();

    PlayFlipbook(IdleFlipbook, true);
}

void APaperHero::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    ApplyDefaultMappingContext();
}

void APaperHero::ApplyDefaultMappingContext()
{
    if (!DefaultContext)
    {
        return;
    }

    APlayerController* PC =
        Cast<APlayerController>(GetController());

    if (!PC)
    {
        return;
    }

    ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();

    if (!LocalPlayer)
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* Subsystem =
        ULocalPlayer::GetSubsystem<
        UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);

    if (Subsystem)
    {
        Subsystem->AddMappingContext(DefaultContext, 0);
    }
}

void APaperHero::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    UEnhancedInputComponent* Input =
        Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (Input)
    {
        Input->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &APaperHero::Move);

        Input->BindAction(
            JumpAction,
            ETriggerEvent::Started,
            this,
            &APaperHero::StartJump);

        Input->BindAction(
            JumpAction,
            ETriggerEvent::Completed,
            this,
            &APaperHero::StopJump);
    }
}

void APaperHero::Move(const FInputActionValue& Value)
{
    if (bIsDead)
    {
        return;
    }

    const FVector2D Axis =
        Value.Get<FVector2D>();

    if (FMath::IsNearlyZero(Axis.X))
    {
        return;
    }

    AddMovementInput(
        FVector::ForwardVector,
        Axis.X);

    UpdateFacing(Axis.X);
}

void APaperHero::StartJump()
{
    if (bIsDead || !CanJump())
    {
        return;
    }

    Jump();
}

void APaperHero::StopJump()
{
    StopJumping();
}

void APaperHero::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UpdateAnimationState();
}

void APaperHero::UpdateAnimationState()
{
    if (bIsDead)
    {
        return;
    }

    const UCharacterMovementComponent* Move =
        GetCharacterMovement();

    const bool bFalling = Move->IsFalling();

    const float Speed = GetVelocity().Size2D();

    UPaperFlipbook* Desired = IdleFlipbook;

    // Прыжок и падение
    if (bFalling)
    {
        Desired = GetVelocity().Z > 0.f
            ? JumpFlipbook
            : FallFlipbook;
    }
    // Бег
    else if (Speed > 10.f)
    {
        Desired = RunFlipbook;
    }

    // Смена анимации
    if (Desired && Desired != CurrentFlipbook)
    {
        PlayFlipbook(Desired, !bFalling);
    }

    // Скорость воспроизведения анимации
    if (!bFalling && Flipbook)
    {
        Flipbook->SetPlayRate(
            Speed > 10.f
            ? FMath::Clamp(Speed / 600.f, 0.6f, 1.6f)
            : 1.f);
    }
}

void APaperHero::PlayFlipbook(
    UPaperFlipbook* NewFlipbook,
    bool bLoop)
{
    if (!NewFlipbook || !Flipbook)
    {
        return;
    }

    CurrentFlipbook = NewFlipbook;

    Flipbook->Stop();
    Flipbook->SetFlipbook(NewFlipbook);
    Flipbook->SetLooping(bLoop);
    Flipbook->PlayFromStart();
}

void APaperHero::UpdateFacing(float Horizontal)
{
    if (FMath::IsNearlyZero(Horizontal) || !Flipbook)
    {
        return;
    }

    const bool bGoingRight = Horizontal > 0.f;

    Flipbook->SetRelativeRotation(
        FRotator(
            0.f,
            bGoingRight ? 0.f : 180.f,
            0.f
        )
    );
}

void APaperHero::AddCoins(int32 Amount)
{
    Coins += Amount;
}

void APaperHero::HandleHealthChanged(
    float NewHealth,
    float MaxHealth)
{
    // Позже подключим отображение здоровья в HUD.
}

void APaperHero::HandleDied(AActor* DeadActor)
{
    if (bIsDead)
    {
        return;
    }

    bIsDead = true;

    DisableInput(
        Cast<APlayerController>(GetController()));

    GetCharacterMovement()->DisableMovement();

    PlayFlipbook(DeathFlipbook, false);
}
