#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadowLoot.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EShadowLootKind : uint8
{
    Weapon, Armor, Potion
};

UCLASS()
class SHADOWREBORN_API AShadowLoot : public AActor
{
    GENERATED_BODY()
public:
    AShadowLoot();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void InitializeLoot(EShadowLootKind NewKind, int32 NewTier);
    static void SpawnRandomDrop(UWorld* World, const FVector& Position);
    static void SpawnMonsterDrop(UWorld* World, const FVector& Position, int32 MonsterRank);
    static int32 RollMonsterTier(int32 MonsterRank, float Roll);
    static int32 RollTier(float Roll);
    static float WeaponBonus(int32 Tier);
    static float ArmorReduction(int32 Tier);
    static FString TierName(int32 Tier);
    static FLinearColor TierColor(int32 Tier);

    UPROPERTY(ReplicatedUsing=OnRepLoot, VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    EShadowLootKind Kind = EShadowLootKind::Potion;
    UPROPERTY(ReplicatedUsing=OnRepLoot, VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    int32 Tier = 1;
    FString GetLootName() const;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UPointLightComponent> Glow;
    bool bInitialized = false;
    UFUNCTION()
    void OnRepLoot();
};
