#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadowArena.generated.h"

class USceneComponent;
class UInstancedStaticMeshComponent;

UCLASS()
class SHADOWREBORN_API AShadowArena : public AActor
{
    GENERATED_BODY()
public:
    AShadowArena();
    virtual void BeginPlay() override;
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
    bool bBuilt = false;
    void AddBlock(UInstancedStaticMeshComponent* Mesh, FVector Position, FVector Size, FRotator Rotation = FRotator::ZeroRotator);
    void BuildRuins();
    void BuildVillage();
    void BuildForest();
    void BuildCourtyard();
    void BuildBoundary();
    void ColorMesh(UInstancedStaticMeshComponent* Mesh, FLinearColor Color);
    void BuildLighting();
};
