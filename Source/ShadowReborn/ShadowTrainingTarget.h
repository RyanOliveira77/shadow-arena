#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadowTrainingTarget.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;

UCLASS()
class SHADOWREBORN_API AShadowTrainingTarget : public AActor
{
    GENERATED_BODY()
public:
    AShadowTrainingTarget();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float Health = 180.f;

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCapsuleComponent> Capsule;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Body;

private:
    float NextAttack = 0.f;
    float RespawnAt = 0.f;
};
