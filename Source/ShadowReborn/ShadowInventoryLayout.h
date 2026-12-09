#pragma once
#include "CoreMinimal.h"
struct FShadowInventoryLayout
{
    float X,Y,Width,Height,RowHeight;
    FShadowInventoryLayout(float W,float H):X(W*.24f),Y(H*.10f),Width(W*.74f),Height(H*.80f),RowHeight(Height*.085f){}
    float RowY(int32 Index) const { return Y+Height*.16f+Index*RowHeight; }
    float ButtonY() const { return Y+Height*.86f; }
    float ButtonWidth() const { return (Width-32.f)/3.f; }
    float ButtonX(int32 Index) const { return X+8.f+Index*(ButtonWidth()+8.f); }
    float ButtonHeight() const { return Height*.075f; }
    int32 HitRow(float PX,float PY,int32 Count) const
    {
        if (RowHeight<=0.f || PX<X+6.f || PX>=X+Width-6.f || PY<RowY(0)) return INDEX_NONE;
        const int32 I=FMath::FloorToInt((PY-RowY(0))/RowHeight);
        return I>=0 && I<Count && PY<RowY(I)+RowHeight-2.f?I:INDEX_NONE;
    }
    int32 HitButton(float PX,float PY) const
    {
        if (PY<ButtonY() || PY>=ButtonY()+ButtonHeight()) return INDEX_NONE;
        for (int32 I=0;I<3;++I)
            if (PX>=ButtonX(I) && PX<ButtonX(I)+ButtonWidth()) return I;
        return INDEX_NONE;
    }
};
