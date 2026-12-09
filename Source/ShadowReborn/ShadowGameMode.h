#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShadowGameMode.generated.h"

class AShadowArena;
class AShadowLegendaryChest;

UCLASS()
class SHADOWREBORN_API AShadowGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShadowGameMode();
    virtual void StartPlay() override;
    void BeginSelectedMatch();
    float GetOutgoingDamageMultiplier(const FVector& Position) const;
    const AShadowArena* GetActiveArena() const { return ActiveArena.Get(); }
    AShadowLegendaryChest* GetLegendaryChest() const { return LegendaryChest.Get(); }
protected:
    UPROPERTY(EditDefaultsOnly, Category="Arena")
    bool bGenerateMedievalArena = true;
private:
    UPROPERTY()
    TObjectPtr<AShadowArena> ActiveArena;
    UPROPERTY()
    TObjectPtr<AShadowLegendaryChest> LegendaryChest;
    bool bLegendaryChestSpawned=false;
    void SpawnLegendaryChest();
    bool bMatchStarted=false;
    int32 SpawnAttempts = 0;
    void SpawnTrainingTarget();
    void StartArena();
};
