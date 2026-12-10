#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShadowHUD.generated.h"

class AShadowLegendaryChest;
class AShadowTrainingTarget;

UCLASS()
class SHADOWREBORN_API AShadowHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void DrawInventory(const class AShadowHero* Hero);
    void DrawCombatFeedback();
    void DrawKnightStatus(const class AShadowHero* Hero,float X,float Y);
    void RefreshMapActors();
    const AShadowTrainingTarget* FindNearbyMonster(const FVector& Position) const;
    void DrawSafeZoneRing(float X,float Y,float Side,float Radius,bool bNetwork);

    double NextMapActorRefresh=0.0;
    TArray<TWeakObjectPtr<AShadowLegendaryChest>> MapChests;
    TArray<TWeakObjectPtr<AShadowTrainingTarget>> MapMonsters;
};
