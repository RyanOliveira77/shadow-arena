#pragma once
#include "CoreMinimal.h"
#include "ShadowClassData.h"
#include "ShadowProgression.h"

namespace ShadowHitRules
{
    inline bool IsRadial(EShadowHeroClass Class,uint8 Style)
    {
        return (Class==EShadowHeroClass::Knight && Style==6) ||
            (Class==EShadowHeroClass::Fighter && (Style==4 || Style==6));
    }

    inline bool InRadialRange(const FVector& Offset,float Radius,float Height)
    {
        return FMath::Abs(Offset.Z)<=Height &&
            Offset.SizeSquared2D()<=FMath::Square(static_cast<double>(Radius));
    }

    inline float CriticalChance(float Bonus)
    {
        return FMath::Clamp(.05f+Bonus,0.f,.60f);
    }

    inline float Outgoing(float Base,int32 Level,float Attack,float Zone,float Passive,bool bCritical,float CriticalBonus)
    {
        if (!FMath::IsFinite(Base) || Base<=0.f) return 0.f;
        const float Crit=bCritical?1.5f+FMath::Max(0.f,CriticalBonus):1.f;
        const float Actual=Base*ShadowProgression::BasicMultiplier(FMath::Clamp(Level,1,ShadowProgression::MaxLevel))*
            (1.f+Attack)*FMath::Clamp(Zone,0.f,1.f)*Passive*Crit;
        return FMath::IsFinite(Actual)?FMath::Max(0.f,Actual):0.f;
    }

    inline float Incoming(float Amount,float Health,float Guard,float Protection,float ClassMultiplier)
    {
        if (!FMath::IsFinite(Amount) || Amount<=0.f || !FMath::IsFinite(Health) || Health<=0.f) return 0.f;
        const float Actual=Amount*Guard*(1.f-Protection)*ClassMultiplier;
        return FMath::IsFinite(Actual)?FMath::Clamp(Actual,0.f,Health):0.f;
    }
}
