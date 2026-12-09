#pragma once
#include "CoreMinimal.h"

namespace ShadowFeedbackRules
{
    constexpr int32 MaxEvents=32;
    constexpr float Lifetime=0.9f;
    constexpr float EffectLifetime=0.18f;
    inline bool IsValidEvent(float Amount,const FVector& Position,const FVector& Origin,uint8 Style,uint8 ClassIndex)
    {
        return FMath::IsFinite(Amount) && Amount>=0.f && Amount<=100000.f &&
            !Position.ContainsNaN() && !Origin.ContainsNaN() && Style<=6 && ClassIndex<=4;
    }
    inline FLinearColor ClassColor(uint8 ClassIndex,bool bSkill)
    {
        if (!bSkill) return FLinearColor(1.f,.84f,.50f);
        switch (ClassIndex)
        {
            case 0: return FLinearColor(1.f,.73f,.25f);
            case 1: return FLinearColor(1.f,.38f,.15f);
            case 2: return FLinearColor(.74f,.38f,1.f);
            case 3: return FLinearColor(.28f,.72f,1.f);
            default: return FLinearColor(.63f,1.f,.28f);
        }
    }
};

struct FShadowCombatFeedback
{
    float Amount=0.f;
    FVector Position=FVector::ZeroVector;
    FVector Origin=FVector::ZeroVector;
    float CreatedAt=0.f;
    uint8 Style=0;
    uint8 ClassIndex=0;
    bool bCritical=false;
    bool bIncoming=false;
};
