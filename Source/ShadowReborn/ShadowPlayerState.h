#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ShadowClassData.h"
#include "ShadowPlayerState.generated.h"

UCLASS()
class SHADOWREBORN_API AShadowPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    EShadowHeroClass GetSelectedClass() const { return SelectedClass; }
    bool IsReady() const { return bReady; }
    void SelectLobbyClass(int32 Index);
    void ToggleReady();
    void ResetLobbyReady();
    void SetAcceptedMatchConfirmation(const FGuid& Id);
    bool HasAcceptedMatchConfirmation(const FGuid& Id) const { return Id.IsValid() && AcceptedMatchConfirmation==Id; }
private:
    UPROPERTY(Replicated)
    EShadowHeroClass SelectedClass=EShadowHeroClass::Knight;
    UPROPERTY(Replicated)
    bool bReady=false;
    UPROPERTY(Replicated)
    FGuid AcceptedMatchConfirmation;
};
