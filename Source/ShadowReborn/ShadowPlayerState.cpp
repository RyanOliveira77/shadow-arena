#include "ShadowPlayerState.h"
#include "Net/UnrealNetwork.h"

void AShadowPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadowPlayerState,SelectedClass);
    DOREPLIFETIME(AShadowPlayerState,bReady);
    DOREPLIFETIME_CONDITION(AShadowPlayerState,AcceptedMatchConfirmation,COND_OwnerOnly);
}

void AShadowPlayerState::SelectLobbyClass(int32 Index)
{
    if (!HasAuthority() || Index<0 || Index>4) return;
    const EShadowHeroClass NewClass=static_cast<EShadowHeroClass>(Index);
    if (SelectedClass==NewClass) return;
    SelectedClass=NewClass;
    bReady=false;
    ForceNetUpdate();
}

void AShadowPlayerState::ToggleReady()
{
    if (!HasAuthority()) return;
    bReady=!bReady;
    ForceNetUpdate();
}

void AShadowPlayerState::ResetLobbyReady()
{
    if (!HasAuthority()) return;
    bReady=false;
    AcceptedMatchConfirmation.Invalidate();
    ForceNetUpdate();
}

void AShadowPlayerState::SetAcceptedMatchConfirmation(const FGuid& Id)
{
    if (!HasAuthority()) return;
    AcceptedMatchConfirmation=Id;
    ForceNetUpdate();
}
