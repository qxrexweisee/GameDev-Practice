
#include "HealthComponent.h"

UHealthComponent::UHealthComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = MaxHealth;
    bIsDead = false;

    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::ApplyDamage(float Amount)
{
    if (bIsDead || Amount <= 0.f)
    {
        return;
    }

    CurrentHealth = FMath::Clamp(
        CurrentHealth - Amount, 0.f, MaxHealth);

    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

    if (CurrentHealth <= 0.f)
    {
        bIsDead = true;
        OnDied.Broadcast(GetOwner());
    }
}

void UHealthComponent::Heal(float Amount)
{
    if (bIsDead || Amount <= 0.f)
    {
        return;
    }

    CurrentHealth = FMath::Clamp(
        CurrentHealth + Amount, 0.f, MaxHealth);

    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

float UHealthComponent::GetHealthPercent() const
{
    return MaxHealth > 0.f
        ? CurrentHealth / MaxHealth
        : 0.f;
}
