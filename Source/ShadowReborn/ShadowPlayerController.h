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
    UFUNCTION(Exec)
    void ShadowHostProtected(const FString& Code);
    UFUNCTION(Exec)
    void ShadowJoinProtected(const FString& Address,const FString& Code);
    static bool IsValidRoomCode(const FString& Code);
    UFUNCTION(Server,Reliable)
    void ServerRequestRematch();
    void LeaveNetworkLobby();
private:
    bool CanChangeNetworkLobby();
    void HostWithCode(const FString& Code);
    void JoinWithCode(const FString& Address,const FString& Code);
    double NextLobbyRequest=0.0;
};
