#include "ShadowTrainingTarget.h"
#include "ShadowKnightRules.h"
#include "ShadowHero.h"
#include "ShadowGameMode.h"
#include "ShadowGameState.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "ShadowLoot.h"
#include "ShadowProgression.h"
#include "GameFramework/Controller.h"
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
    bReplicates=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(15.f);
    SetNetCullDistanceSquared(FMath::Square(12000.f));
    Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    SetRootComponent(Capsule);
    Capsule->InitCapsuleSize(38.f, 96.f);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    Capsule->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Capsule);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.75f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Body->SetStaticMesh(Cube.Object);
    Body->SetRelativeLocation(FVector(0,0,-15));
    Body->SetRelativeScale3D(FVector(.55,.62,1.25));
    Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
    Head->SetupAttachment(Capsule);
    Head->SetRelativeLocation(FVector(0,0,62));
    Head->SetRelativeScale3D(FVector(.40));
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Head->SetStaticMesh(Sphere.Object);
    Weapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Weapon"));
    Weapon->SetupAttachment(Capsule);
    Weapon->SetRelativeLocation(FVector(38,43,5));
    Weapon->SetRelativeScale3D(FVector(.95,.14,.10));
    Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (Cube.Succeeded()) Weapon->SetStaticMesh(Cube.Object);
}

void AShadowTrainingTarget::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority()) ConfigureRank();
    else OnRepMonsterState();
    HomeLocation = GetActorLocation();
    NextAttack = GetWorld()->GetTimeSeconds()+1.f;
    NextTargetSearch=GetWorld()->GetTimeSeconds()+FMath::FRandRange(0.f,.25f);
}

bool AShadowTrainingTarget::IsStaggered() const
{
    return GetWorld() && MonsterClock()<StaggerUntil;
}

bool AShadowTrainingTarget::HasSightTo(const AActor* Other) const
{
    if (!IsValid(Other)) return false;
    FHitResult Wall;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    Params.AddIgnoredActor(Other);
    return !GetWorld()->LineTraceSingleByChannel(Wall,GetActorLocation(),Other->GetActorLocation(),ECC_Visibility,Params);
}

bool AShadowTrainingTarget::MoveOnFloor(FVector Direction, float DeltaSeconds)
{
    Direction = Direction.GetSafeNormal2D();
    if (Direction.IsNearlyZero()) return false;
    const FVector Current = GetActorLocation();
    const float Now=GetWorld()->GetTimeSeconds();
    const float SlowFactor=Now<SlowedUntil?.65f:Now<KnightSlowedUntil?ShadowKnightRules::QSlowFactor:1.f;
    const FVector Next = Current+Direction*ChaseSpeed*SlowFactor*FMath::Min(DeltaSeconds,.05f);
    FHitResult Floor;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    if (!GetWorld()->LineTraceSingleByChannel(Floor,Next+FVector(0,0,30),Next-FVector(0,0,155),ECC_Visibility,Params)) return false;
    if (Floor.ImpactNormal.Z < .65f) return false;
    const float TargetZ = Floor.ImpactPoint.Z+Capsule->GetScaledCapsuleHalfHeight()+2.f;
    if (FMath::Abs(TargetZ-Current.Z)>35.f) return false;
    FHitResult Obstacle;
    AddActorWorldOffset(FVector(Next.X-Current.X,Next.Y-Current.Y,TargetZ-Current.Z),true,&Obstacle);
    return !Obstacle.bBlockingHit;
}

