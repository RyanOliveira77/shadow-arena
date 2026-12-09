#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShadowPlayerController.generated.h"

UCLASS()
class SHADOWREBORN_API AShadowPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    UFUNCTION(Server,Reliable)
    void ServerSelectLobbyClass(int32 Index);
    UFUNCTION(Server,Reliable)
    void ServerToggleLobbyReady();
    UFUNCTION(Exec)
    void ShadowJoin(const FString& Address);
    UFUNCTION(Exec)
    void ShadowHost();
    void LeaveNetworkLobby();
private:
    bool CanChangeNetworkLobby();
    double NextLobbyRequest=0.0;
};
