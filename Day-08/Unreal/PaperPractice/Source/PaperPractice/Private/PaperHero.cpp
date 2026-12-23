
#include "PaperHero.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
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
#include "PaperPlayerController.h"
#include "PaperHUD.h"
#include "PaperGameMode.h"
#include "PaperEnemy.h"
#include "Containers/Ticker.h"
#include "Kismet/GameplayStatics.h"
#include "BulletPoolComponent.h"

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

    BulletPool = CreateDefaultSubobject<UBulletPoolComponent>(
        TEXT("BulletPool"));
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

    GEngine->AddOnScreenDebugMessage(
        -1,
        15.0f,
        FColor::Red,
        TEXT("NEW PAPERHERO BEGINPLAY!")
    );

    Super::BeginPlay();

    UE_LOG(LogTemp, Error,
        TEXT("TEST: NEW PAPERHERO CODE IS RUNNING!"));

    UE_LOG(LogTemp, Warning,
        TEXT("POOL CHECK: Component = %s"),
        IsValid(BulletPool) ? TEXT("VALID") : TEXT("NULL"));

    UE_LOG(LogTemp, Warning,
        TEXT("POOL CHECK: BulletClass = %s"),
        *GetNameSafe(BulletClass.Get()));

    if (BulletPool && BulletClass)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("INITIALIZING BULLET POOL"));

        BulletPool->InitializePool(BulletClass, 10);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("BULLET POOL OR BULLET CLASS IS MISSING!"));
    }

    if (Flipbook)
    {
        OriginalFlipbookScale = Flipbook->GetRelativeScale3D();
    }    BindToHUD();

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

    BindToHUD();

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

        if (FireAction)
        {
            Input->BindAction(
                FireAction,
                ETriggerEvent::Started,
                this,
                &APaperHero::Fire);
        }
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
        -FVector::ForwardVector,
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

    if (bIsDead || !Flipbook)
    {
        return;
    }

    const bool bIsFallingNow =
        GetCharacterMovement()->IsFalling();

    // Обнаруживаем момент приземления
    if (bWasFalling && !bIsFallingNow)
    {
        LandingSquashTimer = 0.12f;
    }

    bWasFalling = bIsFallingNow;

    // Анимация сжатия
    if (LandingSquashTimer > 0.f)
    {
        LandingSquashTimer -= DeltaSeconds;

        Flipbook->SetRelativeScale3D(
            OriginalFlipbookScale *
            FVector(1.15f, 1.f, 0.8f)
        );
    }
    else
    {
        Flipbook->SetRelativeScale3D(
            FMath::VInterpTo(
                Flipbook->GetRelativeScale3D(),
                OriginalFlipbookScale,
                DeltaSeconds,
                12.f
            )
        );
    }

    UpdateAnimationState();
}

void APaperHero::PlayHitStop()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    // Сохраняем исходную скорость времени
    if (!bHitStopActive)
    {
        HitStopOriginalTimeDilation =
            UGameplayStatics::GetGlobalTimeDilation(World);
    }

    // Удаляем предыдущий тикер, если эффект уже активен
    FTSTicker::GetCoreTicker().RemoveTicker(
        HitStopTickerHandle
    );

    bHitStopActive = true;

    // Замедляем игру
    UGameplayStatics::SetGlobalTimeDilation(
        World,
        0.05f
    );

    TWeakObjectPtr<UWorld> WeakWorld(World);
    TWeakObjectPtr<APaperHero> WeakHero(this);

    const float OriginalTimeDilation =
        HitStopOriginalTimeDilation;

    float ElapsedTime = 0.f;

    // Возвращаем время через реальный тикер
    HitStopTickerHandle =
        FTSTicker::GetCoreTicker().AddTicker(
            FTickerDelegate::CreateLambda(
                [WeakWorld, WeakHero,
                OriginalTimeDilation,
                ElapsedTime](float DeltaTime) mutable
                {
                    ElapsedTime += DeltaTime;

                    if (ElapsedTime < 0.06f)
                    {
                        return true;
                    }

                    if (UWorld* ValidWorld = WeakWorld.Get())
                    {
                        UGameplayStatics::SetGlobalTimeDilation(
                            ValidWorld,
                            OriginalTimeDilation
                        );
                    }

                    if (APaperHero* Hero = WeakHero.Get())
                    {
                        Hero->bHitStopActive = false;
                    }

                    return false;
                }
            ),
            0.f
        );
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

    bFacingRight = Horizontal > 0.f;

    Flipbook->SetRelativeRotation(
        FRotator(
            0.f,
            bFacingRight ? 0.f : 180.f,
            0.f
        )
    );
}


void APaperHero::AddCoins(int32 Amount)
{
    Coins += Amount;

    if (APaperPlayerController* PC =
        Cast<APaperPlayerController>(GetController()))
    {
        if (UPaperHUD* HUD = PC->GetHUDWidget())
        {
            HUD->SetCoins(Coins);
        }
    }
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

    UE_LOG(LogTemp, Warning, TEXT("HERO DIED: HandleDied called"));

    DisableInput(
        Cast<APlayerController>(GetController()));

    GetCharacterMovement()->DisableMovement();

    if (DeathFlipbook)
    {
        PlayFlipbook(DeathFlipbook, false);
        UE_LOG(LogTemp, Warning, TEXT("DEATH ANIMATION STARTED"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("DEATH FLIPBOOK IS NULL"));
    }

    APaperGameMode* GM =
        GetWorld()->GetAuthGameMode<APaperGameMode>();

    if (GM)
    {
        UE_LOG(LogTemp, Warning, TEXT("GAME MODE FOUND"));
        GM->HandleHeroDeath();
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("PAPER GAME MODE NOT FOUND"));
    }
}

void APaperHero::BindToHUD()
{
    if (APaperPlayerController* PC =
        Cast<APaperPlayerController>(GetController()))
    {
        PC->TryBindHero(this);
    }
}




void APaperHero::Fire()
{
    if (bIsDead || !GetWorld() || !BulletPool)
    {
        return;
    }

    const FVector Direction = bFacingRight
        ? -FVector::ForwardVector
        : FVector::ForwardVector;

    const FVector Start =
        GetActorLocation() + FVector(0.f, 0.f, -15.f);

    APaperBullet* Bullet = BulletPool->GetBullet();

    if (!Bullet)
    {
        UE_LOG(LogTemp, Error,
            TEXT("FAILED TO GET BULLET FROM POOL"));
        return;
    }

    Bullet->ActivateBullet(Start, Direction, this);

    UE_LOG(LogTemp, Warning,
        TEXT("HERO FIRED POOL BULLET!"));
}

void APaperHero::OnBulletHitEnemy()
{
    PlayHitStop();

    if (HitCameraShakeClass)
    {
        if (APlayerController* PC =
            Cast<APlayerController>(GetController()))
        {
            PC->ClientStartCameraShake(
                HitCameraShakeClass,
                1.0f
            );
        }
    }

    UE_LOG(LogTemp, Warning,
        TEXT("HERO HIT ENEMY WITH POOL BULLET!"));
}