void AShadowTrainingTarget::RefreshChaseTarget(float Now)
{
    if (Now<NextTargetSearch) return;
    NextTargetSearch=Now+FMath::FRandRange(.20f,.30f);
    ChaseTarget.Reset();
    if (AShadowHero* Provoker=KnightTauntSource.Get(); Now<KnightTauntedUntil && Provoker &&
        Provoker->bClassSelected && Provoker->Health>0.f &&
        FVector::DistSquared2D(GetActorLocation(),Provoker->GetActorLocation())<=FMath::Square(AggroRange) &&
        FMath::Abs(Provoker->GetActorLocation().Z-GetActorLocation().Z)<200.f && HasSightTo(Provoker))
    {
        ChaseTarget=Provoker;
        return;
    }
    double Best=FMath::Square(AggroRange);
    const FVector Here=GetActorLocation();
    for (TActorIterator<AShadowHero> It(GetWorld());It;++It)
    {
        if (!It->bClassSelected || It->Health<=0.f) continue;
        const FVector Offset=It->GetActorLocation()-Here;
        if (FMath::Abs(Offset.Z)>=200.f) continue;
        const double D=Offset.SizeSquared2D();
        if (D<Best && HasSightTo(*It)) { Best=D; ChaseTarget=*It; }
    }
}

