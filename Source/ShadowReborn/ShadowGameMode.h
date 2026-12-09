#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShadowGameMode.generated.h"

class AShadowArena;
class AShadowHero;
class AShadowLegendaryChest;

UCLASS()
class SHADOWREBORN_API AShadowGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShadowGameMode();
    virtual void StartPlay() override;
    void BeginSelectedMatch();
    bool IsBattleRoyale() const { return bBattleRoyaleActive; }
    bool IsMatchFinished() const { return bMatchFinished; }
    int32 GetAliveCount() const;
    int32 GetStartingCount() const { return Competitors.Num(); }
    const AShadowHero* GetWinner() const { return Winner.Get(); }
    void NotifyElimination();
    float GetOutgoingDamageMultiplier(const FVector& Position) const;
    const AShadowArena* GetActiveArena() const { return ActiveArena.Get(); }
    AShadowLegendaryChest* GetLegendaryChest() const { return LegendaryChest.Get(); }
protected:
    UPROPERTY(EditDefaultsOnly, Category="Arena")
    bool bGenerateMedievalArena = true;
    UPROPERTY(EditDefaultsOnly, Category="Battle Royale",meta=(ClampMin="0",ClampMax="39"))
    int32 BotCount=19;
private:
    UPROPERTY()
    TArray<TObjectPtr<AShadowHero>> Competitors;
    UPROPERTY()
    TObjectPtr<AShadowHero> Winner;
    bool bBattleRoyaleActive=false;
    bool bMatchFinished=false;
    void SpawnCompetitors(AShadowHero* Player);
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
