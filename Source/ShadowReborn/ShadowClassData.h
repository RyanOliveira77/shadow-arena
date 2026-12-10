#pragma once
#include "CoreMinimal.h"
#include "ShadowClassData.generated.h"

UENUM(BlueprintType)
enum class EShadowHeroClass : uint8
{
    Knight, Fighter, Assassin, Mage, Archer
};

// Native balance data: damage, reach/radius (cm), cooldown and timing (s).
struct FShadowSkill
{
    const TCHAR* Name;
    float Damage, Reach, Radius, Cooldown, Windup, Duration;
    float Stun=0.f;
    float Slow=0.f;
    bool bSingleTarget=false;
};

struct FShadowClassData
{
    const TCHAR* Name;
    const TCHAR* Passive;
    float Health, Walk, Sprint, GuardMultiplier, DamageTakenMultiplier;
    float BasicDamage[3];
    float BasicReach, BasicRadius, BasicDuration, BasicWindup;
    bool bRanged;
    FShadowSkill Skills[4];
};

const FShadowClassData& GetShadowClassData(EShadowHeroClass HeroClass);

namespace ShadowCombatRules
{
    // Only a horizontal direction or zero is accepted from a client. It never
    // specifies distance, destination, immunity or duration.
    inline bool IsValidDodgeIntent(const FVector& Intent)
    {
        return !Intent.ContainsNaN() && FMath::Abs(Intent.Z)<=.001 &&
            Intent.SizeSquared2D()<=1.01;
    }

    inline FVector ChooseDodgeDirection(bool bRanged,const FVector& Facing,const FVector& Intent)
    {
        FVector Forward=Facing.GetSafeNormal2D();
        if (Forward.IsNearlyZero()) Forward=FVector::ForwardVector;
        const FVector Direction=IsValidDodgeIntent(Intent)?Intent.GetSafeNormal2D():FVector::ZeroVector;
        if (!bRanged) return Direction.IsNearlyZero()?Forward:Direction;
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
        const double Side=FVector::DotProduct(Direction,Right);
        return FMath::Abs(Side)>.5?(Side>0?Right:-Right):-Forward;
    }

    inline bool IsDodgeProtected(float Now,float End,float Duration)
    {
        if (Duration<=0.f || End<=0.f || Now>=End) return false;
        const float Phase=1.f-(End-Now)/Duration;
        return Phase>=.20f && Phase<=.75f;
    }
}