void AShadowTrainingTarget::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority()) { UpdateNetworkPose(); return; }
    const float Now=GetWorld()->GetTimeSeconds();
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->IsMatchFinished()) return;
    if (Health<=0.f)
    {
        if (Rank!=EShadowMonsterRank::Common || Now<RespawnAt) return;
        // Only search when a respawn is due. Respect all nearby live heroes,
        // including those behind walls, and retry occupied homes at 2 Hz.
        RespawnAt=Now+.5f;
        for (TActorIterator<AShadowHero> It(GetWorld());It;++It)
            if (It->bClassSelected && It->Health>0.f &&
                FVector::DistSquared(It->GetActorLocation(),HomeLocation)<=FMath::Square(120.f)) return;
        {
            FCollisionQueryParams RespawnParams;
            RespawnParams.AddIgnoredActor(this);
            if (GetWorld()->OverlapBlockingTestByProfile(HomeLocation,FQuat::Identity,TEXT("Pawn"),
                FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()),
                RespawnParams)) return;
            SetActorLocation(HomeLocation,false,nullptr,ETeleportType::TeleportPhysics);
            Health=MaxHealth;
            AttackCounter=0;
            AttackTarget.Reset();
            ChaseTarget.Reset();
            NextTargetSearch=Now+FMath::FRandRange(0.f,.25f);
            bHeavyAttack=false;
            bWindingUp=false;
            StaggerUntil=SlowedUntil=NextControlAt=0.f;
            KnightSlowedUntil=KnightWeakenedUntil=KnightTauntedUntil=0.f;
            KnightTauntSource.Reset();
            SetActorHiddenInGame(false);
            SetActorEnableCollision(true);
            NextAttack=Now+2.f;
            ForceNetUpdate();
        }
        return;
    }
    if (Now<StaggerUntil)
    {
        Body->SetRelativeRotation(FRotator(-12,0,0));
        Weapon->SetRelativeRotation(FRotator(-25,0,0));
        return;
    }

    if (!bWindingUp) RefreshChaseTarget(Now);
    AShadowHero* Hero=bWindingUp?AttackTarget.Get():ChaseTarget.Get();
    Body->SetRelativeRotation(FRotator::ZeroRotator);
    Weapon->SetRelativeRotation(FRotator::ZeroRotator);
    const bool bHeroAlive=IsValid(Hero) && Hero->bClassSelected && Hero->Health>0.f;
    const FVector Offset=bHeroAlive ? Hero->GetActorLocation()-GetActorLocation() : FVector::ZeroVector;
    const bool bInRange=bHeroAlive && Offset.SizeSquared2D()<=FMath::Square(AttackReach) && FMath::Abs(Offset.Z)<160.f;
    if (bWindingUp)
    {
        const float Progress=1.f-FMath::Clamp((ImpactAt-Now)/CurrentWindup,0.f,1.f);
        Weapon->SetRelativeRotation(FRotator(0,FMath::Lerp(-100.f,45.f,Progress),0));
        Body->SetRelativeRotation(FRotator(-8.f,0,0));
        if (GetNetMode()!=NM_DedicatedServer)
            DrawDebugCircle(GetWorld(),GetActorLocation()-FVector(0,0,92),CurrentReach,48,bHeavyAttack?FColor::Red:FColor::Orange,false,0.f,0,2.f,FVector::ForwardVector,FVector::RightVector,false);
        if (Now>=ImpactAt)
        {
            bWindingUp=false;
            NextAttack=Now+RecoveryDuration+(bHeavyAttack?.65f:0.f);
            const bool bHitRange=bHeroAlive && Offset.SizeSquared2D()<=FMath::Square(CurrentReach) && FMath::Abs(Offset.Z)<160.f;
            const float ShoutFactor=Now<KnightWeakenedUntil?ShadowKnightRules::ShoutDamageFactor:1.f;
            if (bHeavyAttack)
            {
                for (TActorIterator<AShadowHero> It(GetWorld());It;++It)
                {
                    if (Mode && Mode->IsMatchFinished()) break;
                    AShadowHero* Victim=*It;
                    const FVector Delta=Victim->GetActorLocation()-GetActorLocation();
                    if (Victim->bClassSelected && Victim->Health>0.f && Delta.SizeSquared2D()<=FMath::Square(CurrentReach)
                        && FMath::Abs(Delta.Z)<160.f && HasSightTo(Victim))
                        UGameplayStatics::ApplyDamage(Victim,BaseDamage*1.6f*ShoutFactor,nullptr,this,UDamageType::StaticClass());
                }
            }
            else if (bHitRange && HasSightTo(Hero) && FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal2D())>.25f)
            {
                UGameplayStatics::ApplyDamage(Hero,BaseDamage*ShoutFactor,nullptr,this,UDamageType::StaticClass());
                if (GetNetMode()!=NM_DedicatedServer && IsValid(Hero))
                    DrawDebugLine(GetWorld(),GetActorLocation(),Hero->GetActorLocation(),FColor::Red,false,.2f,0,3.f);
            }
            AttackTarget.Reset();
        }
        return;
    }
    if (bHeroAlive && Offset.SizeSquared2D()<=FMath::Square(AggroRange) &&
        FVector::DistSquared2D(GetActorLocation(),HomeLocation)<FMath::Square(AggroRange*1.5f) &&
        FMath::Abs(Offset.Z)<200.f)
    {
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,Offset.Rotation().Yaw,0),DeltaSeconds,8.f));
        if (bInRange)
        {
            if (Now>=NextAttack && HasSightTo(Hero))
            {
                bWindingUp=true;
                AttackTarget=Hero;
                ++AttackCounter;
                bHeavyAttack=Rank!=EShadowMonsterRank::Common && AttackCounter%3==0;
                CurrentWindup=WindupDuration+(bHeavyAttack?.45f:0.f);
                CurrentReach=AttackReach*(bHeavyAttack?1.55f:1.f);
                ImpactAt=Now+CurrentWindup;
                SetActorRotation(FRotator(0,Offset.Rotation().Yaw,0));
            }
            return;
        }
        if (MoveOnFloor(Offset,DeltaSeconds))
        {
            GaitPhase+=DeltaSeconds*8.f;
            Body->SetRelativeRotation(FRotator(0,0,FMath::Sin(GaitPhase)*5.f));
        }
        return;
    }
    const FVector ToHome=HomeLocation-GetActorLocation();
    if (ToHome.SizeSquared2D()>FMath::Square(25.f))
    {
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,ToHome.Rotation().Yaw,0),DeltaSeconds,8.f));
        MoveOnFloor(ToHome,DeltaSeconds);
    }
}

