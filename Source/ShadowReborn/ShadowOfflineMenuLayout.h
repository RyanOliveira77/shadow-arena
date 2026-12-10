#pragma once

#include "CoreMinimal.h"
#include "Math/Box2D.h"

namespace ShadowOfflineMenuLayout
{
    inline FBox2D MainButton(float Width,float Height,int32 Index)
    {
        if (Index<2)
        {
            const FVector2D Origin(Width*.07f,Height*(.39f+Index*.105f));
            return FBox2D(Origin,Origin+FVector2D(Width*.29f,Height*.078f));
        }
        const FVector2D Origin(Width*(.07f+(Index-2)*.15f),Height*.675f);
        return FBox2D(Origin,Origin+FVector2D(Width*.14f,Height*.052f));
    }

    inline FBox2D ClassButton(float Width,float Height,int32 Index)
    {
        const FVector2D Origin(Width*(.045f+Index*.132f),Height*.845f);
        return FBox2D(Origin,Origin+FVector2D(Width*.122f,Height*.105f));
    }

    inline FBox2D LobbyButton(float Width,float Height,int32 Index)
    {
        const FVector2D Origin(Width*(.735f+Index*.112f),Height*.865f);
        return FBox2D(Origin,Origin+FVector2D(Width*.102f,Height*.065f));
    }
}
