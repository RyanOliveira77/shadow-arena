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

bool AShadowPlayerController::IsValidRoomCode(const FString& Code)
{
    if (Code.Len()<6 || Code.Len()>32) return false;
    for (TCHAR C : Code)
        if (!((C>='A' && C<='Z') || (C>='a' && C<='z') || (C>='0' && C<='9') || C=='-' || C=='_')) return false;
    return true;
}

void AShadowPlayerController::ShadowHost() { HostWithCode(FString()); }
void AShadowPlayerController::ShadowHostProtected(const FString& Code)
{
    if (!IsValidRoomCode(Code)) { ClientMessage(TEXT("Codigo: 6 a 32 letras, numeros, hifen ou sublinhado.")); return; }
    HostWithCode(Code);
}

void AShadowPlayerController::HostWithCode(const FString& Code)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    FString Options=TEXT("listen?ShadowRoom=1");
    if (!Code.IsEmpty()) Options+=TEXT("?ShadowCode=")+Code;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true,Options);
}

void AShadowPlayerController::ShadowJoin(const FString& Address) { JoinWithCode(Address,FString()); }
void AShadowPlayerController::ShadowJoinProtected(const FString& Address,const FString& Code)
{
    if (!IsValidRoomCode(Code)) { ClientMessage(TEXT("Codigo invalido.")); return; }
    JoinWithCode(Address,Code);
}

void AShadowPlayerController::JoinWithCode(const FString& Address,const FString& Code)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone || Address.IsEmpty() || Address.Len()>128) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    for (TCHAR C : Address)
        if (!(FChar::IsAlnum(C) || C==TEXT('.') || C==TEXT('-') || C==TEXT(':'))) return;
    const FString URL=Code.IsEmpty()?Address:Address+TEXT("?ShadowCode=")+Code;
    ClientTravel(URL,TRAVEL_Absolute);
}

void AShadowPlayerController::ServerRequestRematch_Implementation()
{
    // Only the local listen-server host may reset the completed round.
    if (!IsLocalController() || GetNetMode()!=NM_ListenServer) return;
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>())
        Mode->ReturnNetworkPlayersToLobby();
}

void AShadowPlayerController::LeaveNetworkLobby()
{
    if (!IsLocalController() || GetNetMode()==NM_Standalone) return;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true);
}