float AShadowTrainingTarget::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!HasAuthority() || (Mode && Mode->IsMatchFinished()) || Health <= 0.f || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f) return 0.f;
    const float Actual = FMath::Min(Health, DamageAmount);
    Health -= Actual;
    // Boss and elite windups are resistant to weak hits.
    if (DamageAmount>=InterruptThreshold)
    {
        StaggerUntil=FMath::Max(StaggerUntil,GetWorld()->GetTimeSeconds()+.16f);
        if (bWindingUp && !(Rank==EShadowMonsterRank::Boss && bHeavyAttack))
        {
            bWindingUp=false;
            NextAttack=GetWorld()->GetTimeSeconds()+.9f;
        }
    }
    else if (Rank==EShadowMonsterRank::Common && !bWindingUp)
        StaggerUntil=GetWorld()->GetTimeSeconds()+.16f;
    if (Health <= 0.f)
    {
        bWindingUp=false;
        AttackTarget.Reset();
        ChaseTarget.Reset();
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        RespawnAt=GetWorld()->GetTimeSeconds()+(bArenaMonster?60.f:3.f);
        AShadowLoot::SpawnMonsterDrop(GetWorld(),GetActorLocation()-FVector(0,0,55),static_cast<int32>(Rank));
        AShadowHero* Killer=Cast<AShadowHero>(DamageCauser);
        if (!Killer && EventInstigator) Killer=Cast<AShadowHero>(EventInstigator->GetPawn());
        if (IsValid(Killer)) Killer->AwardExperience(ShadowProgression::KillXP(static_cast<int32>(Rank)));
        ForceNetUpdate();
        if (Rank!=EShadowMonsterRank::Common) SetActorTickEnabled(false);
    }
    Super::TakeDamage(Actual, DamageEvent, EventInstigator, DamageCauser);
    return Actual;
}

void AShadowTrainingTarget::ConfigureRank()
{
    if (Rank==EShadowMonsterRank::Elite)
    {
        MaxHealth=360.f; BaseDamage=24.f; ChaseSpeed=300.f;
        AggroRange=1800.f; AttackReach=205.f; WindupDuration=.8f;
        RecoveryDuration=1.3f; InterruptThreshold=65.f;
        Body->SetRelativeScale3D(FVector(.78,.83,1.4));
        Head->SetRelativeScale3D(FVector(.48));
        Weapon->SetRelativeScale3D(FVector(1.35,.18,.15));
    }
    else if (Rank==EShadowMonsterRank::Boss)
    {
        MaxHealth=900.f; BaseDamage=32.f; ChaseSpeed=215.f;
        AggroRange=2400.f; AttackReach=270.f; WindupDuration=1.f;
        RecoveryDuration=1.65f; InterruptThreshold=95.f;
        Body->SetRelativeScale3D(FVector(1.35,1.45,1.6));
        Head->SetRelativeScale3D(FVector(.65));
        Weapon->SetRelativeScale3D(FVector(1.9,.24,.19));
        Capsule->SetCapsuleRadius(70.f);
    }
    Health=MaxHealth;
}

FString AShadowTrainingTarget::GetMonsterName() const
{
    switch (Rank)
    {
        case EShadowMonsterRank::Boss: return TEXT("Guardiao das Cinzas");
        case EShadowMonsterRank::Elite: return TEXT("Sentinela Corrompida");
        default: return TEXT("Saqueador Sombrio");
    }
}

FLinearColor AShadowTrainingTarget::GetMonsterColor() const
{
    switch (Rank)
    {
        case EShadowMonsterRank::Boss: return FLinearColor(1.f,.55f,.08f);
        case EShadowMonsterRank::Elite: return FLinearColor(.65f,.2f,1.f);
        default: return FLinearColor(.95f,.2f,.15f);
    }
}

void AShadowTrainingTarget::ApplyControl(float Stun,float Slow)
{
    if (!HasAuthority() || Health<=0.f) return;
    // Bosses resist explicit crowd control; damage interruption rules remain separate.
    if (Rank==EShadowMonsterRank::Boss) return;
    const float Now=GetWorld()->GetTimeSeconds();
    const float Resistance=Rank==EShadowMonsterRank::Elite?.6f:1.f;
    if (Slow>0.f) SlowedUntil=FMath::Max(SlowedUntil,Now+Slow*Resistance);
    if (Stun<=0.f || Now<NextControlAt) return;
    const float End=Now+FMath::Min(1.5f,Stun*Resistance);
    StaggerUntil=FMath::Max(StaggerUntil,End);
    NextControlAt=End+1.5f;
    if (bWindingUp)
    {
        bWindingUp=false;
        NextAttack=FMath::Max(NextAttack,End+.35f);
    }
}

