#include "ShadowTrainingTarget.h"
#include "ShadowHero.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"

AShadowTrainingTarget::AShadowTrainingTarget()
{
    PrimaryActorTick.bCanEverTick = true;
    Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    SetRootComponent(Capsule);
    Capsule->InitCapsuleSize(38.f, 96.f);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Capsule);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.75f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Body->SetStaticMesh(Cube.Object);
}

void AShadowTrainingTarget::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Now = GetWorld()->GetTimeSeconds();
    if (Health <= 0.f)
    {
        if (Now >= RespawnAt)
        {
            Health = 180.f;
            SetActorHiddenInGame(false);
            SetActorEnableCollision(true);
            NextAttack = Now + 2.f;
        }
        return;
    }

    AShadowHero* Hero = Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Hero || Hero->Health <= 0.f) return;
    FVector Offset = Hero->GetActorLocation() - GetActorLocation();
    if (Offset.SizeSquared() > FMath::Square(175.f))
    {
        NextAttack = Now + 1.2f;
        return;
    }
    SetActorRotation(FRotator(0.f, Offset.Rotation().Yaw, 0.f));
    if (Now >= NextAttack)
    {
        NextAttack = Now + 1.8f;
        FHitResult Wall;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(this);
        Params.AddIgnoredActor(Hero);
        if (GetWorld()->LineTraceSingleByChannel(Wall, GetActorLocation(), Hero->GetActorLocation(), ECC_Visibility, Params)) return;
        UGameplayStatics::ApplyDamage(Hero, 16.f, nullptr, this, UDamageType::StaticClass());
        DrawDebugLine(GetWorld(), GetActorLocation(), Hero->GetActorLocation(), FColor::Red, false, 0.2f, 0, 3.f);
    }
}

float AShadowTrainingTarget::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (Health <= 0.f || DamageAmount <= 0.f) return 0.f;
    const float Actual = FMath::Min(Health, DamageAmount);
    Health -= Actual;
    DrawDebugSphere(GetWorld(), GetActorLocation(), 60.f, 12, FColor::Orange, false, 0.2f);
    if (Health <= 0.f)
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        RespawnAt = GetWorld()->GetTimeSeconds() + 3.f;
    }
    Super::TakeDamage(Actual, DamageEvent, EventInstigator, DamageCauser);
    return Actual;
}
