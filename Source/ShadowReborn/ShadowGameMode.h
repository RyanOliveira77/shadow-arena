#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShadowGameMode.generated.h"

UCLASS()
class SHADOWREBORN_API AShadowGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShadowGameMode();
    virtual void StartPlay() override;
protected:
    UPROPERTY(EditDefaultsOnly, Category="Arena")
    bool bGenerateMedievalArena = true;
private:
    int32 SpawnAttempts = 0;
    void SpawnTrainingTarget();
    void StartArena();
};
