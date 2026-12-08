#include "ShadowGameMode.h"
#include "ShadowHero.h"
#include "ShadowHUD.h"
#include "ShadowTrainingTarget.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AShadowGameMode::AShadowGameMode()
{
    DefaultPawnClass = AShadowHero::StaticClass();
    HUDClass = AShadowHUD::StaticClass();
}

void AShadowGameMode::StartPlay()
{
    Super::StartPlay();
    GetWorld()->GetTimerManager().SetTimerForNextTick(this,&AShadowGameMode::SpawnTrainingTarget);
}

void AShadowGameMode::SpawnTrainingTarget()
{
    for (TActorIterator<AShadowTrainingTarget> It(GetWorld()); It; ++It) return;
    AShadowHero* Hero = Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hero) return;
    const FVector Center = Hero->GetActorLocation()+Hero->GetActorForwardVector()*350.f;
    FHitResult Floor;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Hero);
    if (!GetWorld()->LineTraceSingleByChannel(Floor,Center+FVector(0,0,160),Center-FVector(0,0,500),ECC_Visibility,Params)) return;
    const FVector Spawn = Floor.ImpactPoint+FVector(0,0,98);
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    GetWorld()->SpawnActor<AShadowTrainingTarget>(AShadowTrainingTarget::StaticClass(),Spawn,FRotator::ZeroRotator,SpawnParams);
}
