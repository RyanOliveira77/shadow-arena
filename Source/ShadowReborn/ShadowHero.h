#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShadowClassData.h"
#include "ShadowLoot.h"
#include "ShadowHeroVisualCatalog.h"
#include "ShadowHero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UInputComponent;
class USceneComponent;
class UDamageType;
class AShadowLoot;
class AShadowLegendaryChest;
class AShadowTrainingTarget;

UCLASS(Config=Game)
class SHADOWREBORN_API AShadowHero : public ACharacter
{
    GENERATED_BODY()

public:
    AShadowHero();
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    float Health = 150.f;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Class")
    float MaxHealth = 150.f;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Class")
    EShadowHeroClass HeroClass=EShadowHeroClass::Knight;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Class")
    bool bClassSelected=false;
    const FShadowClassData& ClassData() const { return GetShadowClassData(HeroClass); }
    void ApplyControl(float Stun,float Slow);
    void ApplyKnightSlow(float Now);
    int32 GetKnightQStep() const;
    float GetKnightShield() const;
    float GetKnightCharge() const { return KnightCharge; }
    bool IsKnightLungeReady() const;

    bool IsStunned() const;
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

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 WeaponTier = 0;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 ArmorTier = 0;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 PotionCount = 0;
    static constexpr int32 MaxPotions = 3;
    static constexpr int32 InventoryCapacity=8;
    UPROPERTY(Replicated, BlueprintReadOnly, Category="Loot")
    TArray<FShadowEquipment> Inventory;
    UPROPERTY(Replicated, BlueprintReadOnly, Category="Loot")
    int32 EquippedWeapon=INDEX_NONE;
    UPROPERTY(Replicated, BlueprintReadOnly, Category="Loot")
    int32 EquippedArmor=INDEX_NONE;
    FShadowEquipment GetEquipmentStats() const;
    bool CanManageInventory() const;
    void RequestInventoryAction(int32 Index,bool bDrop);
    void ReleaseHeldInputs();
    float DodgeDuration() const;
    float GetPotionCooldown() const;
    bool CanReceiveLoot(const AShadowLoot* Item) const;
    AShadowLoot* FindNearbyLoot() const;
    AShadowLegendaryChest* FindNearbyChest() const;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Progression")
    int32 HeroLevel=1;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Progression")
    int32 Experience=0;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Progression")
    int32 SkillPoints=0;
    UFUNCTION(BlueprintPure, Category="Progression")
    int32 GetXPToNextLevel() const;
    UFUNCTION(BlueprintPure, Category="Progression")
    int32 GetSkillRank(int32 Index) const;
    UFUNCTION(BlueprintPure, Category="Progression")
    bool CanUpgradeSkill(int32 Index) const;
    void AwardExperience(int32 Amount);
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Match")
    bool bIsBot=false;
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Match")
    int32 Eliminations=0;
    FString GetCompetitorName() const;
    void InitializeBot(EShadowHeroClass NewClass,int32 Number);
    void StartLocalClass(EShadowHeroClass NewClass);
    void StartNetworkClass(EShadowHeroClass NewClass);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void StopForMatchEnd();
    void EliminateDisconnectedPlayer();
    void ResetGameplayCamera();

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

