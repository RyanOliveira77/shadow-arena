#include "ShadowGameMode.h"
#include "ShadowHero.h"
#include "ShadowHUD.h"
#include "ShadowArena.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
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
    GetWorld()->GetTimerManager().SetTimerForNextTick(this,&AShadowGameMode::StartArena);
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

void AShadowGameMode::StartArena()
{
    AShadowHero* Hero=Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hero)
    {
        if (++SpawnAttempts<120)
            GetWorld()->GetTimerManager().SetTimerForNextTick(this,&AShadowGameMode::StartArena);
        return;
    }
    if (!bGenerateMedievalArena) { SpawnTrainingTarget(); return; }

    AShadowArena* Arena=nullptr;
    for (TActorIterator<AShadowArena> It(GetWorld());It;++It) { Arena=*It; break; }
    if (!Arena)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        // Separar a arena do piso e dos objetos do nivel de teste existente.
        const FVector Origin=Hero->GetActorLocation()+FVector(20000,0,-100);
        Arena=GetWorld()->SpawnActor<AShadowArena>(AShadowArena::StaticClass(),Origin,FRotator::ZeroRotator,Params);
    }
    if (!Arena) { SpawnTrainingTarget(); return; }
    Arena->BuildArena();
    ActiveArena=Arena;
    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->SetActorLocation(Arena->GetPlayerSpawn(),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->SetActorRotation(Arena->GetActorRotation());
    if (AController* Controller=Hero->GetController())
        Controller->SetControlRotation(FRotator(-8,Arena->GetActorRotation().Yaw,0));

    // Atores de treino colocados manualmente ficam intactos; evitar duplicatas proximas.
    for (const FVector& Position : Arena->GetEnemySpawns())
    {
        bool bOccupied=false;
        for (TActorIterator<AShadowTrainingTarget> It(GetWorld());It;++It)
            if (FVector::DistSquared(It->GetActorLocation(),Position)<FMath::Square(240.f)) { bOccupied=true; break; }
        if (bOccupied) continue;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
        GetWorld()->SpawnActor<AShadowTrainingTarget>(AShadowTrainingTarget::StaticClass(),Position,FRotator::ZeroRotator,Params);
    }
}

float AShadowGameMode::GetOutgoingDamageMultiplier(const FVector& Position) const
{
    return IsValid(ActiveArena) ? ActiveArena->GetOutgoingDamageMultiplier(Position) : 1.f;
}
