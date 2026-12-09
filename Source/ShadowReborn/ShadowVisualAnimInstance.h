#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ShadowVisualAnimInstance.generated.h"

class UAnimSequence;

// Cosmetic contract for an authored AnimBlueprint: two explicit-time Sequence
// Evaluators -> Blend (Pose A, Pose B, CurrentWeight) -> output. Disable notifies
// in the evaluators (teleport to explicit time). Never use this for gameplay.
UCLASS(Blueprintable, Transient)
class SHADOWREBORN_API UShadowVisualAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient, BlueprintReadOnly, Category="Shadow Visual")
    TObjectPtr<UAnimSequence> PreviousSequence=nullptr;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Shadow Visual")
    TObjectPtr<UAnimSequence> CurrentSequence=nullptr;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Shadow Visual")
    float PreviousTime=0.f;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Shadow Visual")
    float CurrentTime=0.f;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Shadow Visual")
    float CurrentWeight=1.f;

    void SetVisualFrame(UAnimSequence* Previous,float PrevTime,UAnimSequence* Current,float Time,float Weight);
};
