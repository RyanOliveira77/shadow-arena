#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShadowHUD.generated.h"

UCLASS()
class SHADOWREBORN_API AShadowHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void DrawInventory(const class AShadowHero* Hero);
    void DrawCombatFeedback();
};
