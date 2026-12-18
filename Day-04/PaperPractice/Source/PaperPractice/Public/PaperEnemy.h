
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PaperFlipbook.h"
#include "PaperEnemy.generated.h"

class UPaperFlipbookComponent;
class UPaperFlipbook;
class UPrimitiveComponent;

USTRUCT(BlueprintType)
struct FPaperAnimSet
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Animation")
    TObjectPtr<UPaperFlipbook> Idle = nullptr;

    UPROPERTY(EditAnywhere, Category = "Animation")
    TObjectPtr<UPaperFlipbook> Run = nullptr;

    UPROPERTY(EditAnywhere, Category = "Animation")
    TObjectPtr<UPaperFlipbook> Hit = nullptr;

    UPROPERTY(EditAnywhere, Category = "Animation")
    TObjectPtr<UPaperFlipbook> Death = nullptr;
};


class UHealthComponent;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class PAPERPRACTICE_API APaperEnemy : public ACharacter
{
    GENERATED_BODY()

public:
    APaperEnemy();

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void HandleCapsuleBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

    UFUNCTION()
    void HandleDamaged(float NewHealth, float MaxHealth);

    UFUNCTION()
    void HandleDied(AActor* DeadActor);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
    TObjectPtr<UPaperFlipbookComponent> Flipbook;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
    TObjectPtr<UHealthComponent> Health;

    UPROPERTY(EditDefaultsOnly, Category = "Anim")
    FPaperAnimSet Anims;

    UPROPERTY(EditDefaultsOnly, Category = "Patrol",
        meta = (ClampMin = "0.0"))
    float PatrolDistance = 300.f;

    UPROPERTY(EditDefaultsOnly, Category = "Patrol",
        meta = (ClampMin = "0.0"))
    float PatrolSpeed = 200.f;

    UPROPERTY(EditDefaultsOnly, Category = "Combat",
        meta = (ClampMin = "0.0"))
    float ContactDamage = 15.f;

    UPROPERTY(EditDefaultsOnly, Category = "Combat",
        meta = (ClampMin = "0.0"))
    float DamageCooldown = 0.8f;

    UPROPERTY(EditDefaultsOnly, Category = "FX")
    TObjectPtr<UNiagaraSystem> DeathEffect;

    UPROPERTY(EditDefaultsOnly, Category = "FX")
    TObjectPtr<UNiagaraSystem> HitEffect;

    UPROPERTY(EditDefaultsOnly, Category = "FX")
    TObjectPtr<USoundBase> HitSound;

    UPROPERTY(EditDefaultsOnly, Category = "FX")
    TObjectPtr<USoundBase> DeathSound;

private:
    virtual void Tick(float DeltaSeconds) override;

    FVector StartLocation = FVector::ZeroVector;

    FTimerHandle HitTimer;

    bool bGoingRight = true;
    bool bIsDead = false;

    float CooldownLeft = 0.f;
};
