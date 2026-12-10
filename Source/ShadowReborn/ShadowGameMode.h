#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "ShadowGameMode.generated.h"

class AShadowArena;
class AShadowHero;
class AShadowLegendaryChest;
class AShadowLoot;
class AShadowTrainingTarget;

UENUM(BlueprintType)
enum class EShadowMenuScreen : uint8
{
    Main, Lobby, Online, Controls, Match, LeaveConfirm
};

UCLASS()
class SHADOWREBORN_API AShadowGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShadowGameMode();
    virtual void StartPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    int32 GetMinimumHumans() const { return MinimumHumans; }
    float GetDedicatedResetTime() const { return DedicatedResetTime; }
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
    void ReturnNetworkPlayersToLobby();
    bool IsRoomProtected() const { return !RoomCode.IsEmpty(); }
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
    bool IsNetworkLobby() const;
    void TryStartNetworkMatch();
    virtual FString InitNewPlayer(APlayerController* NewPlayer,const FUniqueNetIdRepl& UniqueId,
        const FString& Options,const FString& Portal) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    void RespondToMatchConfirmation(APlayerController* Player,const FGuid& ConfirmationId,bool bAccept);
    bool IsMatchConfirmationOpen() const { return MatchConfirmationId.IsValid(); }
    const FGuid& GetMatchConfirmationId() const { return MatchConfirmationId; }
    double GetMatchConfirmationDeadline() const { return MatchConfirmationDeadline; }
    int32 GetMatchConfirmationAccepted() const { return ConfirmationAccepted; }
    int32 GetMatchConfirmationTotal() const { return ConfirmationPlayers.Num(); }
    const FString& GetMatchConfirmationNotice() const { return MatchConfirmationNotice; }
    void ChangeNetworkFill(int32 Direction);
    int32 GetNetworkFillTarget() const { return NetworkFillTarget; }
    int32 GetStartingBotCount() const;
    int32 GetAliveBotCount() const;
    virtual void Logout(AController* Exiting) override;
    void HandleLeavingPawn(AShadowHero* Hero);
    static constexpr int32 NetworkLobbyCapacity=8;
    void BeginSelectedMatch();
    EShadowMenuScreen GetMenuScreen() const { return MenuScreen; }
    int32 GetLobbyClass() const { return LobbyClass; }
    int32 GetLobbyBots() const { return BotCount; }
    bool IsMatchInputAllowed() const { return MenuScreen==EShadowMenuScreen::Match && !bMatchFinished; }
    void MenuConfirm();
    void MenuBack();
    void MenuOnline();
    void MenuControls();
    void MenuChangeBots(int32 Direction);
    void MenuChooseClass(int32 Index);
    void ReturnToLobby();
    bool HasMatchStarted() const { return bMatchStarted; }
    bool IsBattleRoyale() const { return bBattleRoyaleActive; }
    bool IsMatchFinished() const { return bMatchFinished; }
    int32 GetAliveCount() const;
    int32 GetStartingCount() const { return Competitors.Num(); }
    const AShadowHero* GetWinner() const { return Winner.Get(); }
    void NotifyElimination();
    void RegisterRoundLoot(AShadowLoot* Loot);
    float GetOutgoingDamageMultiplier(const FVector& Position) const;
    const AShadowArena* GetActiveArena() const { return ActiveArena.Get(); }
    AShadowLegendaryChest* GetLegendaryChest() const { return LegendaryChest.Get(); }
    bool IsRegisteredChest(const AShadowLegendaryChest* Chest) const;
    int32 GetChestCount(int32 Tier,bool bUnopenedOnly=true) const;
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
    bool bOfflineResultRecorded=false;
    bool bMatchFinished=false;
    void SpawnCompetitors(AShadowHero* Player);
    void FillWithBots(int32 TargetTotal);
    bool IsAliveCompetitor(const AShadowHero* Hero) const;
    int32 NetworkFillTarget=10;
    int32 MinimumHumans=2;
    float DedicatedRematchDelay=15.f;
    float DedicatedResetTime=0.f;
    FTimerHandle DedicatedLifecycleTimer;
    FTimerHandle MatchConfirmationTimer;
    FGuid MatchConfirmationId;
    double MatchConfirmationDeadline=0.0;
    int32 ConfirmationAccepted=0;
    FString MatchConfirmationNotice;
    TMap<TWeakObjectPtr<APlayerController>,bool> ConfirmationPlayers;
    bool CollectReadyNetworkPlayers(TArray<AShadowHero*>& Players) const;
    bool StartConfirmedNetworkMatch(const TArray<AShadowHero*>& Players);
    void ResetMatchConfirmation();
    void CancelMatchConfirmation(const TCHAR* Notice);
    void ExpireMatchConfirmation();
    void PublishMatchConfirmation();
    void TickDedicatedLifecycle();
    FString RoomCode;
    TMap<TWeakObjectPtr<AController>,FTransform> LobbyTransforms;
    bool bResettingNetworkRound=false;
    UPROPERTY()
    TObjectPtr<AShadowArena> ActiveArena;
    UPROPERTY()
    TObjectPtr<AShadowLegendaryChest> LegendaryChest;
    bool bLegendaryChestSpawned=false;
    UPROPERTY()
    TArray<TObjectPtr<AShadowLegendaryChest>> MatchChests;
    TArray<TWeakObjectPtr<AShadowLoot>> RoundLoot;
    TArray<TWeakObjectPtr<AShadowTrainingTarget>> RoundMonsters;
    void SpawnLegendaryChest();
    void SpawnOrdinaryChests();
    AShadowLegendaryChest* TrySpawnChest(const FVector& Site,int32 Tier);
    EShadowMenuScreen MenuScreen=EShadowMenuScreen::Main;
    int32 LobbyClass=0;
    void ReloadMenu(bool bLobby);
    bool bMatchStarted=false;
    int32 SpawnAttempts = 0;
    void SpawnTrainingTarget();
    void SpawnArenaMonsters();
    void StartArena();
};
