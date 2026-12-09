#pragma once
#include "CoreMinimal.h"
#include "ShadowClassData.generated.h"

UENUM(BlueprintType)
enum class EShadowHeroClass : uint8
{
    Knight, Fighter, Assassin, Mage, Archer
};

// Native balance data: damage, reach/radius (cm), stamina, cooldown and timing (s).
struct FShadowSkill
{
    const TCHAR* Name;
    float Damage, Reach, Radius, Cost, Cooldown, Windup, Duration;
    float Stun=0.f;
    float Slow=0.f;
    bool bSingleTarget=false;
};

struct FShadowClassData
{
    const TCHAR* Name;
    const TCHAR* Passive;
    float Health, Walk, Sprint, Regen, GuardMultiplier, DamageTakenMultiplier;
    float DodgeCost, DodgeSpeed;
    float BasicDamage[3];
    float BasicReach, BasicRadius, BasicDuration, BasicWindup;
    bool bRanged;
    FShadowSkill Skills[4];
};

const FShadowClassData& GetShadowClassData(EShadowHeroClass HeroClass);
