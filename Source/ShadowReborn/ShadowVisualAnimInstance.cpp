#include "ShadowVisualAnimInstance.h"
#include "Animation/AnimSequence.h"

void UShadowVisualAnimInstance::SetVisualFrame(UAnimSequence* Previous,float PrevTime,UAnimSequence* Current,float Time,float Weight)
{
    PreviousSequence=Previous?Previous:Current;
    CurrentSequence=Current;
    PreviousTime=PrevTime;
    CurrentTime=Time;
    CurrentWeight=FMath::Clamp(Weight,0.f,1.f);
}
