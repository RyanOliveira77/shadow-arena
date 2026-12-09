#pragma once
#include "CoreMinimal.h"

// Match-only progression. No account-level power advantages.
namespace ShadowProgression
{
    constexpr int32 MaxLevel=20;
    constexpr int32 MaxSkillRank=5;
    constexpr int32 XPToNext(int32 Level)
    {
        return Level>=1 && Level<MaxLevel ? 60+12*(Level-1) : 0;
    }
    constexpr int32 KillXP(int32 MonsterRank)
    {
        return MonsterRank>=2 ? 400 : MonsterRank==1 ? 180 : 60;
    }
    constexpr int32 RequiredLevel(int32 Index,int32 NewRank)
    {
        if (Index==3) return NewRank==1 ? 4 : NewRank==2 ? 7 : NewRank==3 ? 10 : NewRank==4 ? 15 : 20;
        return NewRank==1 ? 1 : NewRank==2 ? 2 : NewRank==3 ? 5 : NewRank==4 ? 10 : 15;
    }
    constexpr float HealthMultiplier(int32 Level) { return 1.f+.05f*(Level-1); }
    constexpr float BasicMultiplier(int32 Level) { return 1.f+.03f*(Level-1); }
    constexpr float SkillDamageMultiplier(int32 Rank) { return Rank>0 ? 1.f+.10f*(Rank-1) : 0.f; }
    constexpr float SkillCooldownMultiplier(int32 Rank) { return Rank>0 ? 1.f-.05f*(Rank-1) : 1.f; }
}
