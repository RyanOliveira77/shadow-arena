#pragma once

#include "CoreMinimal.h"

namespace ShadowKnightRules
{
    constexpr float AdvanceReduction=.85f;
    constexpr float LungeDistance=150.f;
    constexpr float LungeReadyTime=3.f;
    constexpr float LungeCooldown=8.f;
    constexpr float QGap=1.f;
    constexpr float QWindow=1.f;
    constexpr float QCooldown=12.f;
    constexpr float QSlowTime=.6f;
    constexpr float QSlowFactor=.8f;
    constexpr float DashDistance=280.f;
    constexpr float DashShield=30.f;
    constexpr float ShoutShield=30.f;
    constexpr float ShoutDuration=2.f;
    constexpr float TauntDuration=1.5f;
    constexpr float ShoutDamageFactor=.85f;
    constexpr float MaxCharge=100.f;
    constexpr float ChargeIdleTime=6.f;
    constexpr float ChargeDecayTime=12.f;
    constexpr float MaxChargeBonusDamage=35.f;
    constexpr float RDot=.35f;

    inline float QMultiplier(int32 Step)
    {
        return 1.f+.3f*FMath::Clamp(Step-1,0,2);
    }

    inline float ChargeGain(float HealthDamage,float Absorbed)
    {
        return FMath::Max(0.f,HealthDamage)*.65f+FMath::Max(0.f,Absorbed)*.5f;
    }

    inline float DecayCharge(float Charge,float Now,float Previous,float LastCombat)
    {
        return FMath::Max(0.f,Charge-(MaxCharge/ChargeDecayTime)*
            FMath::Max(0.f,Now-FMath::Max(Previous,LastCombat+ChargeIdleTime)));
    }
}
