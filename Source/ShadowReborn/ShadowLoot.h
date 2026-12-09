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

USTRUCT(BlueprintType)
struct FShadowEquipment
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) EShadowLootKind Kind=EShadowLootKind::Weapon;
    UPROPERTY(BlueprintReadOnly) int32 Tier=0;
    // New server-generated token on every acquisition; not a persistent item ID.
    UPROPERTY() FGuid InventoryToken;
    UPROPERTY(BlueprintReadOnly) float Attack=0.f;
    UPROPERTY(BlueprintReadOnly) float CriticalChance=0.f;
    UPROPERTY(BlueprintReadOnly) float CriticalBonus=0.f;
    UPROPERTY(BlueprintReadOnly) float Armor=0.f;
    UPROPERTY(BlueprintReadOnly) float Reduction=0.f;
    UPROPERTY(BlueprintReadOnly) float BonusHealth=0.f;
    static FShadowEquipment Roll(EShadowLootKind Kind,int32 Tier);
    static float Protection(float Armor,float Reduction);
    bool IsValidEquipment() const;
    float Score() const;
    FString Label() const;
    FString Attributes() const;
};

namespace ShadowInventoryRules
{
    inline bool MatchesSelection(const TArray<FShadowEquipment>& Items,int32 Index,const FGuid& ExpectedToken)
    {
        return ExpectedToken.IsValid() && Items.IsValidIndex(Index) &&
            Items[Index].InventoryToken==ExpectedToken && Items[Index].IsValidEquipment();
    }
}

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
    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Loot")
    FShadowEquipment Equipment;
    bool InitializeEquipment(const FShadowEquipment& Item);

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UPointLightComponent> Glow;
    bool bInitialized = false;
    UFUNCTION()
    void OnRepLoot();
};
