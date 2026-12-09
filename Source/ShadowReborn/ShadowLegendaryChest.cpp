#include "ShadowLegendaryChest.h"
#include "ShadowGameMode.h"
#include "ShadowHero.h"
#include "ShadowLoot.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AShadowLegendaryChest::AShadowLegendaryChest()
{
    PrimaryActorTick.bCanEverTick=false;
    ChestRoot=CreateDefaultSubobject<USceneComponent>(TEXT("ChestRoot"));
    SetRootComponent(ChestRoot);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto MakePart=[this](FName Name,USceneComponent* Parent,FVector Position,FVector Size)
    {
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocation(Position);
        Part->SetRelativeScale3D(Size/100.f);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Part;
    };
    Body=MakePart(TEXT("Body"),ChestRoot,FVector(0,0,25),FVector(100,75,50));
    LidPivot=CreateDefaultSubobject<USceneComponent>(TEXT("LidPivot"));
    LidPivot->SetupAttachment(ChestRoot);
    LidPivot->SetRelativeLocation(FVector(-50,0,50));
    Lid=MakePart(TEXT("Lid"),LidPivot,FVector(50,0,8),FVector(110,82,16));
    Lock=MakePart(TEXT("Lock"),LidPivot,FVector(103,0,-4),FVector(8,22,24));
    if (Cube.Succeeded())
    {
        Body->SetStaticMesh(Cube.Object);
        Lid->SetStaticMesh(Cube.Object);
        Lock->SetStaticMesh(Cube.Object);
    }
    Glow=CreateDefaultSubobject<UPointLightComponent>(TEXT("LegendaryGlow"));
    Glow->SetupAttachment(ChestRoot);
    Glow->SetRelativeLocation(FVector(0,0,100));
    Glow->SetLightColor(FLinearColor(1.f,.55f,.08f));
    Glow->SetIntensity(450.f);
    Glow->SetAttenuationRadius(300.f);
    Glow->SetCastShadows(false);
}

bool AShadowLegendaryChest::CanInteract(const AShadowHero* Hero) const
{
    if (bOpened || !IsValid(Hero) || Hero->Health<=0.f || !GetWorld()) return false;
    const FVector Center=GetActorLocation()+FVector(0,0,45);
    if (FVector::DistSquared(Hero->GetActorLocation(),Center)>FMath::Square(250.f)) return false;
    FHitResult Wall;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    Params.AddIgnoredActor(Hero);
    return !GetWorld()->LineTraceSingleByChannel(Wall,Hero->GetActorLocation(),Center,ECC_Visibility,Params);
}

bool AShadowLegendaryChest::TryOpen(AShadowHero* Hero)
{
    if (!HasAuthority() || !CanInteract(Hero)) return false;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->GetLegendaryChest()!=this) return false;

    // Reserve before spawning a reward; release only if spawning fails.
    bOpened=true;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AShadowLoot* Reward=GetWorld()->SpawnActor<AShadowLoot>(AShadowLoot::StaticClass(),
        GetActorLocation()+FVector(0,0,90),FRotator::ZeroRotator,Params);
    if (!IsValid(Reward)) { bOpened=false; return false; }

    // Exactly one legendary equipment item. No potion or lower tier.
    Reward->InitializeLoot(FMath::RandBool()?EShadowLootKind::Weapon:EShadowLootKind::Armor,5);
    LidPivot->SetRelativeRotation(FRotator(105.f,0,0));
    Glow->SetVisibility(false);
    return true;
}
