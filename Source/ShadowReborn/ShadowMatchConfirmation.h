#pragma once

#include "CoreMinimal.h"
#include "Math/Box2D.h"

namespace ShadowMatchConfirmation
{
    constexpr float Duration=15.f;

    inline bool CanRespond(const FGuid& Current,const FGuid& Reply,double Now,double Deadline)
    {
        return Current.IsValid() && Current==Reply && Now<Deadline;
    }

    inline bool IsUnanimous(int32 Accepted,int32 Expected)
    {
        return Expected>0 && Accepted==Expected;
    }

    inline FBox2D Panel(float Width,float Height)
    {
        const FVector2D Size(FMath::Min(460.f,Width*.90f),246.f);
        const FVector2D Origin=(FVector2D(Width,Height)-Size)*.5;
        return FBox2D(Origin,Origin+Size);
    }

    inline FBox2D Button(const FBox2D& Panel,bool bAccept)
    {
        const double Middle=(Panel.Min.X+Panel.Max.X)*.5;
        return FBox2D(FVector2D(bAccept?Panel.Min.X+24:Middle+6,Panel.Min.Y+159),
            FVector2D(bAccept?Middle-6:Panel.Max.X-24,Panel.Min.Y+201));
    }
}
