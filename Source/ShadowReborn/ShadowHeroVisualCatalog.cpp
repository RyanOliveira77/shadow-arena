#include "ShadowHeroVisualCatalog.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"

bool FShadowClassVisual::IsComplete() const
{
    if (!Mesh || !Mesh->GetSkeleton() || Location.ContainsNaN() || Rotation.ContainsNaN() ||
        !FMath::IsFinite(Scale) || Scale<.1f || Scale>3.f || !FMath::IsFinite(BlendSeconds) || BlendSeconds<0.f || BlendSeconds>.25f) return false;
    // Idle through Death are mandatory. Optional directional/hit/jump clips may be absent.
    for (uint8 I=0;I<=static_cast<uint8>(EShadowVisualClip::Death);++I)
    {
        const FShadowVisualAnimation* Clip=Clips.Find(static_cast<EShadowVisualClip>(I));
        if (!Clip || !Clip->Sequence) return false;
    }
    for (const auto& Pair : Clips)
    {
        const FShadowVisualAnimation& Clip=Pair.Value;
        if (!Clip.Sequence || Clip.Sequence->GetSkeleton()!=Mesh->GetSkeleton() ||
            Clip.Sequence->GetPlayLength()<=0.f || Clip.Sequence->HasRootMotion() ||
            !FMath::IsFinite(Clip.ImpactPhase) || Clip.ImpactPhase<.05f || Clip.ImpactPhase>.95f)
            return false;
    }
    return true;
}

const FShadowClassVisual* UShadowHeroVisualCatalog::Find(EShadowHeroClass Class) const
{
    const FShadowClassVisual* Found=nullptr;
    for (const FShadowClassVisual& Entry : Classes)
        if (Entry.HeroClass==Class)
        {
            if (Found) return nullptr; // Ambiguous assignment.
            Found=&Entry;
        }
    return Found && Found->IsComplete()?Found:nullptr;
}
