#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShadowClassData.h"
#include "ShadowVisualAnimInstance.h"
#include "ShadowHeroVisualCatalog.generated.h"

class USkeletalMesh;
class UAnimSequence;
class UStaticMesh;
class UMaterialInterface;
class UShadowVisualAnimInstance;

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

// Optional static equipment. The socket/bone belongs to the reviewed skeletal mesh.
USTRUCT(BlueprintType)
struct FShadowVisualAttachment
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMesh> Mesh=nullptr;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Socket=NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FTransform Offset=FTransform::Identity;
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
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FShadowVisualAttachment RightHand;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FShadowVisualAttachment LeftHand;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TMap<FName,TObjectPtr<UMaterialInterface>> MaterialOverrides;
    // Optional authored AnimBP derived from UShadowVisualAnimInstance.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TSubclassOf<UShadowVisualAnimInstance> BlendAnimClass;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.0",ClampMax="0.25"))
    float BlendSeconds=.12f;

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
    inline float BlendAlpha(float Elapsed,float Duration)
    {
        if (Duration<=0.f) return 1.f;
        const float T=FMath::Clamp(Elapsed/Duration,0.f,1.f);
        return T*T*(3.f-2.f*T);
    }

    inline float TransitionDuration(float Requested,bool bAttack,bool bDodge,float Windup)
    {
        const float Duration=FMath::Clamp(Requested,0.f,.25f);
        if (bAttack) return FMath::Min(Duration,FMath::Max(0.f,Windup*.5f));
        return bDodge?FMath::Min(Duration,.05f):Duration;
    }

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
