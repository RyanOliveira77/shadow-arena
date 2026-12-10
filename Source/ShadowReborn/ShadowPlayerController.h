#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ShadowCombatFeedback.h"
#include "ShadowPlayerController.generated.h"

class FSocket;

struct FShadowLanRoom
{
    FString Address;
    int32 Humans=0;
    int32 FillTarget=10;
    bool bProtected=false;
};

enum class EShadowCodeEntry : uint8 { None, Host, Join };

UCLASS()
class SHADOWREBORN_API AShadowPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void PawnLeavingGame() override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    bool IsAccountMenuOpen() const { return bAccountMenuOpen; }
    bool IsRegisterMode() const { return bRegisterMode; }
    int32 GetAccountField() const { return AccountField; }
    const FString& GetAccountUsername() const { return AccountUsername; }
    const FString& GetAccountDisplayName() const { return AccountDisplayName; }
    int32 GetAccountPasswordLength() const { return AccountPassword.Len(); }
    bool IsInventoryOpen() const { return bInventoryOpen; }
    int32 GetInventorySelection() const { return InventorySelection; }
    // Server-originated cosmetic feedback; dropped packets never affect combat.
    UFUNCTION(Client,Unreliable)
    void ClientCombatFeedback(float Amount,FVector Position,FVector Origin,uint8 Style,uint8 ClassIndex,bool bCritical,bool bIncoming);
    const TArray<FShadowCombatFeedback>& GetCombatFeedback() const { return CombatFeedback; }
    void StartRoomSearch();
    void StopRoomSearch();
    const TArray<FShadowLanRoom>& GetDiscoveredRooms() const { return Rooms; }
    int32 GetSelectedRoomIndex() const { return SelectedRoom; }
    const FString& GetRoomBrowserStatus() const { return BrowserStatus; }
    EShadowCodeEntry GetCodeEntry() const { return CodeEntry; }
    int32 GetCodeLength() const { return TypedCode.Len(); }

    UFUNCTION(Server,Reliable)
    void ServerSelectLobbyClass(int32 Index);
    UFUNCTION(Server,Reliable)
    void ServerToggleLobbyReady();
    UFUNCTION(Server,Reliable)
    void ServerRespondToMatchConfirmation(const FGuid& ConfirmationId,bool bAccept);
    UFUNCTION(Exec)
    void ShadowJoin(const FString& Address);
    UFUNCTION(Exec)
    void ShadowHost();
    UFUNCTION(Exec)
    void ShadowProfileName(const FString& Name);
    UFUNCTION(Exec)
    void ShadowHostProtected(const FString& Code);
    UFUNCTION(Exec)
    void ShadowJoinProtected(const FString& Address,const FString& Code);
    static bool IsValidRoomCode(const FString& Code);
    UFUNCTION(Server,Reliable)
    void ServerRequestRematch();
    void LeaveNetworkLobby();
private:
    TArray<FShadowCombatFeedback> CombatFeedback;
    TWeakObjectPtr<APawn> FeedbackPawn;
    bool bInventoryOpen=false;
    bool bMenuCursorActive=false;
    void UpdateMenuCursor();
    bool HandleOfflineMenuClick(const FInputKeyEventArgs& Params);
    void OpenAccountMenu();
    bool HandleMatchConfirmationInput(const FInputKeyEventArgs& Params);
    void SetInventoryOpen(bool bOpen);
    int32 InventorySelection=0;
    bool bAccountMenuOpen=false;
    bool bRegisterMode=false;
    bool bAccountShift=false;
    int32 AccountField=0;
    FString AccountUsername,AccountPassword,AccountDisplayName;
    bool IsMainMenuOpen() const;
    bool HandleAccountKey(const FInputKeyEventArgs& Params);
    void CloseAccountMenu();
    bool CanChangeNetworkLobby();
    void HostWithCode(const FString& Code);
    void JoinWithCode(const FString& Address,const FString& Code);
    double NextLobbyRequest=0.0;
    FSocket* DiscoverySocket=nullptr;
    TArray<FShadowLanRoom> Rooms;
    FString SearchNonce;
    FString BrowserStatus;
    FString TypedCode;
    FString PendingJoinAddress;
    EShadowCodeEntry CodeEntry=EShadowCodeEntry::None;
    int32 SelectedRoom=0;
    double SearchEnds=0.0;
    double NextProbeAt=0.0;
    bool bAdvertiseAttempted=false;
    bool bBrowserWasOpen=false;
    void CloseDiscoverySocket();
    void TickLanDiscovery();
    void SendRoomProbe();
    void JoinSelectedRoom();
    bool IsRoomBrowserOpen() const;
};
