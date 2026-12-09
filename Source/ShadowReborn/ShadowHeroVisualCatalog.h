#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShadowClassData.h"
#include "ShadowHeroVisualCatalog.generated.h"

class USkeletalMesh;
class UAnimSequence;

// Cosmetic only; never use an animation notify to apply gameplay damage.
UENUM(BlueprintType)
enum class EShadowVisualClip : uint8
{
    Idle, Walk, Run, Guard, Basic1, Basic2, Basic3, SkillQ, SkillE, SkillF, SkillR,
    Dodge, Death, Jump, Hurt, Stun, DodgeLeft, DodgeRight, DodgeBack
};

USTRUCT(BlueprintType)
struct FShadowVisualAnimation
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UAnimSequence> Sequence=nullptr;

    // Normalized point of contact in the authored clip.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.05",ClampMax="0.95"))
    float ImpactPhase=.5f;
};

USTRUCT(BlueprintType)
struct FShadowClassVisual
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    EShadowHeroClass HeroClass=EShadowHeroClass::Knight;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<USkeletalMesh> Mesh=nullptr;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector Location=FVector(0,0,-96);
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FRotator Rotation=FRotator(0,-90,0);
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.1",ClampMax="3.0"))
    float Scale=1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TMap<EShadowVisualClip,FShadowVisualAnimation> Clips;

    bool IsComplete() const;
};

UCLASS(BlueprintType)
class SHADOWREBORN_API UShadowHeroVisualCatalog : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FShadowClassVisual> Classes;

    const FShadowClassVisual* Find(EShadowHeroClass Class) const;
};

namespace ShadowVisualRules
{
    inline float Phase(float Now,float Start,float End)
    {
        return FMath::Clamp((Now-Start)/FMath::Max(.001f,End-Start),0.f,1.f);
    }

    inline float AttackPhase(float Now,float Start,float Hit,float End,float Impact)
    {
        Impact=FMath::Clamp(Impact,.05f,.95f);
        return Now<Hit?Phase(Now,Start,Hit)*Impact:
            Impact+Phase(Now,Hit,End)*(1.f-Impact);
    }

    inline EShadowVisualClip AttackClip(int32 Style)
    {
        return static_cast<EShadowVisualClip>(static_cast<uint8>(EShadowVisualClip::Basic1)+FMath::Clamp(Style,0,6));
    }

    inline EShadowVisualClip ChooseDodge(bool bRanged,double Side)
    {
        if (!bRanged) return EShadowVisualClip::Dodge;
        return Side>.5?EShadowVisualClip::DodgeRight:Side<-.5?EShadowVisualClip::DodgeLeft:EShadowVisualClip::DodgeBack;
    }
}
