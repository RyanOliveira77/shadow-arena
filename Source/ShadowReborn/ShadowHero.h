#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShadowHero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputComponent;

UCLASS()
class SHADOWREBORN_API AShadowHero : public ACharacter
{
    GENERATED_BODY()

public:
    AShadowHero();
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Prototype")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Prototype")
    TObjectPtr<UStaticMeshComponent> Head;

    UPROPERTY(EditDefaultsOnly, Category="Movement")
    float WalkSpeed = 480.f;

    UPROPERTY(EditDefaultsOnly, Category="Movement")
    float SprintSpeed = 720.f;

private:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StopSprint();
};
