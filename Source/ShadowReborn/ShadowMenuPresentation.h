#pragma once
#include "CoreMinimal.h"

namespace ShadowMenuPresentation
{
    inline FRotator CameraRotation(float Seconds,bool bLobby)
    {
        const float Phase=Seconds*(bLobby?.42f:.24f);
        return FRotator(-5.f+FMath::Sin(Phase)*2.f,180.f+FMath::Sin(Phase)*(bLobby?20.f:13.f),0.f);
    }
    inline float ArmLength(float Seconds,bool bLobby)
    {
        return (bLobby?320.f:390.f)+FMath::Sin(Seconds*.36f)*12.f;
    }
    inline FVector SocketOffset(bool bLobby)
    {
        return bLobby?FVector::ZeroVector:FVector(0,-115,0);
    }
}