void AShadowTrainingTarget::ApplyKnightShout(AShadowHero* Source,float Now)
{
    if (!HasAuthority() || Health<=0.f) return;
    KnightWeakenedUntil=FMath::Max(KnightWeakenedUntil,Now+ShadowKnightRules::ShoutDuration);
    KnightTauntSource=Source;
    KnightTauntedUntil=Now+ShadowKnightRules::TauntDuration;
    NextTargetSearch=Now;
}

void AShadowTrainingTarget::ApplyKnightSlow(float Now)
{
    if (!HasAuthority() || Health<=0.f || Rank==EShadowMonsterRank::Boss) return;
    const float Resistance=Rank==EShadowMonsterRank::Elite?.6f:1.f;
    KnightSlowedUntil=FMath::Max(KnightSlowedUntil,Now+ShadowKnightRules::QSlowTime*Resistance);
}

float AShadowTrainingTarget::MonsterClock() const
{
    if (GetNetMode()==NM_Client)
        if (const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>())
            return static_cast<float>(State->GetServerWorldTimeSeconds());
    return GetWorld()->GetTimeSeconds();
}

void AShadowTrainingTarget::OnRepMonsterState()
{
    if (HasAuthority()) return;
    // Apply rank geometry without overwriting replicated HP.
    Body->SetRelativeScale3D(Rank==EShadowMonsterRank::Boss?FVector(1.35,1.45,1.6):
        Rank==EShadowMonsterRank::Elite?FVector(.78,.83,1.4):FVector(.55,.62,1.25));
    Head->SetRelativeScale3D(FVector(Rank==EShadowMonsterRank::Boss?.65:Rank==EShadowMonsterRank::Elite?.48:.40));
    Weapon->SetRelativeScale3D(Rank==EShadowMonsterRank::Boss?FVector(1.9,.24,.19):
        Rank==EShadowMonsterRank::Elite?FVector(1.35,.18,.15):FVector(.95,.14,.10));
    Capsule->SetCapsuleRadius(Rank==EShadowMonsterRank::Boss?70.f:38.f);
    SetActorHiddenInGame(Health<=0.f);
    SetActorEnableCollision(Health>0.f);
}

void AShadowTrainingTarget::UpdateNetworkPose()
{
    if (Health<=0.f) return;
    const float Now=MonsterClock();
    if (bWindingUp)
    {
        const float Progress=1.f-FMath::Clamp((ImpactAt-Now)/FMath::Max(.01f,CurrentWindup),0.f,1.f);
        Weapon->SetRelativeRotation(FRotator(0,FMath::Lerp(-100.f,45.f,Progress),0));
        Body->SetRelativeRotation(FRotator(-8,0,0));
        DrawDebugCircle(GetWorld(),GetActorLocation()-FVector(0,0,92),CurrentReach,48,bHeavyAttack?FColor::Red:FColor::Orange,
            false,0.f,0,2.f,FVector::ForwardVector,FVector::RightVector,false);
    }
    else if (Now<StaggerUntil)
    {
        Body->SetRelativeRotation(FRotator(-12,0,0));
        Weapon->SetRelativeRotation(FRotator(-25,0,0));
    }
    else
    {
        Body->SetRelativeRotation(FRotator::ZeroRotator);
        Weapon->SetRelativeRotation(FRotator::ZeroRotator);
    }
}

void AShadowTrainingTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadowTrainingTarget,Health);
    DOREPLIFETIME(AShadowTrainingTarget,MaxHealth);
    DOREPLIFETIME(AShadowTrainingTarget,Rank);
    DOREPLIFETIME(AShadowTrainingTarget,bWindingUp);
    DOREPLIFETIME(AShadowTrainingTarget,bHeavyAttack);
    DOREPLIFETIME(AShadowTrainingTarget,ImpactAt);
    DOREPLIFETIME(AShadowTrainingTarget,StaggerUntil);
    DOREPLIFETIME(AShadowTrainingTarget,CurrentWindup);
    DOREPLIFETIME(AShadowTrainingTarget,CurrentReach);
}
