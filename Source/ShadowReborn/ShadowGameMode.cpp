#include "ShadowGameMode.h"
#include "ShadowHero.h"

AShadowGameMode::AShadowGameMode()
{
    DefaultPawnClass = AShadowHero::StaticClass();
}
