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
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float Health = 180.f;

    UFUNCTION(BlueprintPure, Category="Combat")
    bool IsWindingUp() const { return bWindingUp; }
    UFUNCTION(BlueprintPure, Category="Combat")
    bool IsStaggered() const;
    UPROPERTY(EditAnywhere, Category="AI")
    float ChaseSpeed = 240.f;
    UPROPERTY(EditAnywhere, Category="AI")
    float AggroRange = 1400.f;
protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCapsuleComponent> Capsule;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Weapon;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Head;
private:
    FVector HomeLocation = FVector::ZeroVector;
    bool bWindingUp = false;
    float ImpactAt = 0.f;
    float StaggerUntil = 0.f;
    float GaitPhase = 0.f;
    bool MoveOnFloor(FVector Direction, float DeltaSeconds);
    bool HasSightTo(const AActor* Other) const;
    float NextAttack = 0.f;
    float RespawnAt = 0.f;
};
