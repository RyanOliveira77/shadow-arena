#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadowArena.generated.h"

class USceneComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class SHADOWREBORN_API AShadowArena : public AActor
{
    GENERATED_BODY()
public:
    AShadowArena();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    // Match clock (not time spent outside). Distances in Unreal centimeters.
    static constexpr float StageSeconds = 300.f;
    static constexpr int32 ClosingStages=5;
    static constexpr float ClosingSeconds=StageSeconds*ClosingStages;
    static float SecondsToNextStage(float Seconds);
    static constexpr float MapSize = 282800.f;
    static constexpr float HalfMapSize = MapSize*.5f;
    static constexpr float StartRadius = 200000.f;
    static constexpr float EndRadius = 500.f;
    static constexpr float MinOutsideDamage = .20f;
    static float RadiusAtTime(float Seconds);
    static float OutsideDamageAtTime(float Seconds);
    // Shared spatial rule: the boundary itself belongs to the safe zone.
    static bool IsOutsideRadius(const FVector& Offset,float Radius);
    static float DamageMultiplierAtPosition(const FVector& Offset,float Seconds);
    float GetMatchSeconds() const;
    void ResetMatchClock();
    float GetSafeRadius() const;
    bool IsOutsideSafeZone(const FVector& Position) const;
    float GetOutgoingDamageMultiplier(const FVector& Position) const;
    void BuildArena();
    FVector GetPlayerSpawn() const;
    TArray<FVector> GetEnemySpawns() const;
    FString GetDistrict(const FVector& WorldPosition) const;

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> ArenaRoot;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Ground;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> TerrainDetail;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> FoliageAccent;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Stone;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Wood;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Leaves;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Roof;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Path;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Rock;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> Ember;
    UPROPERTY(EditAnywhere, Category="Arena")
    int32 WorldSeed = 4217;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UInstancedStaticMeshComponent> ZoneRing;
    FVector LayoutOffset = FVector::ZeroVector;
    bool bBuilt = false;
    float MatchStartTime = 0.f;
    float LastRingRadius=-1.f;
    TArray<TWeakObjectPtr<UPointLightComponent>> BrazierLights;
    TArray<FTransform> EmberBaseTransforms;
    void UpdateSceneryAnimation();
    void BuildExpandedDistricts();
    void UpdateZoneRing();
    void AddBlock(UInstancedStaticMeshComponent* Mesh, FVector Position, FVector Size, FRotator Rotation = FRotator::ZeroRotator);
    void BuildRuins();
    void BuildVillage();
    void BuildForest();
    void BuildCourtyard();
    void BuildBoundary();
    void BuildOuterDistricts();
    void ColorMesh(UInstancedStaticMeshComponent* Mesh, FLinearColor Color);
    void BuildLighting();
};
