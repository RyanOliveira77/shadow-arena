#include "ShadowPlayerController.h"
#include "ShadowPlayerState.h"
#include "ShadowGameMode.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

bool AShadowPlayerController::CanChangeNetworkLobby()
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!HasAuthority() || !Mode || !Mode->IsNetworkLobby() || Mode->HasMatchStarted()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextLobbyRequest) return false;
    NextLobbyRequest=Now+.15;
    return true;
}

void AShadowPlayerController::ServerSelectLobbyClass_Implementation(int32 Index)
{
    if (Index<0 || Index>4 || !CanChangeNetworkLobby()) return;
    if (AShadowPlayerState* State=GetPlayerState<AShadowPlayerState>()) State->SelectLobbyClass(Index);
}

void AShadowPlayerController::ServerToggleLobbyReady_Implementation()
{
    if (!CanChangeNetworkLobby()) return;
    if (AShadowPlayerState* State=GetPlayerState<AShadowPlayerState>()) State->ToggleReady();
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->TryStartNetworkMatch();
}

void AShadowPlayerController::ShadowHost()
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true,TEXT("listen?ShadowRoom=1"));
}

void AShadowPlayerController::ShadowJoin(const FString& Address)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone || Address.IsEmpty() || Address.Len()>128) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    // Accept only a direct IPv4/hostname with an optional port; no travel options.
    for (TCHAR C : Address)
        if (!(FChar::IsAlnum(C) || C==TEXT('.') || C==TEXT('-') || C==TEXT(':'))) return;
    ClientTravel(Address,TRAVEL_Absolute);
}

void AShadowPlayerController::LeaveNetworkLobby()
{
    if (!IsLocalController() || GetNetMode()==NM_Standalone) return;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true);
}