    UPROPERTY(Replicated)
    float FogDamageMultiplier = 1.f;
    UPROPERTY(Replicated)
    float FogDebuffExpires = 0.f;
    UPROPERTY(Replicated)
    bool bInFog = false;
    void UpdateFogDebuff();
    void ClearFogDebuff();
    UPROPERTY(Replicated)
    float NextPotionAt = 0.f;
    void CollectLoot();
    void DrinkPotion();
    UPROPERTY(Replicated)
    float StunnedUntil=0.f;
    UPROPERTY(Replicated)
    float SlowedUntil=0.f;
    float NextControlAt=0.f;
    float PendingStun=0.f;
    float PendingSlow=0.f;
    bool bSingleTarget=false;
    void SelectClass(EShadowHeroClass NewClass);
    void ApplyClassAppearance(EShadowHeroClass Appearance);
    // Catalog is optional; hard references inside it keep reviewed resources together.
    UPROPERTY(Config, EditDefaultsOnly, Category="Visual")
    TSoftObjectPtr<UShadowHeroVisualCatalog> VisualCatalog;
    UPROPERTY(Transient)
    TObjectPtr<UShadowHeroVisualCatalog> LoadedVisualCatalog=nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> ActiveVisualSequence=nullptr;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> PreviousVisualSequence=nullptr;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    TObjectPtr<UStaticMeshComponent> VisualRightHand;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    TObjectPtr<UStaticMeshComponent> VisualLeftHand;
    float PreviousVisualTime=0.f;
    float CurrentVisualTime=0.f;
    float VisualTransitionStarted=0.f;
    float VisualTransitionDuration=0.f;
    float LastVisualUpdate=-1.f;
    float LocomotionTime=0.f;
    float LastVisualAttackStart=-1.f;
    void ConfigureVisualAttachment(UStaticMeshComponent* Part,const FShadowVisualAttachment& Attachment);
    const FShadowClassVisual* ActiveVisual=nullptr;
    EShadowVisualClip LastVisualClip=EShadowVisualClip::Idle;
    float VisualStateStarted=0.f;
    EShadowVisualClip VisualDodgeClip=EShadowVisualClip::Dodge;
    float VisualDodgeEnd=-1.f;
    void ApplySkeletalAppearance(EShadowHeroClass Appearance);
    bool UpdateSkeletalPose(float Now);
    int32 LastLobbyAppearance=INDEX_NONE;
    bool bClassPreview=false;
    void UpdateClassPreview();
    bool ShowMenuKnight();
    UPROPERTY(Config, EditDefaultsOnly, Category="Visual")
    TSoftObjectPtr<UStaticMesh> MenuKnightMesh;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> MenuKnight=nullptr;
    bool bMenuKnightLoadAttempted=false;
    void CreateMenuStage();
    void ClearMenuStage();
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> MenuStage;
    float MenuPreviewStarted=0.f;
    void UpdateCameraVisibility();
    bool bOwnerCameraHidden=false;
    UPROPERTY(Replicated)
    FVector DodgeDirection=FVector::ZeroVector;
    float DodgeTravel=0.f;
    bool bDodgeTravelBlocked=false;
    float AttackTravel=0.f;
    FVector AttackDirection=FVector::ZeroVector;
    void UpdateCombatTravel(float Now);
    bool MoveCombatStep(const FVector& Direction,float Distance,FHitResult* Hit=nullptr);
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
    UPROPERTY(Replicated)
    int32 BotNumber=0;
    float BotThinkAt=0.f;
    float BotWanderUntil=0.f;
    FVector BotWander=FVector::ZeroVector;
    FVector BotMoveGoal=FVector::ZeroVector;
    bool bBotMove=false;
    float BotSteerSign=1.f;
    float BotNextSteerAt=0.f;
    FVector BotSteerGoal=FVector::ZeroVector;
    FVector BotSteerDirection=FVector::ZeroVector;
    void TickBot(float DeltaSeconds,float Now);
    bool BotHasSight(const AActor* Target) const;
    void BotMoveTowards(const FVector& Goal);
    void DropEquipment();
    UPROPERTY(Replicated)
    int32 SkillRanks[4]={1,1,1,0};
    void ResetProgression();
    void UpgradeSkill(int32 Index);
    void UpgradeQ();
    void UpgradeE();
    void UpgradeF();
    void UpgradeR();
    float GaitPhase = 0.f;
    UPROPERTY(Replicated)
    float HurtUntil = 0.f;
    UPROPERTY(Replicated)
    int32 AttackStyle = 0; // 0..2 combo, 3..6 skills
    void UpdatePrototypePose(float DeltaSeconds, float Now);
    UPROPERTY(Replicated)
    bool bSprinting = false;
    UPROPERTY(Replicated)
    bool bGuarding = false;
    UPROPERTY(Replicated)
    bool bAttacking = false;
    bool bHitPending = false;
    bool bComboQueued = false;
    UPROPERTY(Replicated)
    int32 ComboStep = 0;
    float ComboExpires = 0.f;
    UPROPERTY(Replicated)
    float AttackStart = 0.f;
    UPROPERTY(Replicated)
    float HitAt = 0.f;
    UPROPERTY(Replicated)
    float AttackEnds = 0.f;
    UPROPERTY(Replicated)
    float DodgeEnds = 0.f;
    UPROPERTY(Replicated)
    float NextSkill[4] = {0.f,0.f,0.f,0.f};
    UPROPERTY(Replicated)
    int32 KnightQStep=0;
    UPROPERTY(Replicated)
    float KnightQReadyAt=0.f;
    UPROPERTY(Replicated)
    float KnightQDeadline=0.f;
    UPROPERTY(Replicated)
    float KnightSlowedUntil=0.f;
    UPROPERTY(Replicated)
    float KnightDashShield=0.f;
    UPROPERTY(Replicated)
    float KnightShoutShield=0.f;
    UPROPERTY(Replicated)
    float KnightShoutShieldUntil=0.f;
    UPROPERTY(Replicated)
    float KnightLungeUntil=0.f;
    UPROPERTY(Replicated)
    float KnightCharge=0.f;
    UPROPERTY(Replicated)
    float KnightShoutImpactAt=-1.f;
    void DrawKnightTelegraph();

