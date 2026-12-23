
#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PaperHero.generated.h"

class UCameraShakeBase;
class UPaperFlipbookComponent;
class UPaperFlipbook;
class UHealthComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UHeroStats;
class APaperBullet;
class UBulletPoolComponent;
struct FInputActionValue;

UCLASS()
class PAPERPRACTICE_API APaperHero : public ACharacter
{
    GENERATED_BODY()

public:
    APaperHero();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
    TObjectPtr<UHeroStats> Stats;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    TSubclassOf<APaperBullet> BulletClass;

    UPROPERTY(EditDefaultsOnly, Category = "Combat|Camera")
    TSubclassOf<UCameraShakeBase> HitCameraShakeClass;

    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Score")
    void AddCoins(int32 Amount);

    UFUNCTION(BlueprintPure, Category = "Score")
    int32 GetCoins() const { return Coins; }

    UFUNCTION(BlueprintPure, Category = "Health")
    UHealthComponent* GetHealthComponent() const
    {
        return Health;
    }

    void OnBulletHitEnemy();


protected:
    virtual void BeginPlay() override;

    virtual void PossessedBy(AController* NewController) override;

    virtual void OnConstruction(const FTransform& Transform) override;
    void BindToHUD();
    virtual void SetupPlayerInputComponent(
        UInputComponent* PlayerInputComponent) override;

    void ApplyDefaultMappingContext();

    // Управление
    void Move(const FInputActionValue& Value);
    void StartJump();
    void StopJump();
    void Fire();

    // Визуал и анимации
    void UpdateFacing(float Horizontal);
    void UpdateAnimationState();

    void PlayFlipbook(UPaperFlipbook* NewFlipbook, bool bLoop);

    // Здоровье
    UFUNCTION()
    void HandleHealthChanged(float NewHealth, float MaxHealth);

    UFUNCTION()
    void HandleDied(AActor* DeadActor);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
    TObjectPtr<UPaperFlipbookComponent> Flipbook;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> SideViewCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
    TObjectPtr<UHealthComponent> Health;

    // Enhanced Input
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultContext;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> FireAction;

    // Анимации
    UPROPERTY(EditDefaultsOnly, Category = "Anim")
    TObjectPtr<UPaperFlipbook> IdleFlipbook;

    UPROPERTY(EditDefaultsOnly, Category = "Anim")
    TObjectPtr<UPaperFlipbook> RunFlipbook;

    UPROPERTY(EditDefaultsOnly, Category = "Anim")
    TObjectPtr<UPaperFlipbook> JumpFlipbook;

    UPROPERTY(EditDefaultsOnly, Category = "Anim")
    TObjectPtr<UPaperFlipbook> FallFlipbook;

    UPROPERTY(EditDefaultsOnly, Category = "Anim")
    TObjectPtr<UPaperFlipbook> DeathFlipbook;

    UPROPERTY(BlueprintReadOnly, Category = "Score")
    int32 Coins = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
    TObjectPtr<UBulletPoolComponent> BulletPool;

private:
    UPROPERTY(Transient)
    TObjectPtr<UPaperFlipbook> CurrentFlipbook;

    bool bIsDead = false;
    bool bFacingRight = true;

    // Squash & Stretch
    bool bWasFalling = false;

    float LandingSquashTimer = 0.f;

    FVector OriginalFlipbookScale = FVector::OneVector;

    // Game Feel: Hit Stop
    void PlayHitStop();

    FTSTicker::FDelegateHandle HitStopTickerHandle;

    float HitStopOriginalTimeDilation = 1.f;

    bool bHitStopActive = false;
};
