
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PaperBullet.generated.h"

class USphereComponent;
class UPaperSpriteComponent;
class UPaperSprite;
class UProjectileMovementComponent;
class UPrimitiveComponent;

UCLASS()
class PAPERPRACTICE_API APaperBullet : public AActor
{
    GENERATED_BODY()

public:
    APaperBullet();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet")
    TObjectPtr<UPaperSpriteComponent> Sprite;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet")
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    UPROPERTY(EditDefaultsOnly, Category = "Bullet")
    TObjectPtr<UPaperSprite> BulletSprite;

    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    float Damage = 25.f;

    UFUNCTION()
    void HandleOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);
};
