#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadowLegendaryChest.generated.h"

class AShadowHero;
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class SHADOWREBORN_API AShadowLegendaryChest : public AActor
{
    GENERATED_BODY()
public:
    AShadowLegendaryChest();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void InitializeChest(int32 NewTier);
    int32 GetChestTier() const { return ChestTier; }
    FString GetChestName() const;
    FLinearColor GetChestColor() const;
    bool CanInteract(const AShadowHero* Hero) const;
    bool TryOpen(AShadowHero* Hero);
    UFUNCTION(BlueprintPure, Category="Loot")
    bool IsOpened() const { return bOpened; }

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> ChestRoot;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> LidPivot;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Lid;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Lock;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY(ReplicatedUsing=OnRepChestState, VisibleInstanceOnly, Category="Loot")
    bool bOpened=false;
    UPROPERTY(ReplicatedUsing=OnRepChestState, VisibleInstanceOnly, Category="Loot")
    int32 ChestTier=5;
    void ApplyAppearance();
    UFUNCTION()
    void OnRepChestState();
};
