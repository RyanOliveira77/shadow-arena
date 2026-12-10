#pragma once
#include "CoreMinimal.h"

namespace ShadowBotRules
{
    inline constexpr float MinSteerInterval=.10f;
    inline constexpr float MaxSteerInterval=.15f;
    inline constexpr float GoalChangeDistance=100.f;
    inline constexpr float ArrivalDistance=65.f;

    inline bool HasArrived(const FVector& Here,const FVector& Goal)
    {
        return FVector::DistSquared2D(Here,Goal)<FMath::Square(ArrivalDistance);
    }

    inline bool NeedsSteering(float Now,float NextCheck,const FVector& Goal,const FVector& CachedGoal)
    {
        return Now>=NextCheck ||
            FVector::DistSquared2D(Goal,CachedGoal)>=FMath::Square(GoalChangeDistance);
    }

    inline bool ShouldRetreat(bool bRanged,bool bEnemyWindup,float Distance)
    {
        return bRanged && bEnemyWindup && Distance>0.f && Distance<400.f;
    }
}
