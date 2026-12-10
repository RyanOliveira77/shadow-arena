#include "ShadowGameState.h"
#include "ShadowGameMode.h"
#include "ShadowHero.h"
#include "ShadowArena.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AShadowGameState::AShadowGameState()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.25f;
    bReplicates=true;
}

void AShadowGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadowGameState,Snapshot);
}

void AShadowGameState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (HasAuthority()) RefreshFromAuthority();
}

void AShadowGameState::RefreshFromAuthority()
{
    if (!HasAuthority() || !GetWorld()) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode) return;
    // Freeze the public result and zone values once the match ends.
    if (Snapshot.Phase==EShadowMatchPhase::Finished && Mode->IsMatchFinished()) return;
    FShadowMatchSnapshot Next;
    Next.Phase=Mode->IsMatchFinished()?EShadowMatchPhase::Finished:
        Mode->HasMatchStarted()?EShadowMatchPhase::Active:
        Mode->IsMatchConfirmationOpen()?EShadowMatchPhase::Confirming:EShadowMatchPhase::Waiting;
    Next.ConfirmationId=Mode->GetMatchConfirmationId();
    Next.ConfirmationDeadline=Mode->GetMatchConfirmationDeadline();
    Next.ConfirmationAccepted=Mode->GetMatchConfirmationAccepted();
    Next.ConfirmationTotal=Mode->GetMatchConfirmationTotal();
    Next.ConfirmationNotice=Mode->GetMatchConfirmationNotice();
    Next.bBattleRoyale=Mode->IsBattleRoyale();
    Next.bNetworkLobby=Mode->IsNetworkLobby();
    Next.bDedicatedRoom=GetNetMode()==NM_DedicatedServer;
    Next.MinimumHumans=Mode->GetMinimumHumans();
    Next.DedicatedResetTime=Mode->GetDedicatedResetTime();
    Next.bRoomProtected=Mode->IsRoomProtected();
    Next.StartingCompetitors=Mode->GetStartingCount();
    Next.NetworkFillTarget=Mode->GetNetworkFillTarget();
    Next.StartingBots=Mode->GetStartingBotCount();
    Next.AliveBots=Mode->GetAliveBotCount();
    Next.AliveCompetitors=Mode->GetAliveCount();
    Next.CommonChests=Mode->GetChestCount(1);
    Next.RareChests=Mode->GetChestCount(3);
    Next.LegendaryChests=Mode->GetChestCount(5);
    if (const AShadowArena* Arena=Mode->HasMatchStarted()?Mode->GetActiveArena():nullptr)
    {
        Next.bArenaReady=true;
        Next.MatchSeconds=Arena->GetMatchSeconds();
        Next.SafeRadius=Arena->GetSafeRadius();
        Next.ZoneCenter=Arena->GetActorLocation();
        Next.OutsideDamageMultiplier=AShadowArena::OutsideDamageAtTime(Next.MatchSeconds);
    }
    if (const AShadowHero* Winner=Mode->GetWinner()) Next.WinnerName=Winner->GetCompetitorName();
    Snapshot=MoveTemp(Next);
}
