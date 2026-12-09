#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "ShadowLocalProfile.h"
#include "ShadowGameInstance.generated.h"

class UNetDriver;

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
private:
    UPROPERTY()
    TObjectPtr<UShadowLocalProfile> LocalProfile;
    bool bProfileSaved=false;
    bool bProfileReadOnly=false;
    bool SaveLocalProfile();
    void LoadLocalProfile();
    FString ConnectionNotice;
    FDelegateHandle NetworkFailureHandle;
    FDelegateHandle TravelFailureHandle;
    void OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error);
    void OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error);
};