    float KnightLungeNext=0.f;
    float KnightLastCombat=0.f;
    float KnightChargeUpdatedAt=0.f;
    float KnightWeakenedUntil=0.f;
    float KnightTauntedUntil=0.f;
    float KnightBasicLunge=0.f;
    TWeakObjectPtr<AActor> KnightLungeTarget;
    TWeakObjectPtr<AShadowHero> KnightTauntSource;
    void UseKnightSkill(int32 Index,float Now);
    void TickKnight(float Now);
    void ResetKnight();
    void ResolveKnightShout(float Now);
    void ApplyKnightShout(AShadowHero* Source,float Now);
    void PrepareKnightLunge();
    void TrackKnightCombat(float Now,float HealthDamage=0.f,float Absorbed=0.f);
    float TakeKnightDamage(float Damage,AActor* Source,float Now);
    bool IsKnight() const { return HeroClass==EShadowHeroClass::Knight; }

    float PendingDamage = 0.f;
    float PendingReach = 0.f;
    float PendingRadius = 0.f;

    bool CanAct() const;
    bool CanMove() const;
    void RecalculateEquipment();
    void ClearInventory();
    bool SpawnEquipmentDrop(const FShadowEquipment& Item,const FVector& Position);
    void ApplyInventoryAction(int32 Index,FGuid ExpectedToken,bool bDrop);
    UFUNCTION(Server,Reliable)
    void ServerInventoryAction(int32 Index,FGuid ExpectedToken,bool bDrop);
    float NextInventoryAction=0.f;
    void RefreshSpeed();
    void FaceCamera();
    void BasicAttack();
    void StartGuard();
    void StopGuard();
    void Dodge();
    void StartDodgeFromIntent(const FVector& Intent);
    void SkillQ();
    void SkillE();
    void SkillF();
    void SkillR();
    void UseSkill(int32 Index);
    void BeginAttack(float Damage, float Reach, float Radius, float Windup, float Duration);
    void ResolveHit(AActor* ForcedTarget=nullptr);
    UFUNCTION(Server,Reliable)
    void ServerCombatAction(uint8 Action,FRotator Aim,FVector DodgeIntent);
    bool ForwardCombatAction(uint8 Action);
    float CombatClock() const;
    float NextNetworkAction=0.f;
    FVector NetworkAttackAim=FVector::ForwardVector;
    void ResetTraining();
    void MoveForward(float Value);
    void MoveRight(float Value);
    void TryCombatJump();
    void StartSprint();
    void StopSprint();
};
