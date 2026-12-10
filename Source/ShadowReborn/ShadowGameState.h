#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ShadowGameState.generated.h"

UENUM(BlueprintType)
enum class EShadowMatchPhase : uint8
{
    Waiting, Active, Finished, Confirming
};

// Public server-authoritative match information. No hidden chest positions or bot decisions.
USTRUCT(BlueprintType)
struct FShadowMatchSnapshot
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Match")
    EShadowMatchPhase Phase=EShadowMatchPhase::Waiting;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    bool bBattleRoyale=false;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    bool bNetworkLobby=false;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    bool bDedicatedRoom=false;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 MinimumHumans=2;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    float DedicatedResetTime=0.f;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    bool bRoomProtected=false;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    bool bArenaReady=false;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 StartingCompetitors=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 NetworkFillTarget=10;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 StartingBots=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 AliveBots=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 AliveCompetitors=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 CommonChests=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 RareChests=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 LegendaryChests=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    float MatchSeconds=0.f;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    float SafeRadius=0.f;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    FVector ZoneCenter=FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    float OutsideDamageMultiplier=1.f;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    FString WinnerName;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    FGuid ConfirmationId;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    double ConfirmationDeadline=0.0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 ConfirmationAccepted=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    int32 ConfirmationTotal=0;
    UPROPERTY(BlueprintReadOnly, Category="Match")
    FString ConfirmationNotice;
};

UCLASS()
class SHADOWREBORN_API AShadowGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    AShadowGameState();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    const FShadowMatchSnapshot& GetSnapshot() const { return Snapshot; }
    void RefreshFromAuthority();
private:
    UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category="Match",meta=(AllowPrivateAccess="true"))
    FShadowMatchSnapshot Snapshot;
};
