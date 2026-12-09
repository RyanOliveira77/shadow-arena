#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "ShadowLocalProfile.h"
#include "Interfaces/IHttpRequest.h"
#include "ShadowGameInstance.generated.h"

class UNetDriver;

enum class EShadowAuthAction : uint8 { Register, Login, Profile, Logout };

// Stores only generic status, never URL, password or server-supplied error text.
UCLASS()
class SHADOWREBORN_API UShadowGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
    const FString& GetConnectionNotice() const { return ConnectionNotice; }
    void ClearConnectionNotice() { ConnectionNotice.Reset(); }
    const UShadowLocalProfile* GetLocalProfile() const { return LocalProfile.Get(); }
    bool SetLocalDisplayName(const FString& Name);
    void RecordOfflineResult(bool bWon,int32 Kills,int32 Placement);
    bool WasProfileSaved() const { return bProfileSaved; }
    bool IsAuthBusy() const { return AuthRequest.IsValid(); }
    bool HasAuthSession() const;
    const FString& GetAuthStatus() const { return AuthStatus; }
    const FString& GetAccountName() const { return AccountName; }
    int32 GetAccountMatches() const { return AccountMatches; }
    int32 GetAccountWins() const { return AccountWins; }
    int32 GetAccountEliminations() const { return AccountEliminations; }
    void RegisterAccount(const FString& Username,const FString& Password,const FString& DisplayName);
    void LoginAccount(const FString& Username,const FString& Password);
    void RefreshAccount();
    void LogoutAccount();
private:
    UPROPERTY()
    TObjectPtr<UShadowLocalProfile> LocalProfile;
    bool bProfileSaved=false;
    bool bProfileReadOnly=false;
    bool SaveLocalProfile();
    void LoadLocalProfile();
    FHttpRequestPtr AuthRequest;
    FString AccessToken;
    int64 SessionExpiresAt=0;
    FString AuthStatus;
    FString AccountName;
    int32 AccountMatches=0,AccountWins=0,AccountEliminations=0;
    bool CanUseLocalAuth() const;
    void ClearAuthSession();
    void SendAuth(EShadowAuthAction Action,const FString& Body);
    void OnAuthComplete(FHttpRequestPtr Request,FHttpResponsePtr Response,bool bSuccess,EShadowAuthAction Action);
    FString ConnectionNotice;
    FDelegateHandle NetworkFailureHandle;
    FDelegateHandle TravelFailureHandle;
    void OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error);
    void OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error);
};
