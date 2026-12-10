#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadowTrainingTarget.generated.h"

class AShadowHero;
class UCapsuleComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EShadowMonsterRank : uint8
{
    Common, Elite, Boss
};

UCLASS()
class SHADOWREBORN_API AShadowTrainingTarget : public AActor
{
    GENERATED_BODY()
public:
    AShadowTrainingTarget();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UPROPERTY(ReplicatedUsing=OnRepMonsterState, VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float Health = 180.f;

    UPROPERTY(ReplicatedUsing=OnRepMonsterState, EditAnywhere, BlueprintReadOnly, Category="Monster")
    EShadowMonsterRank Rank=EShadowMonsterRank::Common;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float MaxHealth=180.f;
    UPROPERTY(EditAnywhere, Category="Monster")
    bool bArenaMonster=false;
    FString GetMonsterName() const;
    FLinearColor GetMonsterColor() const;
    void ApplyControl(float Stun,float Slow);
    void ApplyKnightShout(AShadowHero* Source,float Now);
    void ApplyKnightSlow(float Now);
    bool IsHeavyAttack() const { return bWindingUp && bHeavyAttack; }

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
    float SlowedUntil=0.f;
    float NextControlAt=0.f;
    TWeakObjectPtr<AShadowHero> AttackTarget;
    TWeakObjectPtr<AShadowHero> ChaseTarget;
    TWeakObjectPtr<AShadowHero> KnightTauntSource;
    float KnightTauntedUntil=0.f;
    float KnightWeakenedUntil=0.f;
    float KnightSlowedUntil=0.f;
    float NextTargetSearch=0.f;
    void RefreshChaseTarget(float Now);
    float BaseDamage=16.f;
    float AttackReach=175.f;
    float WindupDuration=.65f;
    float RecoveryDuration=1.15f;
    UPROPERTY(Replicated)
    float CurrentWindup=.65f;
    UPROPERTY(Replicated)
    float CurrentReach=175.f;
    float InterruptThreshold=36.f;
    UPROPERTY(Replicated)
    bool bHeavyAttack=false;
    int32 AttackCounter=0;
    void ConfigureRank();
    UFUNCTION()
    void OnRepMonsterState();
    void UpdateNetworkPose();
    float MonsterClock() const;
    FVector HomeLocation = FVector::ZeroVector;
    UPROPERTY(Replicated)
    bool bWindingUp = false;
    UPROPERTY(Replicated)
    float ImpactAt = 0.f;
    UPROPERTY(Replicated)
    float StaggerUntil = 0.f;
    float GaitPhase = 0.f;
    bool MoveOnFloor(FVector Direction, float DeltaSeconds);
    bool HasSightTo(const AActor* Other) const;
    float NextAttack = 0.f;
    float RespawnAt = 0.f;
};
