#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShadowClassData.h"
#include "ShadowHero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputComponent;
class USceneComponent;
class UDamageType;
class AShadowLoot;
class AShadowLegendaryChest;

UCLASS()
class SHADOWREBORN_API AShadowHero : public ACharacter
{
    GENERATED_BODY()

public:
    AShadowHero();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float Health = 150.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Class")
    float MaxHealth = 150.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Class")
    EShadowHeroClass HeroClass=EShadowHeroClass::Knight;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Class")
    bool bClassSelected=false;
    const FShadowClassData& ClassData() const { return GetShadowClassData(HeroClass); }
    void ApplyControl(float Stun,float Slow);
    bool IsStunned() const;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float Stamina = 100.f;
    UFUNCTION(BlueprintPure, Category="Combat")
    float GetSkillCooldown(int32 Index) const;
    UFUNCTION(BlueprintPure, Category="Combat")
    int32 GetComboStep() const { return ComboStep; }
    UFUNCTION(BlueprintPure, Category="Combat")
    bool IsGuarding() const { return bGuarding; }

    UFUNCTION(BlueprintPure, Category="Combat|Fog")
    float GetFogDamageMultiplier() const { return FogDamageMultiplier; }
    UFUNCTION(BlueprintPure, Category="Combat|Fog")
    bool IsInFog() const { return bInFog; }
    UFUNCTION(BlueprintPure, Category="Combat|Fog")
    float GetFogDebuffRemaining() const;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 WeaponTier = 0;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 ArmorTier = 0;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 PotionCount = 0;
    static constexpr int32 MaxPotions = 3;
    float GetPotionCooldown() const;
    bool CanReceiveLoot(const AShadowLoot* Item) const;
    AShadowLoot* FindNearbyLoot() const;
    AShadowLegendaryChest* FindNearbyChest() const;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Progression")
    int32 HeroLevel=1;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Progression")
    int32 Experience=0;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Progression")
    int32 SkillPoints=0;
    UFUNCTION(BlueprintPure, Category="Progression")
    int32 GetXPToNextLevel() const;
    UFUNCTION(BlueprintPure, Category="Progression")
    int32 GetSkillRank(int32 Index) const;
    UFUNCTION(BlueprintPure, Category="Progression")
    bool CanUpgradeSkill(int32 Index) const;
    void AwardExperience(int32 Amount);
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Match")
    bool bIsBot=false;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Match")
    int32 Eliminations=0;
    FString GetCompetitorName() const;
    void InitializeBot(EShadowHeroClass NewClass,int32 Number);
    void StartLocalClass(EShadowHeroClass NewClass);
    void StopForMatchEnd();

    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Prototype")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Prototype")
    TObjectPtr<UStaticMeshComponent> Head;

    UPROPERTY(EditDefaultsOnly, Category="Movement")
    float WalkSpeed = 480.f;

    UPROPERTY(EditDefaultsOnly, Category="Movement")
    float SprintSpeed = 720.f;

    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<USceneComponent> VisualRoot;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<USceneComponent> RightArm;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<USceneComponent> LeftArm;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<USceneComponent> RightLeg;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<USceneComponent> LeftLeg;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<USceneComponent> WeaponPivot;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<UStaticMeshComponent> Sword;
    UPROPERTY(VisibleAnywhere, Category="Prototype")
    TObjectPtr<UStaticMeshComponent> Shield;

private:
    UPROPERTY(EditDefaultsOnly, Category="Combat|Fog", meta=(ClampMin="0.0"))
    float FogDebuffDuration = 15.f;

    float FogDamageMultiplier = 1.f;
    float FogDebuffExpires = 0.f;
    bool bInFog = false;
    void UpdateFogDebuff();
    void ClearFogDebuff();
    float NextPotionAt = 0.f;
    void CollectLoot();
    void DrinkPotion();
    float StunnedUntil=0.f;
    float SlowedUntil=0.f;
    float NextControlAt=0.f;
    float PendingStun=0.f;
    float PendingSlow=0.f;
    bool bSingleTarget=false;
    void SelectClass(EShadowHeroClass NewClass);
    void ApplyClassAppearance(EShadowHeroClass Appearance);
    int32 LastLobbyAppearance=INDEX_NONE;
    void RequestLobbyClass(int32 Index);
    void MenuConfirm();
    void MenuBack();
    void MenuOnline();
    void MenuControls();
    void MenuLessBots();
    void MenuMoreBots();
    void ChooseKnight();
    void ChooseFighter();
    void ChooseAssassin();
    void ChooseMage();
    void ChooseArcher();
    int32 BotNumber=0;
    float BotThinkAt=0.f;
    float BotWanderUntil=0.f;
    FVector BotWander=FVector::ZeroVector;
    FVector BotMoveGoal=FVector::ZeroVector;
    bool bBotMove=false;
    float BotSteerSign=1.f;
    void TickBot(float DeltaSeconds,float Now);
    bool BotHasSight(const AActor* Target) const;
    void BotMoveTowards(const FVector& Goal);
    void DropEquipment();
    int32 SkillRanks[4]={1,1,1,0};
    void ResetProgression();
    void UpgradeSkill(int32 Index);
    void UpgradeQ();
    void UpgradeE();
    void UpgradeF();
    void UpgradeR();
    float GaitPhase = 0.f;
    float HurtUntil = 0.f;
    int32 AttackStyle = 0; // 0..2 combo, 3..6 skills
    void UpdatePrototypePose(float DeltaSeconds, float Now);
    bool bSprinting = false;
    bool bGuarding = false;
    bool bAttacking = false;
    bool bHitPending = false;
    bool bComboQueued = false;
    int32 ComboStep = 0;
    float ComboExpires = 0.f;
    float AttackStart = 0.f;
    float HitAt = 0.f;
    float AttackEnds = 0.f;
    float DodgeEnds = 0.f;
    float RegenAt = 0.f;
    float NextSkill[4] = {0.f,0.f,0.f,0.f};
    float PendingDamage = 0.f;
    float PendingReach = 0.f;
    float PendingRadius = 0.f;

    bool CanAct() const;
    bool CanMove() const;
    bool SpendStamina(float Cost);
    void RefreshSpeed();
    void FaceCamera();
    void BasicAttack();
    void StartGuard();
    void StopGuard();
    void Dodge();
    void SkillQ();
    void SkillE();
    void SkillF();
    void SkillR();
    void UseSkill(int32 Index);
    void BeginAttack(float Damage, float Reach, float Radius, float Windup, float Duration);
    void ResolveHit();
    void ResetTraining();
    void MoveForward(float Value);
    void MoveRight(float Value);
    void TryCombatJump();
    void StartSprint();
    void StopSprint();
};
