#include "ShadowHero.h"
#include "ShadowProgression.h"
#include "ShadowHitRules.h"
#include "ShadowKnightRules.h"
#include "ShadowMenuPresentation.h"
#include "Engine/OverlapResult.h"
#include "ShadowGameMode.h"
#include "ShadowGameState.h"
#include "Net/UnrealNetwork.h"
#include "ShadowPlayerController.h"
#include "ShadowPlayerState.h"
#include "ShadowArena.h"
#include "ShadowLoot.h"
#include "ShadowTrainingTarget.h"
#include "ShadowLegendaryChest.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "ShadowVisualAnimInstance.h"
#include "Materials/MaterialInterface.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

AShadowHero::AShadowHero()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates=true;
    SetReplicateMovement(true);
    SpawnCollisionHandlingMethod=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    auto* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.f, 640.f, 0.f);
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->JumpZVelocity = 500.f;
    Movement->AirControl = 0.25f;
    Movement->BrakingDecelerationWalking = 1800.f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    CameraBoom->TargetArmLength = 390.f;
    CameraBoom->SetRelativeLocation(FVector(0.f,0.f,35.f));
    CameraBoom->SocketOffset = FVector(0.f, 50.f, 75.f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeSize=15.f;
    CameraBoom->ProbeChannel=ECC_Camera;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 90.f;
    FollowCamera->PostProcessBlendWeight=0.f;

    // Optional cosmetic mesh; capsule and gameplay continue to own movement.
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetGenerateOverlapEvents(false);
    GetMesh()->SetVisibility(false);
    GetMesh()->bEnableUpdateRateOptimizations=true;
    GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

    VisualRightHand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualRightHand"));
    VisualLeftHand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualLeftHand"));
    for (UStaticMeshComponent* Part : {VisualRightHand.Get(),VisualLeftHand.Get()})
    {
        Part->SetupAttachment(GetMesh());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetVisibility(false);
    }

    // Rig articulado com formas da engine, sem assets externos.
    VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
    VisualRoot->SetupAttachment(GetRootComponent());
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeBody"));
    Body->SetupAttachment(VisualRoot);
    Body->SetRelativeLocation(FVector(0.f, 0.f, 15.f));
    Body->SetRelativeScale3D(FVector(0.38f, 0.56f, 0.65f));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Body->SetStaticMesh(Cube.Object);

    Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeHead"));
    Head->SetupAttachment(VisualRoot);
    Head->SetRelativeLocation(FVector(0.f, 0.f, 66.f));
    Head->SetRelativeScale3D(FVector(0.35f));
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) { Head->SetStaticMesh(Sphere.Object); Body->SetStaticMesh(Sphere.Object); }

    auto MakePivot = [this](FName Name, FVector Location)
    {
        USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(Name);
        Pivot->SetupAttachment(VisualRoot);
        Pivot->SetRelativeLocation(Location);
        return Pivot;
    };
    auto MakePart = [this](FName Name, USceneComponent* Parent, FVector Location, FVector Scale, UStaticMesh* PartMesh)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocation(Location);
        Part->SetRelativeScale3D(Scale);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(PartMesh);
        return Part;
    };
    UStaticMesh* CubeMesh = nullptr;
    if (Cube.Succeeded()) CubeMesh = Cube.Object;
    UStaticMesh* RoundMesh=Sphere.Succeeded()?Sphere.Object.Get():CubeMesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* LimbMesh=Cylinder.Succeeded()?Cylinder.Object.Get():RoundMesh;
    RightArm = MakePivot(TEXT("RightArm"), FVector(0,36,40));
    LeftArm = MakePivot(TEXT("LeftArm"), FVector(0,-36,40));
    RightLeg = MakePivot(TEXT("RightLeg"), FVector(0,15,-18));
    LeftLeg = MakePivot(TEXT("LeftLeg"), FVector(0,-15,-18));
    MakePart(TEXT("RightGauntlet"),RightArm,FVector(0,0,-27),FVector(.18,.18,.54),LimbMesh);
    MakePart(TEXT("LeftGauntlet"),LeftArm,FVector(0,0,-27),FVector(.18,.18,.54),LimbMesh);
    MakePart(TEXT("RightPauldron"),RightArm,FVector(0,0,-5),FVector(.27,.27,.20),RoundMesh);
    MakePart(TEXT("LeftPauldron"),LeftArm,FVector(0,0,-5),FVector(.27,.27,.20),RoundMesh);
    MakePart(TEXT("RightGreave"),RightLeg,FVector(0,0,-32),FVector(.23,.23,.66),LimbMesh);
    MakePart(TEXT("LeftGreave"),LeftLeg,FVector(0,0,-32),FVector(.23,.23,.66),LimbMesh);
    MakePart(TEXT("RightBoot"),RightLeg,FVector(8,0,-70),FVector(.36,.25,.16),CubeMesh);
    MakePart(TEXT("LeftBoot"),LeftLeg,FVector(8,0,-70),FVector(.36,.25,.16),CubeMesh);
    MakePart(TEXT("Belt"),VisualRoot,FVector(0,0,-14),FVector(.42,.59,.12),CubeMesh);
    MakePart(TEXT("ChestPlate"),VisualRoot,FVector(15,0,20),FVector(.22,.48,.50),RoundMesh);
    MakePart(TEXT("RightGlove"),RightArm,FVector(0,0,-50),FVector(.23,.21,.23),RoundMesh);
    MakePart(TEXT("LeftGlove"),LeftArm,FVector(0,0,-50),FVector(.23,.21,.23),RoundMesh);
    MakePart(TEXT("RightKnee"),RightLeg,FVector(9,0,-32),FVector(.19,.26,.24),RoundMesh);
    MakePart(TEXT("LeftKnee"),LeftLeg,FVector(9,0,-32),FVector(.19,.26,.24),RoundMesh);
    MakePart(TEXT("Buckle"),VisualRoot,FVector(22,0,-14),FVector(.09,.17,.14),CubeMesh);
    MakePart(TEXT("Cape"),VisualRoot,FVector(-24,0,4),FVector(.08,.48,.94),CubeMesh)->SetRelativeRotation(FRotator(-8,0,0));
    MakePart(TEXT("Helmet"),VisualRoot,FVector(0,0,72),FVector(.39,.38,.35),RoundMesh);
    MakePart(TEXT("Visor"),VisualRoot,FVector(17,0,69),FVector(.07,.30,.09),CubeMesh);
    MakePart(TEXT("Hood"),VisualRoot,FVector(-3,0,75),FVector(.42,.41,.42),RoundMesh);
    MakePart(TEXT("FaceInset"),VisualRoot,FVector(15,0,65),FVector(.12,.25,.22),RoundMesh);
    MakePart(TEXT("EyeBand"),VisualRoot,FVector(21,0,69),FVector(.035,.23,.055),CubeMesh);

    WeaponPivot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponPivot"));
    WeaponPivot->SetupAttachment(RightArm);
    WeaponPivot->SetRelativeLocation(FVector(0.f, 0.f, -53.f));
    Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
    Sword->SetupAttachment(WeaponPivot);
    Sword->SetRelativeLocation(FVector(53.f,0.f,0.f));
    Sword->SetRelativeScale3D(FVector(1.05f,0.09f,0.05f));
    Sword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (Cube.Succeeded()) Sword->SetStaticMesh(Cube.Object);
    MakePart(TEXT("Crossguard"),WeaponPivot,FVector(6,0,0),FVector(.10,.30,.09),CubeMesh);
    Shield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shield"));
    Shield->SetupAttachment(LeftArm);
    Shield->SetRelativeLocation(FVector(13.f,-12.f,-35.f));
    Shield->SetRelativeScale3D(FVector(0.12f,0.58f,0.70f));
    Shield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (Sphere.Succeeded()) Shield->SetStaticMesh(Sphere.Object);
    else if (Cube.Succeeded()) Shield->SetStaticMesh(Cube.Object);
    MakePart(TEXT("BowTop"),WeaponPivot,FVector(8,0,34),FVector(.065,.065,.65),LimbMesh)->SetRelativeRotation(FRotator(22,0,0));
    MakePart(TEXT("BowBottom"),WeaponPivot,FVector(8,0,-34),FVector(.065,.065,.65),LimbMesh)->SetRelativeRotation(FRotator(-22,0,0));
    MakePart(TEXT("BowString"),WeaponPivot,FVector(-4,0,0),FVector(.013,.013,1.12),CubeMesh);
    MakePart(TEXT("StaffGem"),WeaponPivot,FVector(107,0,0),FVector(.22,.22,.22),RoundMesh);
}

void AShadowHero::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"), this, &AShadowHero::MoveForward);
    Input->BindAxis(TEXT("MoveRight"), this, &AShadowHero::MoveRight);
    Input->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
    Input->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);
    Input->BindAction(TEXT("Jump"), IE_Pressed, this, &AShadowHero::TryCombatJump);
    Input->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &AShadowHero::StartSprint);
    Input->BindAction(TEXT("Sprint"), IE_Released, this, &AShadowHero::StopSprint);
    Input->BindAction(TEXT("Attack"), IE_Pressed, this, &AShadowHero::BasicAttack);
    Input->BindAction(TEXT("Guard"), IE_Pressed, this, &AShadowHero::StartGuard);
    Input->BindAction(TEXT("Guard"), IE_Released, this, &AShadowHero::StopGuard);
    Input->BindAction(TEXT("Dodge"), IE_Pressed, this, &AShadowHero::Dodge);
    Input->BindAction(TEXT("SkillQ"), IE_Pressed, this, &AShadowHero::SkillQ);
    Input->BindAction(TEXT("SkillE"), IE_Pressed, this, &AShadowHero::SkillE);
    Input->BindAction(TEXT("SkillF"), IE_Pressed, this, &AShadowHero::SkillF);
    Input->BindAction(TEXT("SkillR"), IE_Pressed, this, &AShadowHero::SkillR);
    Input->BindAction(TEXT("ResetTraining"), IE_Pressed, this, &AShadowHero::ResetTraining);
    Input->BindAction(TEXT("CollectLoot"), IE_Pressed, this, &AShadowHero::CollectLoot);
    Input->BindAction(TEXT("DrinkPotion"), IE_Pressed, this, &AShadowHero::DrinkPotion);
    Input->BindAction(TEXT("ChooseKnight"), IE_Pressed, this, &AShadowHero::ChooseKnight);
    Input->BindAction(TEXT("ChooseFighter"), IE_Pressed, this, &AShadowHero::ChooseFighter);
    Input->BindAction(TEXT("ChooseAssassin"), IE_Pressed, this, &AShadowHero::ChooseAssassin);
    Input->BindAction(TEXT("ChooseMage"), IE_Pressed, this, &AShadowHero::ChooseMage);
    Input->BindAction(TEXT("ChooseArcher"), IE_Pressed, this, &AShadowHero::ChooseArcher);
    Input->BindAction(TEXT("UpgradeQ"), IE_Pressed, this, &AShadowHero::UpgradeQ);
    Input->BindAction(TEXT("UpgradeE"), IE_Pressed, this, &AShadowHero::UpgradeE);
    Input->BindAction(TEXT("UpgradeF"), IE_Pressed, this, &AShadowHero::UpgradeF);
    Input->BindAction(TEXT("UpgradeR"), IE_Pressed, this, &AShadowHero::UpgradeR);
    Input->BindAction(TEXT("MenuConfirm"), IE_Pressed, this, &AShadowHero::MenuConfirm).bExecuteWhenPaused=true;
    Input->BindAction(TEXT("MenuBack"), IE_Pressed, this, &AShadowHero::MenuBack).bExecuteWhenPaused=true;
    Input->BindAction(TEXT("MenuOnline"), IE_Pressed, this, &AShadowHero::MenuOnline);
    Input->BindAction(TEXT("MenuControls"), IE_Pressed, this, &AShadowHero::MenuControls);
    Input->BindAction(TEXT("MenuLessBots"), IE_Pressed, this, &AShadowHero::MenuLessBots);
    Input->BindAction(TEXT("MenuMoreBots"), IE_Pressed, this, &AShadowHero::MenuMoreBots);
}

void AShadowHero::MoveForward(float Value)
{
    if ((CanMove() || (GetNetMode()!=NM_Standalone && !bClassSelected)) && Controller && !FMath::IsNearlyZero(Value))
    {
        const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
    }
}

void AShadowHero::MoveRight(float Value)
{
    if ((CanMove() || (GetNetMode()!=NM_Standalone && !bClassSelected)) && Controller && !FMath::IsNearlyZero(Value))
    {
        const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
    }
}

bool AShadowHero::CanMove() const
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>();
    const bool bActive=Mode?Mode->IsMatchInputAllowed():State && State->GetSnapshot().Phase==EShadowMatchPhase::Active;
    return bActive && bClassSelected && Health > 0.f && !IsStunned() && !bAttacking && CombatClock() >= DodgeEnds;
}

bool AShadowHero::CanAct() const
{
    return CanMove() && !bGuarding && GetCharacterMovement()->IsMovingOnGround();
}

void AShadowHero::TryCombatJump() { if (ForwardCombatAction(9)) return; if (CanAct()) Jump(); }
void AShadowHero::StartSprint() { if (ForwardCombatAction(7)) return; if (CanMove() && bClassSelected && Health > 0.f && !IsStunned()) bSprinting = true; RefreshSpeed(); }
void AShadowHero::StopSprint() { if (ForwardCombatAction(8)) return; bSprinting = false; RefreshSpeed(); }

void AShadowHero::RefreshSpeed()
{
    GetCharacterMovement()->bOrientRotationToMovement = !bGuarding && !bAttacking && CombatClock()>=DodgeEnds;
    GetCharacterMovement()->MaxWalkSpeed = bGuarding ? WalkSpeed*0.48f :
        (bSprinting ? SprintSpeed : WalkSpeed);
    if (GetWorld() && CombatClock()<SlowedUntil) GetCharacterMovement()->MaxWalkSpeed *= .65f;
    else if (GetWorld() && CombatClock()<KnightSlowedUntil) GetCharacterMovement()->MaxWalkSpeed *= ShadowKnightRules::QSlowFactor;
    if (GetNetMode()!=NM_Standalone && bClassSelected && !CanMove())
        GetCharacterMovement()->MaxWalkSpeed=0.f;
}

void AShadowHero::FaceCamera()
{
    if (Controller) SetActorRotation(FRotator(0.f,Controller->GetControlRotation().Yaw,0.f));
}

void AShadowHero::ReleaseHeldInputs()
{
    StopGuard();
    StopSprint();
}

void AShadowHero::StartGuard()
{
    if (ForwardCombatAction(5)) return;
    if (!CanAct()) return;
    bGuarding = true;
    FaceCamera();
    RefreshSpeed();
}

void AShadowHero::StopGuard() { if (ForwardCombatAction(6)) return; bGuarding = false; RefreshSpeed(); }

float AShadowHero::DodgeDuration() const
{
    return HeroClass==EShadowHeroClass::Knight?.48f:HeroClass==EShadowHeroClass::Fighter?.38f:.30f;
}

void AShadowHero::Dodge()
{
    if (ForwardCombatAction(10)) return;
    StartDodgeFromIntent(GetLastMovementInputVector().GetSafeNormal2D());
}

void AShadowHero::StartDodgeFromIntent(const FVector& Intent)
{
    if (!HasAuthority() || !ShadowCombatRules::IsValidDodgeIntent(Intent) ||
        !CanMove() || !GetCharacterMovement()->IsMovingOnGround()) return;
    if (bGuarding) StopGuard();
    const FVector Forward=Controller?FRotator(0,Controller->GetControlRotation().Yaw,0).Vector():GetActorForwardVector();
    const bool bRanged=ClassData().bRanged;
    const FVector Direction=ShadowCombatRules::ChooseDodgeDirection(bRanged,Forward,Intent);
    SetActorRotation(FRotator(0.f,(bRanged?Forward:Direction).Rotation().Yaw,0.f));
    const float Now=GetWorld()->GetTimeSeconds();
    DodgeEnds=Now+DodgeDuration();
    GetCharacterMovement()->StopMovementImmediately();
    DodgeDirection=Direction;
    DodgeTravel=0.f;
    bDodgeTravelBlocked=false;
    RefreshSpeed();
    ForceNetUpdate();
}

void AShadowHero::BasicAttack()
{
    if (ForwardCombatAction(0)) return;
    const float Now = GetWorld()->GetTimeSeconds();
    if (bAttacking)
    {
        if (Health > 0.f && !IsStunned() && AttackStyle<3 && ComboStep > 0 && ComboStep < 3 && Now >= AttackStart + (AttackEnds-AttackStart)*0.4f)
            bComboQueued = true;
        return;
    }
    if (!CanAct()) return;
    ComboStep = Now <= ComboExpires && ComboStep < 3 ? ComboStep + 1 : 1;
    const auto& Data=ClassData();
    AttackStyle = ComboStep-1;
    PendingStun=PendingSlow=0.f;
    bSingleTarget=Data.bRanged;
    BeginAttack(Data.BasicDamage[ComboStep-1],Data.BasicReach,Data.BasicRadius,Data.BasicWindup,Data.BasicDuration+(ComboStep==3?.13f:0.f));
    if (IsKnight()) PrepareKnightLunge();
    ComboExpires = AttackEnds + 0.50f;
}

void AShadowHero::SkillQ() { UseSkill(0); }
void AShadowHero::SkillE() { UseSkill(1); }
void AShadowHero::SkillF() { UseSkill(2); }
void AShadowHero::SkillR() { UseSkill(3); }

float AShadowHero::GetSkillCooldown(int32 Index) const
{
    if (Index<0 || Index>3 || !GetWorld()) return 0.f;
    const float Now=CombatClock();
    if (IsKnight() && Index==0 && KnightQDeadline>0.f)
    {
        if (Now<KnightQDeadline) return FMath::Max(0.f,KnightQReadyAt-Now);
        return FMath::Max(0.f,KnightQDeadline+ShadowKnightRules::QCooldown-Now);
    }
    return FMath::Max(0.f,NextSkill[Index]-Now);
}

void AShadowHero::UseSkill(int32 Index)
{
    if (Index<0 || Index>3) return;
    if (ForwardCombatAction(static_cast<uint8>(1+Index))) return;
    if (!HasAuthority() || SkillRanks[Index]<=0 || !CanAct() || GetSkillCooldown(Index)>0.f) return;
    if (IsKnight())
    {
        const float Now=GetWorld()->GetTimeSeconds();
        TickKnight(Now);
        UseKnightSkill(Index,Now);
        return;
    }
    const FShadowSkill& Skill=ClassData().Skills[Index];
    NextSkill[Index]=GetWorld()->GetTimeSeconds()+Skill.Cooldown*ShadowProgression::SkillCooldownMultiplier(SkillRanks[Index]);
    ComboStep=0;
    bComboQueued=false;
    AttackStyle=Index+3;
    PendingStun=Skill.Stun;
    PendingSlow=Skill.Slow;
    bSingleTarget=Skill.bSingleTarget;
    BeginAttack(Skill.Damage*ShadowProgression::SkillDamageMultiplier(SkillRanks[Index]),Skill.Reach,Skill.Radius,Skill.Windup,Skill.Duration);
}

void AShadowHero::BeginAttack(float Damage,float Reach,float Radius,float Windup,float Duration)
{
    FaceCamera();
    if (Controller) NetworkAttackAim=Controller->GetControlRotation().Vector().GetSafeNormal();
    GetCharacterMovement()->StopMovementImmediately();
    AttackDirection=GetActorForwardVector().GetSafeNormal2D();
    AttackTravel=0.f;
    AttackStart = GetWorld()->GetTimeSeconds();
    HitAt = AttackStart + Windup;
    AttackEnds = AttackStart + Duration;
    PendingDamage = Damage;
    PendingReach = Reach;
    PendingRadius = Radius;
    bAttacking = true;
    bHitPending = true;
}

void AShadowHero::ResolveHit(AActor* ForcedTarget)
{
    const FVector Start = GetActorLocation();
    FVector Aim=GetActorForwardVector();
    if (!HasAuthority()) return;
    const float Now=GetWorld()->GetTimeSeconds();
    const bool bKnightDash=IsKnight() && AttackStyle==4;
    if (bKnightDash && !ForcedTarget)
    {
        KnightDashShield=0.f;
        return;
    }
    if (IsKnight() && AttackStyle==5)
    {
        ResolveKnightShout(Now);
        return;
    }
    if (ClassData().bRanged && GetNetMode()!=NM_Standalone && !bIsBot) Aim=NetworkAttackAim;
    else if (ClassData().bRanged && FollowCamera && !bIsBot)
    {
        const FVector CameraStart=FollowCamera->GetComponentLocation();
        const FVector CameraEnd=CameraStart+FollowCamera->GetForwardVector()*(PendingReach+500.f);
        FHitResult AimHit;
        FCollisionQueryParams AimParams;
        AimParams.AddIgnoredActor(this);
        const FVector AimPoint=GetWorld()->LineTraceSingleByChannel(AimHit,CameraStart,CameraEnd,ECC_Visibility,AimParams)?AimHit.ImpactPoint:CameraEnd;
        Aim=(AimPoint-Start).GetSafeNormal();
    }
    const FVector End = Start + Aim*PendingReach;
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    const bool bRadial=ShadowHitRules::IsRadial(HeroClass,static_cast<uint8>(AttackStyle));
    TArray<AActor*> Candidates;
    if (ForcedTarget)
        Candidates.Add(ForcedTarget);
    else if (bRadial)
    {
        TArray<FOverlapResult> Overlaps;
        GetWorld()->OverlapMultiByObjectType(Overlaps,Start,FQuat::Identity,Objects,
            FCollisionShape::MakeSphere(FMath::Sqrt(FMath::Square(PendingReach)+FMath::Square(150.f))),Params);
        for (const FOverlapResult& Overlap : Overlaps)
            if (AActor* Candidate=Overlap.GetActor()) Candidates.AddUnique(Candidate);
    }
    else
    {
        TArray<FHitResult> Hits;
        GetWorld()->SweepMultiByObjectType(Hits,Start,End,FQuat::Identity,Objects,
            FCollisionShape::MakeSphere(PendingRadius),Params);
        for (const FHitResult& Hit : Hits)
            if (AActor* Candidate=Hit.GetActor()) Candidates.AddUnique(Candidate);
    }
    Candidates.RemoveAll([](AActor* Candidate){ return !IsValid(Candidate); });
    Candidates.Sort([Start](const AActor& A,const AActor& B)
    {
        return FVector::DistSquared(Start,A.GetActorLocation())<FVector::DistSquared(Start,B.GetActorLocation());
    });
    UpdateFogDebuff();
    const float ZoneMultiplier=GetFogDamageMultiplier();
    const FShadowEquipment Stats=GetEquipmentStats();
    const int32 AttackLevel=HeroLevel;
    const float ClassPassive=(HeroClass==EShadowHeroClass::Mage && AttackStyle>=3?1.15f:1.f)*
        (HeroClass==EShadowHeroClass::Fighter && AttackStyle<3?1.10f:1.f);
    bool bAnyFeedback=false;
    AShadowPlayerController* AttackerPC=Cast<AShadowPlayerController>(GetController());
    for (AActor* Target : Candidates)
    {
        if (!IsValid(Target) || Target==this) continue;
        if (const AShadowHero* Other=Cast<AShadowHero>(Target))
        {
            if (!Other->bClassSelected || Other->Health<=0.f) continue;
        }
        else if (const AShadowTrainingTarget* Monster=Cast<AShadowTrainingTarget>(Target))
        {
            if (Monster->Health<=0.f) continue;
        }
        else continue;
        const FVector Offset=Target->GetActorLocation()-Start;
        if (bRadial)
        {
            if (!ShadowHitRules::InRadialRange(Offset,PendingReach,150.f)) continue;
            if (IsKnight() && AttackStyle==6 &&
                FVector::DotProduct(Aim.GetSafeNormal2D(),Offset.GetSafeNormal2D())<ShadowKnightRules::RDot) continue;
        }
        else if (FVector::DotProduct(Aim.GetSafeNormal2D(),Offset.GetSafeNormal2D())<.15) continue;
        FHitResult Wall;
        FCollisionQueryParams Sight;
        Sight.AddIgnoredActor(this);
        Sight.AddIgnoredActor(Target);
        if (GetWorld()->LineTraceSingleByChannel(Wall,Start,Target->GetActorLocation(),ECC_Visibility,Sight)) continue;
        float Passive=1.f;
        if (HeroClass==EShadowHeroClass::Assassin && FVector::DotProduct(Target->GetActorForwardVector(),(Start-Target->GetActorLocation()).GetSafeNormal2D())<-.5f) Passive=1.3f;
        if (HeroClass==EShadowHeroClass::Archer && FVector::DistSquared2D(Start,Target->GetActorLocation())>=FMath::Square(800.f)) Passive=1.2f;
        const bool bCritical=!(IsKnight() && AttackStyle==6) && FMath::FRand()<ShadowHitRules::CriticalChance(Stats.CriticalChance);
        const float ShoutFactor=Now<KnightWeakenedUntil?ShadowKnightRules::ShoutDamageFactor:1.f;
        const float Damage=ShadowHitRules::Outgoing(PendingDamage,AttackLevel,Stats.Attack,ZoneMultiplier,
            Passive*ClassPassive*ShoutFactor,bCritical,Stats.CriticalBonus);
        const FVector FeedbackPosition=Target->GetActorLocation()+FVector(0,0,40);
        const float Dealt=UGameplayStatics::ApplyDamage(Target,Damage,GetController(),this,UDamageType::StaticClass());
        if (Dealt>0.f && AttackerPC)
        {
            AttackerPC->ClientCombatFeedback(Dealt,FeedbackPosition,Start+FVector(0,0,35),static_cast<uint8>(AttackStyle),static_cast<uint8>(HeroClass),bCritical,false);
            bAnyFeedback=true;
        }
        if (Dealt>0.f && IsValid(Target))
        {
            const bool bRupture=IsKnight() && AttackStyle==3;
            if (IsKnight() && Health>0.f) TrackKnightCombat(Now);
            if (AShadowTrainingTarget* Monster=Cast<AShadowTrainingTarget>(Target))
            {
                Monster->ApplyControl(PendingStun,PendingSlow);
                if (bRupture) Monster->ApplyKnightSlow(Now);
            }
            else if (AShadowHero* Other=Cast<AShadowHero>(Target))
            {
                Other->ApplyControl(PendingStun,PendingSlow);
                if (bRupture) Other->ApplyKnightSlow(Now);
            }
        }
        const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
        if (bSingleTarget || (Mode && Mode->IsMatchFinished())) break;
    }
    if (AttackerPC && !bAnyFeedback)
    {
        // Cosmetic miss marker: stop at solid geometry rather than drawing through walls.
        FHitResult Obstacle;
        const FVector VisualEnd=GetWorld()->LineTraceSingleByChannel(Obstacle,Start,End,ECC_Visibility,Params)?Obstacle.ImpactPoint:End;
        AttackerPC->ClientCombatFeedback(0.f,VisualEnd,Start+FVector(0,0,35),static_cast<uint8>(AttackStyle),static_cast<uint8>(HeroClass),false,false);
    }
}

void AShadowHero::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateClassPreview();
    UpdateCameraVisibility();
    DrawKnightTelegraph();
    const float Now = GetWorld()->GetTimeSeconds();
    if (GetNetMode()!=NM_Standalone)
    {
        EShadowHeroClass Appearance=HeroClass;
        if (!bClassSelected)
            if (const AShadowPlayerState* State=GetPlayerState<AShadowPlayerState>()) Appearance=State->GetSelectedClass();
        const int32 Index=static_cast<int32>(Appearance);
        if (Index!=LastLobbyAppearance)
        {
            ApplyClassAppearance(Appearance);
            LastLobbyAppearance=Index;
        }
        if (bClassSelected)
        {
            WalkSpeed=ClassData().Walk;
            SprintSpeed=ClassData().Sprint;
        }
        if (!HasAuthority() || !bClassSelected)
        {
            if (bClassSelected)
            {
                RefreshSpeed();
                if (Health<=0.f) SetActorEnableCollision(false);
            }
            UpdatePrototypePose(DeltaSeconds,CombatClock());
            return;
        }
    }
    if (!bClassSelected)
    {
        if (bClassPreview) UpdatePrototypePose(DeltaSeconds,Now);
        return;
    }
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->IsMatchFinished()) { UpdatePrototypePose(DeltaSeconds,Now); return; }
    RefreshSpeed();
    if (Health <= 0.f) { UpdatePrototypePose(DeltaSeconds,Now); return; }
    if (HasAuthority() && IsKnight()) TickKnight(Now);
    UpdateCombatTravel(Now);
    if (Mode && Mode->IsMatchFinished()) { UpdatePrototypePose(DeltaSeconds,Now); return; }
    UpdateFogDebuff();
    if (bIsBot) TickBot(DeltaSeconds,Now);
    if (bGuarding) FaceCamera();
    if (bAttacking)
    {
        if (bHitPending && Now >= HitAt) { bHitPending=false; ResolveHit(); }
        if (Mode && Mode->IsMatchFinished()) { UpdatePrototypePose(DeltaSeconds,Now); return; }
        if (Now >= AttackEnds)
        {
            bAttacking=false;
            WeaponPivot->SetRelativeRotation(FRotator::ZeroRotator);
            if (bComboQueued) { bComboQueued=false; BasicAttack(); }
        }
    }
    if (!bAttacking && Now > ComboExpires) ComboStep=0;
    UpdatePrototypePose(DeltaSeconds,Now);
}

float AShadowHero::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator,AActor* DamageCauser)
{
    AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!HasAuthority() || (Mode && Mode->IsMatchFinished()) || !bClassSelected || Health <= 0.f || DamageAmount <= 0.f || ShadowCombatRules::IsDodgeProtected(GetWorld()->GetTimeSeconds(),DodgeEnds,DodgeDuration())) return 0.f;
    float Guard=1.f;
    if (bGuarding && IsValid(DamageCauser))
    {
        const FVector Direction=(DamageCauser->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
        if (FVector::DotProduct(GetActorForwardVector(),Direction) >= 0.35f)
        {
            Guard=ClassData().GuardMultiplier;
        }
    }
    const FShadowEquipment Stats=GetEquipmentStats();
    const float AbsorptionLimit=IsKnight()?Health+GetKnightShield():Health;
    float Actual=ShadowHitRules::Incoming(DamageAmount,AbsorptionLimit,Guard,
        FShadowEquipment::Protection(Stats.Armor,Stats.Reduction),ClassData().DamageTakenMultiplier);
    if (Actual<=0.f) return 0.f;
    if (IsKnight()) Actual=TakeKnightDamage(Actual,DamageCauser,GetWorld()->GetTimeSeconds());
    if (Actual<=0.f) return 0.f;
    Health -= Actual;
    if (AShadowPlayerController* VictimPC=Cast<AShadowPlayerController>(GetController()))
        VictimPC->ClientCombatFeedback(Actual,GetActorLocation()+FVector(0,0,70),IsValid(DamageCauser)?DamageCauser->GetActorLocation():GetActorLocation(),0,static_cast<uint8>(HeroClass),false,true);
    HurtUntil = GetWorld()->GetTimeSeconds()+0.16f;
    if (Health <= 0.f)
    {
        ResetKnight();
        bAttacking=bHitPending=bComboQueued=bSprinting=bGuarding=false;
        DodgeEnds=0.f;
        DodgeDirection=FVector::ZeroVector;
        bDodgeTravelBlocked=false;
        WeaponPivot->SetRelativeRotation(FRotator::ZeroRotator);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        if (Mode && Mode->IsBattleRoyale())
        {
            SetActorEnableCollision(false);
            DropEquipment();
            AShadowHero* Killer=Cast<AShadowHero>(DamageCauser);
            if (!Killer && EventInstigator) Killer=Cast<AShadowHero>(EventInstigator->GetPawn());
            if (IsValid(Killer) && Killer!=this && Killer->Health>0.f)
            {
                ++Killer->Eliminations;
                Killer->AwardExperience(200);
            }
            Mode->NotifyElimination();
        }
    }
    Super::TakeDamage(Actual,DamageEvent,EventInstigator,DamageCauser);
    return Actual;
}

void AShadowHero::ResetTraining()
{
    if (GetNetMode()!=NM_Standalone) return;
    AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->IsBattleRoyale())
    {
        if (!bIsBot && Mode->IsMatchFinished()) Mode->ReturnToLobby();
        return;
    }
    if (!bClassSelected || Health > 0.f) return;
    ResetProgression();
    Health=MaxHealth;
    StunnedUntil=SlowedUntil=NextControlAt=0.f;
    ClearInventory();
    PotionCount=0;
    NextPotionAt=0.f;
    ClearFogDebuff();
    UpdateFogDebuff();
    HurtUntil=0.f;
    ComboStep=0;
    ComboExpires=AttackStart=HitAt=AttackEnds=DodgeEnds=0.f;
    DodgeDirection=FVector::ZeroVector;
    bDodgeTravelBlocked=false;
    DodgeTravel=AttackTravel=0.f;
    for (float& Time : NextSkill) Time=0.f;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    RefreshSpeed();
}

void AShadowHero::UpdatePrototypePose(float DeltaSeconds,float Now)
{
    if (GetNetMode()==NM_DedicatedServer || UpdateSkeletalPose(Now)) return;
    const float Speed=GetVelocity().Size2D();
    const float Weight=FMath::Clamp(Speed/FMath::Max(1.f,WalkSpeed),0.f,1.25f);
    GaitPhase=FMath::Fmod(GaitPhase+DeltaSeconds*(Speed/55.f),2.f*PI);
    const float Stride=FMath::Sin(GaitPhase)*38.f*Weight;
    const float Idle=FMath::Sin(Now*2.3f)*1.6f;
    FRotator Torso(Weight*8.f,0,Stride*.06f),ArmR(-12.f-Stride*.7f,0,8),ArmL(-12.f+Stride*.7f,0,-8);
    FRotator LegR(Stride,0,0),LegL(-Stride,0,0),Weapon(0,0,0);
    FVector RootOffset(0,0,Idle+FMath::Abs(FMath::Sin(GaitPhase))*3.f*Weight);
    if (bClassPreview && !bClassSelected)
    {
        const float T=FMath::Max(0.f,Now-MenuPreviewStarted);
        Torso.Yaw=FMath::Sin(T*.8f)*5.f;
        ArmR.Pitch+=FMath::Sin(T*1.1f)*6.f;
        ArmL.Pitch+=FMath::Sin(T*.9f+1.f)*4.f;
    }
    const auto Smooth=[](float V){ V=FMath::Clamp(V,0.f,1.f); return V*V*(3.f-2.f*V); };
    const bool bDodge=Health>0.f && Now<DodgeEnds;
    const bool bRoll=bDodge && (HeroClass==EShadowHeroClass::Knight || HeroClass==EShadowHeroClass::Fighter);
    if (Health<=0.f)
    {
        Torso=FRotator(-85,0,0); RootOffset.Z=-62.f;
        ArmR=ArmL=LegR=LegL=FRotator::ZeroRotator;
    }
    else if (bDodge)
    {
        const float P=FMath::Clamp(1.f-(DodgeEnds-Now)/DodgeDuration(),0.f,1.f);
        const float Crouch=FMath::Sin(P*PI);
        if (bRoll)
        {
            Torso=FRotator(-360.f*Smooth(P),0,0);
            RootOffset.Z=-46.f*Crouch;
            ArmR=ArmL=FRotator(75.f*Crouch,0,0);
            LegR=LegL=FRotator(-85.f*Crouch,0,0);
        }
        else
        {
            const float Side=static_cast<float>(FVector::DotProduct(DodgeDirection,GetActorRightVector()));
            Torso=FRotator((HeroClass==EShadowHeroClass::Assassin?43.f:-19.f)*Crouch,0,Side*24.f*Crouch);
            RootOffset.Z=-15.f*Crouch;
            LegR=FRotator(-48.f*Crouch,0,Side*20.f);
            LegL=FRotator(38.f*Crouch,0,Side*20.f);
            ArmR=FRotator(-38.f*Crouch,0,15);
            ArmL=FRotator(22.f*Crouch,0,-15);
        }
    }
    else if (bAttacking)
    {
        const float Wind=FMath::Clamp((Now-AttackStart)/FMath::Max(.01f,HitAt-AttackStart),0.f,1.f);
        const float Recover=Smooth((Now-HitAt)/FMath::Max(.01f,AttackEnds-HitAt));
        const float Prepare=Now<HitAt?Smooth(Wind/.62f)*(1.f-Smooth((Wind-.62f)/.38f)):0.f;
        const float Impact=Now<HitAt?Smooth((Wind-.62f)/.38f):1.f-Recover;
        const float Side=(AttackStyle==1 || (IsKnight() && AttackStyle==3 && KnightQStep==2))?-1.f:1.f;
        const bool bSkill=AttackStyle>=3;
        const bool bHeavy=AttackStyle==2 || AttackStyle==6 || (IsKnight() && AttackStyle==3 && KnightQStep==3);
        const float Force=bHeavy?1.25f:1.f;
        LegR=FRotator(-22.f*(Prepare+Impact),0,0);
        LegL=FRotator(18.f*(Prepare+Impact),0,0);
        RootOffset.Z=-9.f*(Prepare+Impact);
        RootOffset.X=10.f*Impact;
        if (HeroClass==EShadowHeroClass::Archer)
        {
            Torso=FRotator(-5.f*Prepare,25.f*Prepare,0);
            ArmR=FRotator(55.f, -42.f*Prepare+15.f*Impact,12.f);
            ArmL=FRotator(70.f-12.f*Impact,32.f*Prepare, -14.f);
            Weapon=FRotator(0,-12.f*Prepare,0);
        }
        else if (HeroClass==EShadowHeroClass::Mage)
        {
            Torso=FRotator(-15.f*Prepare+18.f*Impact,16.f*Side*Impact,0);
            ArmR=FRotator(-70.f*Prepare+85.f*Impact,30.f*Side*Impact,0);
            ArmL=FRotator(30.f+50.f*Prepare-35.f*Impact,-20.f,0);
            Weapon=FRotator(-30.f*Impact,0,0);
        }
        else if (HeroClass==EShadowHeroClass::Fighter)
        {
            Torso=FRotator(15.f*Impact,Side*(-38.f*Prepare+44.f*Impact),0);
            ArmR=FRotator(25.f+75.f*Impact*Force, -25.f*Prepare+18.f*Impact,8);
            ArmL=FRotator(65.f*Prepare+25.f,-15.f,-8);
            if (AttackStyle==4) { LegR=FRotator(-85.f*Impact,0,0); Torso.Roll=25.f*Impact; }
            else if (AttackStyle==5) ArmR=FRotator(-30.f*Prepare+115.f*Impact,0,0);
            else if (AttackStyle==6) { ArmL=ArmR; Torso.Pitch=35.f*Impact; }
        }
        else
        {
            Torso=FRotator(-9.f*Prepare+22.f*Impact,Side*(-35.f*Prepare+46.f*Impact)*Force,0);
            ArmR=FRotator(25.f+45.f*Impact,Side*(-100.f*Prepare+78.f*Impact),12.f);
            ArmL=FRotator(25.f+30.f*Prepare,-20.f,-10);
            Weapon=FRotator(-24.f*Impact,Side*48.f*Impact,0);
            if (AttackStyle==4)
            {
                Torso=FRotator(32.f*Impact,0,0);
                ArmR=FRotator(15.f+85.f*Impact,0,0);
                LegR=FRotator(-45.f*Impact,0,0); LegL=FRotator(35.f*Impact,0,0);
            }
            else if (AttackStyle==5 && HeroClass==EShadowHeroClass::Knight)
            {
                ArmL=FRotator(20.f+95.f*Impact,0,0); ArmR=FRotator(30.f,0,0);
            }
            else if (bHeavy || bSkill)
                ArmR.Pitch=-105.f*Prepare+100.f*Impact;
        }
    }
    else if (bGuarding)
    {
        ArmL=FRotator(72,0,-12); ArmR=FRotator(28,0,10); Torso.Pitch=12.f; RootOffset.Z=-5.f;
    }
    else if (GetCharacterMovement()->IsFalling())
    {
        LegR=FRotator(-35,0,0); LegL=FRotator(25,0,0); ArmR=ArmL=FRotator(-25,0,0);
    }
    if (Health>0.f && Now<HurtUntil && !bDodge) Torso.Pitch-=18.f*(HurtUntil-Now)/.16f;
    const float Blend=bAttacking||bDodge?40.f:14.f;
    auto Pose=[DeltaSeconds,Blend](USceneComponent* Part,FRotator Target)
    { Part->SetRelativeRotation(FMath::RInterpTo(Part->GetRelativeRotation(),Target,DeltaSeconds,Blend)); };
    if (bRoll) VisualRoot->SetRelativeRotation(Torso); else Pose(VisualRoot,Torso);
    Pose(RightArm,ArmR); Pose(LeftArm,ArmL); Pose(RightLeg,LegR); Pose(LeftLeg,LegL); Pose(WeaponPivot,Weapon);
    VisualRoot->SetRelativeLocation(FMath::VInterpTo(VisualRoot->GetRelativeLocation(),RootOffset,DeltaSeconds,Blend));
}

void AShadowHero::ClearFogDebuff()
{
    bInFog=false;
    FogDamageMultiplier=1.f;
    FogDebuffExpires=0.f;
}

float AShadowHero::GetFogDebuffRemaining() const
{
    return 0.f; // No lingering penalty inside the circle.
}

void AShadowHero::UpdateFogDebuff()
{
    if (!GetWorld() || !HasAuthority()) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowArena* Arena=Mode ? Mode->GetActiveArena() : nullptr;
    if (!IsValid(Arena)) { ClearFogDebuff(); return; }

    // Only the attacker's current position matters. No health loss.
    const FVector Position=GetActorLocation();
    if (!Arena->IsOutsideSafeZone(Position)) { ClearFogDebuff(); return; }
    bInFog=true;
    FogDamageMultiplier=Arena->GetOutgoingDamageMultiplier(Position);
    FogDebuffExpires=0.f;
}

bool AShadowHero::CanReceiveLoot(const AShadowLoot* Item) const
{
    if (!IsValid(Item) || Health<=0.f) return false;
    if (Item->Kind==EShadowLootKind::Potion) return PotionCount<MaxPotions;
    if (!Item->Equipment.IsValidEquipment() || Item->Equipment.Kind!=Item->Kind || Item->Equipment.Tier!=Item->Tier) return false;
    if (!bIsBot) return Inventory.Num()<InventoryCapacity;
    const int32 Equipped=Item->Kind==EShadowLootKind::Weapon?EquippedWeapon:EquippedArmor;
    return !Inventory.IsValidIndex(Equipped)?Inventory.Num()<InventoryCapacity:
        Item->Equipment.Score()>Inventory[Equipped].Score();
}

AShadowLoot* AShadowHero::FindNearbyLoot() const
{
    AShadowLoot* Best=nullptr;
    float BestDistance=FMath::Square(250.f);
    for (TActorIterator<AShadowLoot> It(GetWorld());It;++It)
    {
        AShadowLoot* Item=*It;
        if (!CanReceiveLoot(Item)) continue;
        const float D=FVector::DistSquared(GetActorLocation(),Item->GetActorLocation());
        if (D>=BestDistance) continue;
        FHitResult Hit;
        FCollisionQueryParams Sight;
        Sight.AddIgnoredActor(this);
        Sight.AddIgnoredActor(Item);
        if (GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Item->GetActorLocation(),ECC_Visibility,Sight)) continue;
        Best=Item;
        BestDistance=D;
    }
    return Best;
}

void AShadowHero::CollectLoot()
{
    if (ForwardCombatAction(11)) return;
    if (!HasAuthority() || !CanAct()) return;
    if (AShadowLegendaryChest* Chest=FindNearbyChest())
    {
        Chest->TryOpen(this);
        return;
    }
    AShadowLoot* Item=FindNearbyLoot();
    if (!CanReceiveLoot(Item)) return;
    if (Item->Kind==EShadowLootKind::Potion) ++PotionCount;
    else
    {
        FShadowEquipment Acquired=Item->Equipment;
        Acquired.InventoryToken=FGuid::NewGuid();
        int32& Equipped=Item->Kind==EShadowLootKind::Weapon?EquippedWeapon:EquippedArmor;
        if (bIsBot && Inventory.IsValidIndex(Equipped))
        {
            if (!SpawnEquipmentDrop(Inventory[Equipped],GetActorLocation()-FVector(0,0,50))) return;
            Inventory[Equipped]=Acquired;
        }
        else
        {
            const int32 Added=Inventory.Add(Acquired);
            if (Equipped==INDEX_NONE) Equipped=Added;
        }
        RecalculateEquipment();
    }
    Item->Destroy();
    ForceNetUpdate();
}

float AShadowHero::GetPotionCooldown() const
{
    return GetWorld() ? FMath::Max(0.f,NextPotionAt-CombatClock()) : 0.f;
}

void AShadowHero::DrinkPotion()
{
    if (ForwardCombatAction(12)) return;
    if (!HasAuthority() || !CanAct() || PotionCount<=0 || Health>=MaxHealth || GetPotionCooldown()>0.f) return;
    --PotionCount;
    Health=FMath::Min(MaxHealth,Health+35.f);
    NextPotionAt=GetWorld()->GetTimeSeconds()+8.f;
}

void AShadowHero::ChooseKnight(){ RequestLobbyClass(0); }
void AShadowHero::ChooseFighter(){ RequestLobbyClass(1); }
void AShadowHero::ChooseAssassin(){ RequestLobbyClass(2); }
void AShadowHero::ChooseMage(){ RequestLobbyClass(3); }
void AShadowHero::ChooseArcher(){ RequestLobbyClass(4); }

void AShadowHero::StartLocalClass(EShadowHeroClass NewClass)
{
    if (bIsBot) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->GetMenuScreen()==EShadowMenuScreen::Lobby) SelectClass(NewClass);
}

void AShadowHero::RequestLobbyClass(int32 Index)
{
    if (GetNetMode()!=NM_Standalone)
    {
        if (AShadowPlayerController* PC=Cast<AShadowPlayerController>(GetController())) PC->ServerSelectLobbyClass(Index);
        return;
    }
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->MenuChooseClass(Index);
}
void AShadowHero::MenuConfirm()
{
    if (GetNetMode()!=NM_Standalone)
    {
        if (AShadowPlayerController* PC=Cast<AShadowPlayerController>(GetController()))
        {
            const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>();
            if (State && State->GetSnapshot().Phase==EShadowMatchPhase::Finished)
                PC->ServerRequestRematch();
            else if (!State || State->GetSnapshot().Phase==EShadowMatchPhase::Waiting)
                PC->ServerToggleLobbyReady();
        }
        return;
    }
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->MenuConfirm();
}
void AShadowHero::MenuBack()
{
    if (GetNetMode()!=NM_Standalone)
    {
        if (AShadowPlayerController* PC=Cast<AShadowPlayerController>(GetController())) PC->LeaveNetworkLobby();
        return;
    }
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->MenuBack();
}
void AShadowHero::MenuOnline()
{
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->MenuOnline();
}
void AShadowHero::MenuControls()
{
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->MenuControls();
}
void AShadowHero::MenuLessBots()
{
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>())
    {
        if (Mode->IsNetworkLobby())
        {
            if (IsLocallyControlled() && !bIsBot) Mode->ChangeNetworkFill(-1);
        }
        else Mode->MenuChangeBots(-1);
    }
}
void AShadowHero::MenuMoreBots()
{
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>())
    {
        if (Mode->IsNetworkLobby())
        {
            if (IsLocallyControlled() && !bIsBot) Mode->ChangeNetworkFill(1);
        }
        else Mode->MenuChangeBots(1);
    }
}

void AShadowHero::SelectClass(EShadowHeroClass NewClass)
{
    if (!HasAuthority() || bClassSelected) return;
    HeroClass=NewClass;
    const auto& Data=ClassData();
    ResetProgression();
    Health=MaxHealth;
    WalkSpeed=Data.Walk;
    SprintSpeed=Data.Sprint;
    bClassSelected=true;
    ApplyClassAppearance(HeroClass);
    if (IsLocallyControlled()) ResetGameplayCamera();
    RefreshSpeed();
    if (!bIsBot && GetNetMode()==NM_Standalone)
        if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->BeginSelectedMatch();
}

bool AShadowHero::IsStunned() const
{
    return GetWorld() && CombatClock()<StunnedUntil;
}

void AShadowHero::ApplyControl(float Stun,float Slow)
{
    if (!HasAuthority() || Health<=0.f) return;
    const float Now=GetWorld()->GetTimeSeconds();
    if (Slow>0.f) SlowedUntil=FMath::Max(SlowedUntil,Now+Slow);
    if (Stun<=0.f || Now<NextControlAt) return;
    KnightDashShield=0.f;
    StunnedUntil=Now+FMath::Min(1.5f,Stun);
    NextControlAt=StunnedUntil+1.5f;
    bAttacking=bHitPending=bComboQueued=bSprinting=false;
    ComboStep=0;
    ComboExpires=0.f;
    DodgeEnds=0.f;
    DodgeDirection=FVector::ZeroVector;
    bDodgeTravelBlocked=false;
    StopGuard();
    GetCharacterMovement()->StopMovementImmediately();
}

void AShadowHero::ResetProgression()
{
    HeroLevel=1;
    Experience=SkillPoints=0;
    SkillRanks[0]=SkillRanks[1]=SkillRanks[2]=1;
    SkillRanks[3]=0;
    ResetKnight();
    MaxHealth=ClassData().Health;
    // The solo training arena exposes the full Knight kit at level 1.
    if (IsKnight() && !bIsBot && GetNetMode()==NM_Standalone)
        if (const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>())
            if (Mode->GetLobbyBots()==0) SkillRanks[3]=1;
}

int32 AShadowHero::GetXPToNextLevel() const
{
    return ShadowProgression::XPToNext(HeroLevel);
}

int32 AShadowHero::GetSkillRank(int32 Index) const
{
    return Index>=0 && Index<4 ? SkillRanks[Index] : 0;
}

void AShadowHero::AwardExperience(int32 Amount)
{
    if (!HasAuthority() || !bClassSelected || Health<=0.f || Amount<=0 || HeroLevel>=ShadowProgression::MaxLevel) return;
    Experience+=FMath::Min(Amount,10000);
    while (HeroLevel<ShadowProgression::MaxLevel && Experience>=GetXPToNextLevel())
    {
        Experience-=GetXPToNextLevel();
        ++HeroLevel;
        ++SkillPoints;
        const float OldMax=MaxHealth;
        MaxHealth=ClassData().Health*ShadowProgression::HealthMultiplier(HeroLevel)+GetEquipmentStats().BonusHealth;
        Health=FMath::Min(MaxHealth,Health+MaxHealth-OldMax);
    }
    if (HeroLevel>=ShadowProgression::MaxLevel) Experience=0;
}

bool AShadowHero::CanUpgradeSkill(int32 Index) const
{
    if (!bClassSelected || Health<=0.f || SkillPoints<=0 || Index<0 || Index>=4) return false;
    const int32 Rank=SkillRanks[Index];
    return Rank<ShadowProgression::MaxSkillRank && HeroLevel>=ShadowProgression::RequiredLevel(Index,Rank+1);
}

void AShadowHero::UpgradeSkill(int32 Index)
{
    if (Index<0 || Index>3) return;
    if (ForwardCombatAction(static_cast<uint8>(13+Index))) return;
    if (!HasAuthority() || !CanUpgradeSkill(Index)) return;
    --SkillPoints;
    ++SkillRanks[Index];
    // Existing cooldown is unchanged; the new rank affects future casts.
}
void AShadowHero::UpgradeQ(){ UpgradeSkill(0); }
void AShadowHero::UpgradeE(){ UpgradeSkill(1); }
void AShadowHero::UpgradeF(){ UpgradeSkill(2); }
void AShadowHero::UpgradeR(){ UpgradeSkill(3); }

FString AShadowHero::GetCompetitorName() const
{
    if (!bIsBot && GetNetMode()!=NM_Standalone)
        if (const AShadowPlayerState* State=GetPlayerState<AShadowPlayerState>()) return State->GetPlayerName();
    return bIsBot?FString::Printf(TEXT("Bot %02d - %s"),BotNumber,ClassData().Name):FString(TEXT("Jogador"));
}

void AShadowHero::EliminateDisconnectedPlayer()
{
    if (!HasAuthority() || Health<=0.f) return;
    Health=0.f;
    StopForMatchEnd();
    SetActorEnableCollision(false);
    DropEquipment();
    ForceNetUpdate();
}

void AShadowHero::StopForMatchEnd()
{
    ResetKnight();
    bAttacking=bHitPending=bComboQueued=bSprinting=bGuarding=false;
    DodgeEnds=0.f;
    DodgeDirection=FVector::ZeroVector;
    bDodgeTravelBlocked=false;
    bBotMove=false;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
}

FShadowEquipment AShadowHero::GetEquipmentStats() const
{
    FShadowEquipment Total;
    for (int32 Slot : {EquippedWeapon,EquippedArmor})
    {
        if (!Inventory.IsValidIndex(Slot)) continue;
        const FShadowEquipment& Item=Inventory[Slot];
        Total.Attack+=Item.Attack;
        Total.CriticalChance+=Item.CriticalChance;
        Total.CriticalBonus+=Item.CriticalBonus;
        Total.Armor+=Item.Armor;
        Total.Reduction+=Item.Reduction;
        Total.BonusHealth+=Item.BonusHealth;
    }
    return Total;
}

void AShadowHero::RecalculateEquipment()
{
    WeaponTier=Inventory.IsValidIndex(EquippedWeapon)?Inventory[EquippedWeapon].Tier:0;
    ArmorTier=Inventory.IsValidIndex(EquippedArmor)?Inventory[EquippedArmor].Tier:0;
    MaxHealth=ClassData().Health*ShadowProgression::HealthMultiplier(HeroLevel)+GetEquipmentStats().BonusHealth;
    Health=FMath::Min(Health,MaxHealth); // Swapping gear never heals.
}

void AShadowHero::ClearInventory()
{
    Inventory.Reset();
    EquippedWeapon=EquippedArmor=INDEX_NONE;
    RecalculateEquipment();
}

bool AShadowHero::CanManageInventory() const
{
    if (!bClassSelected || Health<=0.f || !GetWorld()) return false;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>();
    return Mode?Mode->IsMatchInputAllowed():State && State->GetSnapshot().Phase==EShadowMatchPhase::Active;
}

void AShadowHero::RequestInventoryAction(int32 Index,bool bDrop)
{
    if (!IsLocallyControlled() || !CanManageInventory() || !Inventory.IsValidIndex(Index)) return;
    const FGuid Token=Inventory[Index].InventoryToken;
    if (!Token.IsValid()) return;
    if (HasAuthority()) ApplyInventoryAction(Index,Token,bDrop);
    else ServerInventoryAction(Index,Token,bDrop);
}

void AShadowHero::ServerInventoryAction_Implementation(int32 Index,FGuid ExpectedToken,bool bDrop)
{
    if (Controller && !bIsBot) ApplyInventoryAction(Index,ExpectedToken,bDrop);
}

void AShadowHero::ApplyInventoryAction(int32 Index,FGuid ExpectedToken,bool bDrop)
{
    if (!HasAuthority() || !CanManageInventory() || !CanAct() ||
        !ShadowInventoryRules::MatchesSelection(Inventory,Index,ExpectedToken)) return;
    const float Now=GetWorld()->GetTimeSeconds();
    if (Now<NextInventoryAction) return;
    NextInventoryAction=Now+.20f;
    if (bDrop)
    {
        if (!SpawnEquipmentDrop(Inventory[Index],GetActorLocation()+GetActorForwardVector()*100.f-FVector(0,0,50))) return;
        Inventory.RemoveAt(Index);
        for (int32* Slot : {&EquippedWeapon,&EquippedArmor})
        {
            if (*Slot==Index) *Slot=INDEX_NONE;
            else if (*Slot>Index) --*Slot;
        }
    }
    else if (Inventory[Index].Kind==EShadowLootKind::Weapon) EquippedWeapon=Index;
    else if (Inventory[Index].Kind==EShadowLootKind::Armor) EquippedArmor=Index;
    RecalculateEquipment();
    ForceNetUpdate();
}

bool AShadowHero::SpawnEquipmentDrop(const FShadowEquipment& Item,const FVector& Position)
{
    if (!HasAuthority() || !Item.IsValidEquipment() || Position.ContainsNaN()) return false;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AShadowLoot* Drop=GetWorld()->SpawnActor<AShadowLoot>(AShadowLoot::StaticClass(),Position,FRotator::ZeroRotator,Params);
    if (!Drop) return false;
    if (!Drop->InitializeEquipment(Item))
    {
        Drop->Destroy();
        return false;
    }
    return true;
}

void AShadowHero::DropEquipment()
{
    const FVector Center=GetActorLocation()-FVector(0,0,50);
    for (int32 I=0;I<Inventory.Num();++I)
        SpawnEquipmentDrop(Inventory[I],Center+FVector((I%3-1)*65.f,(I/3-1)*65.f,0));
    for (int32 I=0;I<PotionCount;++I)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (AShadowLoot* Item=GetWorld()->SpawnActor<AShadowLoot>(AShadowLoot::StaticClass(),Center+FVector(100.f,I*45.f,0),FRotator::ZeroRotator,Params))
            Item->InitializeLoot(EShadowLootKind::Potion,1);
    }
    ClearInventory();
    PotionCount=0;
}

AShadowLegendaryChest* AShadowHero::FindNearbyChest() const
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>();
    if (Mode ? !Mode->IsMatchInputAllowed() : (!State || State->GetSnapshot().Phase!=EShadowMatchPhase::Active)) return nullptr;
    AShadowLegendaryChest* Best=nullptr;
    float BestDistance=FMath::Square(250.f);
    for (TActorIterator<AShadowLegendaryChest> It(GetWorld());It;++It)
    {
        if ((Mode && !Mode->IsRegisteredChest(*It)) || !It->CanInteract(this)) continue;
        const float D=FVector::DistSquared(GetActorLocation(),It->GetActorLocation()+FVector(0,0,45));
        if (D<=BestDistance) { BestDistance=D; Best=*It; }
    }
    return Best;
}

void AShadowHero::ApplyClassAppearance(EShadowHeroClass Appearance)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    VisualRoot->SetVisibility(true,true);
    const bool Knight=Appearance==EShadowHeroClass::Knight, Fighter=Appearance==EShadowHeroClass::Fighter,
        Assassin=Appearance==EShadowHeroClass::Assassin, Mage=Appearance==EShadowHeroClass::Mage, Archer=Appearance==EShadowHeroClass::Archer;
    Shield->SetVisibility(Knight);
    Head->SetVisibility(!Knight && !Assassin && !Mage && !Archer);
    Sword->SetVisibility(!Fighter && !Archer);
    Sword->SetRelativeScale3D(Mage?FVector(1.45,.06,.06):Assassin?FVector(.48,.09,.05):FVector(1.02,.12,.055));
    Sword->SetRelativeLocation(FVector(Assassin?25.f:53.f,0,0));
    VisualRoot->SetRelativeScale3D(FVector(Knight?1.06f:Fighter?1.08f:.94f,Knight?1.12f:Fighter?1.08f:.92f,1.f));
    const FLinearColor Cloth=Knight?FLinearColor(.13f,.20f,.37f):Fighter?FLinearColor(.42f,.18f,.07f):
        Assassin?FLinearColor(.085f,.085f,.12f):Mage?FLinearColor(.24f,.10f,.36f):FLinearColor(.18f,.29f,.12f);
    const FLinearColor Metal=Knight?FLinearColor(.48f,.53f,.60f):FLinearColor(.24f,.21f,.19f);
    const FLinearColor Trim=Knight?FLinearColor(.75f,.55f,.20f):FLinearColor(.48f,.32f,.17f);
    TArray<UStaticMeshComponent*> Parts;
    GetComponents<UStaticMeshComponent>(Parts);
    for (UStaticMeshComponent* Part : Parts)
    {
        if (!Part || !Part->IsAttachedTo(VisualRoot)) continue;
        const FString N=Part->GetName();
        if (N.StartsWith(TEXT("Bow"))) Part->SetVisibility(Archer);
        if (N==TEXT("StaffGem")) Part->SetVisibility(Mage);
        if (N==TEXT("Crossguard")) Part->SetVisibility(Knight || Assassin);
        if (N==TEXT("Helmet") || N==TEXT("Visor")) Part->SetVisibility(Knight);
        if (N==TEXT("Hood")) Part->SetVisibility(Assassin || Mage || Archer);
        if (N==TEXT("FaceInset") || N==TEXT("EyeBand")) Part->SetVisibility(!Knight);
        if (N==TEXT("Cape")) Part->SetVisibility(Knight || Mage || Archer);
        FLinearColor Color=Cloth;
        if (N.Contains(TEXT("Plate")) || N.Contains(TEXT("Pauldron")) || N.Contains(TEXT("Knee")) || N.Contains(TEXT("Greave")) || Part==Sword || Part==Shield || N==TEXT("Helmet")) Color=Metal;
        if (N==TEXT("Buckle") || N==TEXT("Crossguard") || N.StartsWith(TEXT("Bow"))) Color=Trim;
        if (N==TEXT("Visor") || N==TEXT("EyeBand")) Color=FLinearColor(.035f,.035f,.04f);
        if (Part==Head || N==TEXT("FaceInset")) Color=FLinearColor(.55f,.35f,.24f);
        if (N==TEXT("StaffGem")) Color=FLinearColor(.24f,.55f,.95f);
        UMaterialInstanceDynamic* MID=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
        if (!MID) MID=Part->CreateDynamicMaterialInstance(0);
        if (MID) MID->SetVectorParameterValue(TEXT("Color"),Color);
    }
    ApplySkeletalAppearance(Appearance);
}

void AShadowHero::ApplySkeletalAppearance(EShadowHeroClass Appearance)
{
    ActiveVisual=nullptr;
    ActiveVisualSequence=nullptr;
    PreviousVisualSequence=nullptr;
    PreviousVisualTime=CurrentVisualTime=LocomotionTime=0.f;
    LastVisualUpdate=LastVisualAttackStart=-1.f;
    VisualDodgeEnd=-1.f;
    if (GetNetMode()==NM_DedicatedServer || !GetMesh()) return;
    ConfigureVisualAttachment(VisualRightHand,FShadowVisualAttachment());
    ConfigureVisualAttachment(VisualLeftHand,FShadowVisualAttachment());
    for (int32 I=0;I<GetMesh()->GetNumMaterials();++I) GetMesh()->SetMaterial(I,nullptr);
    if (!LoadedVisualCatalog && !VisualCatalog.IsNull())
        LoadedVisualCatalog=VisualCatalog.LoadSynchronous();
    if (LoadedVisualCatalog) ActiveVisual=LoadedVisualCatalog->Find(Appearance);
    GetMesh()->SetVisibility(false);
    GetMesh()->SetSkeletalMesh(ActiveVisual?ActiveVisual->Mesh.Get():nullptr);
    if (!ActiveVisual) return; // Keep original class-specific static parts visible.
    GetMesh()->SetRelativeLocationAndRotation(ActiveVisual->Location,ActiveVisual->Rotation);
    GetMesh()->SetRelativeScale3D(FVector(ActiveVisual->Scale));
    CacheInitialMeshOffset(ActiveVisual->Location,ActiveVisual->Rotation);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetGenerateOverlapEvents(false);
    GetMesh()->SetOwnerNoSee(bOwnerCameraHidden);
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    if (ActiveVisual->BlendAnimClass)
    {
        GetMesh()->SetAnimInstanceClass(ActiveVisual->BlendAnimClass.Get());
        if (!Cast<UShadowVisualAnimInstance>(GetMesh()->GetAnimInstance()))
        {
            UE_LOG(LogTemp,Warning,TEXT("Shadow visuals: invalid AnimBP; using single node."));
            GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        }
    }
    for (const auto& Pair : ActiveVisual->MaterialOverrides)
    {
        const int32 Slot=GetMesh()->GetMaterialIndex(Pair.Key);
        if (Slot!=INDEX_NONE && Pair.Value) GetMesh()->SetMaterial(Slot,Pair.Value.Get());
        else UE_LOG(LogTemp,Warning,TEXT("Shadow visuals: invalid material slot %s"),*Pair.Key.ToString());
    }
    // Keep bone transforms current when visible so attached props follow hands.
    GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    ConfigureVisualAttachment(VisualRightHand,ActiveVisual->RightHand);
    ConfigureVisualAttachment(VisualLeftHand,ActiveVisual->LeftHand);
    VisualRoot->SetVisibility(false,true);
    GetMesh()->SetVisibility(true);
    UpdateSkeletalPose(CombatClock());
}

void AShadowHero::ConfigureVisualAttachment(UStaticMeshComponent* Part,const FShadowVisualAttachment& Attachment)
{
    if (!Part || !GetMesh()) return;
    Part->SetVisibility(false);
    Part->SetStaticMesh(nullptr);
    Part->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    if (!Attachment.Mesh) return;
    const FVector Scale=Attachment.Offset.GetScale3D();
    if (Attachment.Socket.IsNone() || !GetMesh()->DoesSocketExist(Attachment.Socket) ||
        Attachment.Offset.ContainsNaN() || Scale.GetMin()<=0.f || Scale.GetMax()>5.f)
    {
        UE_LOG(LogTemp,Warning,TEXT("Shadow visuals: invalid equipment socket/offset %s"),*Attachment.Socket.ToString());
        return;
    }
    if (!Part->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetIncludingScale,Attachment.Socket)) return;
    Part->SetRelativeTransform(Attachment.Offset);
    Part->SetStaticMesh(Attachment.Mesh.Get());
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetOwnerNoSee(bOwnerCameraHidden);
    Part->SetVisibility(true);
}

bool AShadowHero::UpdateSkeletalPose(float Now)
{
    if (!ActiveVisual || !GetMesh()) return false;
    EShadowVisualClip State=EShadowVisualClip::Idle;
    const EShadowVisualClip AttackVisual=IsKnight() && AttackStyle==3 && KnightQStep>0?
        ShadowVisualRules::AttackClip(KnightQStep-1):ShadowVisualRules::AttackClip(AttackStyle);
    if (Health<=0.f) State=EShadowVisualClip::Death;
    else if (bClassSelected && Now<DodgeEnds)
    {
        if (VisualDodgeEnd!=DodgeEnds)
        {
            VisualDodgeEnd=DodgeEnds;
            VisualDodgeClip=ShadowVisualRules::ChooseDodge(ClassData().bRanged,FVector::DotProduct(DodgeDirection,GetActorRightVector()));
        }
        State=VisualDodgeClip;
    }
    else if (bClassSelected && bAttacking) State=AttackVisual;
    else if (bClassSelected && IsStunned()) State=EShadowVisualClip::Stun;
    else if (bClassSelected && bGuarding) State=EShadowVisualClip::Guard;
    else if (GetCharacterMovement()->IsFalling()) State=EShadowVisualClip::Jump;
    else if (bClassSelected && Now<HurtUntil) State=EShadowVisualClip::Hurt;
    else if (GetVelocity().SizeSquared2D()>FMath::Square(15.f))
        State=bSprinting?EShadowVisualClip::Run:EShadowVisualClip::Walk;

    const FShadowVisualAnimation* Clip=ActiveVisual->Clips.Find(State);
    const bool bDodge=State==EShadowVisualClip::Dodge || State==EShadowVisualClip::DodgeBack ||
        State==EShadowVisualClip::DodgeLeft || State==EShadowVisualClip::DodgeRight;
    if (!Clip && bDodge) Clip=ActiveVisual->Clips.Find(EShadowVisualClip::Dodge);
    if (!Clip) Clip=ActiveVisual->Clips.Find(EShadowVisualClip::Idle);
    if (!Clip || !Clip->Sequence) return false;
    UAnimSequence* Sequence=Clip->Sequence.Get();
    const bool bAttack=bClassSelected && bAttacking && State==AttackVisual;
    const bool bLoop=State==EShadowVisualClip::Idle || State==EShadowVisualClip::Walk ||
        State==EShadowVisualClip::Run || State==EShadowVisualClip::Guard || State==EShadowVisualClip::Stun ||
        State==EShadowVisualClip::Jump;
    const float Delta=LastVisualUpdate<0.f?0.f:FMath::Clamp(Now-LastVisualUpdate,0.f,.10f);
    LastVisualUpdate=Now;
    UShadowVisualAnimInstance* BlendInstance=Cast<UShadowVisualAnimInstance>(GetMesh()->GetAnimInstance());
    const bool bNewAttack=bAttack && AttackStart!=LastVisualAttackStart;
    if (bAttack) LastVisualAttackStart=AttackStart;
    if (ActiveVisualSequence!=Sequence || LastVisualClip!=State || bNewAttack)
    {
        PreviousVisualSequence=ActiveVisualSequence?ActiveVisualSequence.Get():Sequence;
        PreviousVisualTime=CurrentVisualTime;
        VisualTransitionStarted=Now;
        VisualTransitionDuration=ActiveVisualSequence?
            ShadowVisualRules::TransitionDuration(ActiveVisual->BlendSeconds,bAttack,bDodge,HitAt-AttackStart):0.f;
        if (State==EShadowVisualClip::Death) VisualTransitionDuration=0.f;
        const bool bWasLocomotion=LastVisualClip==EShadowVisualClip::Walk || LastVisualClip==EShadowVisualClip::Run;
        const bool bIsLocomotion=State==EShadowVisualClip::Walk || State==EShadowVisualClip::Run;
        if (!bWasLocomotion || !bIsLocomotion) LocomotionTime=0.f;
        else if (ActiveVisualSequence && ActiveVisualSequence->GetPlayLength()>0.f)
            LocomotionTime=FMath::Fmod(LocomotionTime,ActiveVisualSequence->GetPlayLength())/ActiveVisualSequence->GetPlayLength()*Sequence->GetPlayLength();
        ActiveVisualSequence=Sequence;
        LastVisualClip=State;
        VisualStateStarted=Now;
        if (!BlendInstance)
        {
            GetMesh()->PlayAnimation(Sequence,bLoop);
            // Use authoritative replicated timing, not animation events/root motion.
            GetMesh()->SetPlayRate(0.f);
            if (UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance())
                Instance->SetPlaying(false);
        }
    }
    const float Length=Sequence->GetPlayLength();
    float Position=FMath::Max(0.f,Now-VisualStateStarted);
    if (bAttack) Position=Length*ShadowVisualRules::AttackPhase(Now,AttackStart,HitAt,AttackEnds,Clip->ImpactPhase);
    else if (bDodge) Position=Length*ShadowVisualRules::Phase(Now,DodgeEnds-DodgeDuration(),DodgeEnds);
    else if (bLoop)
    {
        const float Rate=State==EShadowVisualClip::Walk?FMath::Clamp(static_cast<float>(GetVelocity().Size2D())/FMath::Max(1.f,WalkSpeed),.5f,1.5f):
            State==EShadowVisualClip::Run?FMath::Clamp(static_cast<float>(GetVelocity().Size2D())/FMath::Max(1.f,SprintSpeed),.5f,1.5f):1.f;
        LocomotionTime=FMath::Fmod(LocomotionTime+Delta*Rate,Length);
        Position=LocomotionTime;
    }
    else Position=FMath::Min(Position,Length);
    CurrentVisualTime=Position;
    if (BlendInstance)
        BlendInstance->SetVisualFrame(PreviousVisualSequence.Get(),PreviousVisualTime,Sequence,Position,
            ShadowVisualRules::BlendAlpha(Now-VisualTransitionStarted,VisualTransitionDuration));
    else GetMesh()->SetPosition(Position,false);
    return true;
}

void AShadowHero::CreateMenuStage()
{
    if (!MenuStage.IsEmpty() || GetNetMode()!=NM_Standalone || !IsLocallyControlled() || !Sword->GetStaticMesh()) return;
    auto Add=[this](const FVector& Location,const FVector& Scale,const FLinearColor& Color)
    {
        UStaticMeshComponent* Part=NewObject<UStaticMeshComponent>(this);
        if (!Part) return;
        AddInstanceComponent(Part);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(Sword->GetStaticMesh());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetRelativeLocation(Location);
        Part->SetRelativeScale3D(Scale);
        Part->RegisterComponent();
        if (UMaterialInstanceDynamic* MID=Part->CreateDynamicMaterialInstance(0))
            MID->SetVectorParameterValue(TEXT("Color"),Color);
        MenuStage.Add(Part);
    };
    const FLinearColor Basalt(.07f,.09f,.10f),Copper(.41f,.21f,.11f),Patina(.12f,.28f,.25f);
    Add(FVector(0,0,-107),FVector(2.8,2.8,.16),Basalt);
    Add(FVector(-210,-150,25),FVector(.42,.48,2.6),Basalt);
    Add(FVector(-210,150,25),FVector(.42,.48,2.6),Basalt);
    Add(FVector(-210,0,145),FVector(.55,3.4,.22),Copper);
    Add(FVector(-184,-95,40),FVector(.09,.50,1.12),Patina);
    Add(FVector(-184,95,40),FVector(.09,.50,1.12),Patina);
    Add(FVector(0,-130,-97),FVector(2.6,.045,.035),Copper);
    Add(FVector(0,130,-97),FVector(2.6,.045,.035),Copper);
}

void AShadowHero::ClearMenuStage()
{
    for (UStaticMeshComponent* Part : MenuStage)
        if (IsValid(Part)) Part->DestroyComponent();
    MenuStage.Reset();
}

bool AShadowHero::ShowMenuKnight()
{
    if (!bMenuKnightLoadAttempted)
    {
        bMenuKnightLoadAttempted=true;
        if (UStaticMesh* ShowcaseMesh=MenuKnightMesh.LoadSynchronous())
        {
            MenuKnight=NewObject<UStaticMeshComponent>(this);
            AddInstanceComponent(MenuKnight);
            MenuKnight->SetupAttachment(GetRootComponent());
            MenuKnight->SetStaticMesh(ShowcaseMesh);
            MenuKnight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            MenuKnight->SetGenerateOverlapEvents(false);
            MenuKnight->SetRelativeLocationAndRotation(FVector(0,0,-96),FRotator(0,-90,0));
            MenuKnight->SetVisibility(false);
            MenuKnight->RegisterComponent();
        }
    }
    if (!MenuKnight) return false;
    if (!MenuKnight->IsVisible())
    {
        MenuKnight->SetVisibility(true);
        VisualRoot->SetVisibility(false,true);
        GetMesh()->SetVisibility(false,true);
        LastLobbyAppearance=INDEX_NONE;
    }
    return true;
}

void AShadowHero::UpdateClassPreview()
{
    if (!IsLocallyControlled() || GetNetMode()!=NM_Standalone) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const bool bLobby=Mode && Mode->GetMenuScreen()==EShadowMenuScreen::Lobby;
    const AShadowPlayerController* PC=Cast<AShadowPlayerController>(GetController());
    const bool bMain=Mode && Mode->GetMenuScreen()==EShadowMenuScreen::Main && (!PC || !PC->IsAccountMenuOpen());
    if ((bMain || bLobby) && !bClassSelected)
    {
        if (!bMain || !ShowMenuKnight())
        {
            if (MenuKnight && MenuKnight->IsVisible()) MenuKnight->SetVisibility(false);
            const int32 Index=bMain?static_cast<int32>(EShadowHeroClass::Knight):Mode->GetLobbyClass();
            if (LastLobbyAppearance!=Index)
            {
                ApplyClassAppearance(static_cast<EShadowHeroClass>(Index));
                LastLobbyAppearance=Index;
            }
        }
        if (!bClassPreview)
        {
            MenuPreviewStarted=GetWorld()->GetTimeSeconds();
            CameraBoom->bUsePawnControlRotation=false;
            bClassPreview=true;
            CreateMenuStage();
        }
        const float T=FMath::Max(0.f,GetWorld()->GetTimeSeconds()-MenuPreviewStarted);
        const float Delta=GetWorld()->GetDeltaSeconds();
        CameraBoom->SetRelativeRotation(ShadowMenuPresentation::CameraRotation(T,bLobby));
        CameraBoom->TargetArmLength=FMath::FInterpTo(CameraBoom->TargetArmLength,ShadowMenuPresentation::ArmLength(T,bLobby),Delta,5.f);
        CameraBoom->SocketOffset=FMath::VInterpTo(CameraBoom->SocketOffset,ShadowMenuPresentation::SocketOffset(bLobby),Delta,5.f);
        CameraBoom->SetRelativeLocation(FVector(0,0,10));
        FollowCamera->FieldOfView=FMath::FInterpTo(FollowCamera->FieldOfView,50.f,Delta,5.f);
    }
    else if (bClassPreview) ResetGameplayCamera();
}

void AShadowHero::ResetGameplayCamera()
{
    if (!CameraBoom || !FollowCamera || !IsLocallyControlled()) return;
    ClearMenuStage();
    if (MenuKnight) MenuKnight->SetVisibility(false);
    CameraBoom->SetRelativeLocation(FVector(0,0,55));
    CameraBoom->SetRelativeRotation(FRotator::ZeroRotator);
    CameraBoom->bUsePawnControlRotation=true;
    CameraBoom->TargetArmLength=435.f;
    CameraBoom->SocketOffset=FVector(0,45,65);
    CameraBoom->bDoCollisionTest=true;
    FollowCamera->FieldOfView=90.f;
    FollowCamera->PostProcessBlendWeight=0.f;
    bClassPreview=false;
}

void AShadowHero::UpdateCameraVisibility()
{
    if (!IsLocallyControlled() || !FollowCamera) return;
    // Never allow the local cape, hood or armor to fill the camera when the
    // spring arm retracts against a wall. Other players still see the model.
    const double Distance=FVector::DistSquared(FollowCamera->GetComponentLocation(),GetActorLocation());
    const bool bHide=!bClassPreview && bClassSelected && Distance<FMath::Square(bOwnerCameraHidden?155.0:125.0);
    if (bHide==bOwnerCameraHidden) return;
    bOwnerCameraHidden=bHide;
    if (GetMesh()) GetMesh()->SetOwnerNoSee(bHide);
    TArray<UStaticMeshComponent*> Parts;
    GetComponents<UStaticMeshComponent>(Parts);
    for (UStaticMeshComponent* Part : Parts)
        if (Part) Part->SetOwnerNoSee(bHide);
}

bool AShadowHero::MoveCombatStep(const FVector& Direction,float Distance,FHitResult* Hit)
{
    if (!HasAuthority() || Distance<=0.f || Direction.IsNearlyZero()) return false;
    const FVector Goal=GetActorLocation()+Direction*Distance;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    FHitResult Floor;
    const float HalfHeight=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if (!GetWorld()->LineTraceSingleByChannel(Floor,Goal+FVector(0,0,15),Goal-FVector(0,0,HalfHeight+45.f),ECC_Visibility,Query)
        || Floor.ImpactNormal.Z<.65f || FMath::Abs(Floor.ImpactPoint.Z+HalfHeight-Goal.Z)>40.f) return false;
    FHitResult Block;
    AddActorWorldOffset(Direction*Distance,true,&Block);
    if (Hit) *Hit=Block;
    return !Block.bBlockingHit;
}

void AShadowHero::UpdateCombatTravel(float Now)
{
    if (!HasAuthority() || Health<=0.f || IsStunned()) { DodgeDirection=FVector::ZeroVector; return; }
    if (!DodgeDirection.IsNearlyZero())
    {
        const float Phase=FMath::Clamp(1.f-(DodgeEnds-Now)/DodgeDuration(),0.f,1.f);
        const float Length=HeroClass==EShadowHeroClass::Knight?260.f:HeroClass==EShadowHeroClass::Fighter?285.f:
            HeroClass==EShadowHeroClass::Assassin?340.f:240.f;
        const float Target=Length*Phase*Phase*(3.f-2.f*Phase);
        if (!bDodgeTravelBlocked && Target>DodgeTravel)
            bDodgeTravelBlocked=!MoveCombatStep(DodgeDirection,Target-DodgeTravel);
        DodgeTravel=Target;
        // Keep the original direction for replicated animation while blocked.
        if (Phase>=1.f) DodgeDirection=FVector::ZeroVector;
    }
    if (bAttacking && !ClassData().bRanged && bHitPending)
    {
        const float P=FMath::Clamp((Now-AttackStart)/FMath::Max(.01f,HitAt-AttackStart),0.f,1.f);
        const bool bKnightDash=IsKnight() && AttackStyle==4;
        const bool bAssassinDash=HeroClass==EShadowHeroClass::Assassin && AttackStyle==4;
        const float Length=bKnightDash?ShadowKnightRules::DashDistance:
            bAssassinDash?220.f:(AttackStyle<3?FMath::Max(30.f,KnightBasicLunge):0.f);
        const float Target=Length*P*P*(3.f-2.f*P);
        if (Target>AttackTravel)
        {
            FHitResult Block;
            if (MoveCombatStep(AttackDirection,Target-AttackTravel,&Block))
                AttackTravel=Target;
            else
            {
                AttackTravel=Length;
                if (bKnightDash)
                {
                    AActor* Contact=Block.GetActor();
                    PendingStun=KnightDashShield>0.f?PendingStun:0.f;
                    KnightDashShield=0.f;
                    bHitPending=false;
                    if (Contact) ResolveHit(Contact);
                }
            }
        }
    }
}

void AShadowHero::StartNetworkClass(EShadowHeroClass NewClass)
{
    if (!HasAuthority() || GetNetMode()==NM_Standalone) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->IsNetworkLobby() && Mode->IsMatchInputAllowed()) SelectClass(NewClass);
}

float AShadowHero::CombatClock() const
{
    if (GetNetMode()==NM_Client)
        if (const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>())
            return static_cast<float>(State->GetServerWorldTimeSeconds());
    return GetWorld()->GetTimeSeconds();
}

bool AShadowHero::ForwardCombatAction(uint8 Action)
{
    if (HasAuthority()) return false;
    if (IsLocallyControlled() && bClassSelected && Health>0.f && Controller)
        ServerCombatAction(Action,Controller->GetControlRotation(),
            Action==10?GetLastMovementInputVector().GetSafeNormal2D():FVector::ZeroVector);
    return true;
}

void AShadowHero::ServerCombatAction_Implementation(uint8 Action,FRotator Aim,FVector DodgeIntent)
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || !Mode->IsNetworkLobby() || !Mode->IsMatchInputAllowed() ||
        !bClassSelected || Health<=0.f || !Controller || Action>16 || Aim.ContainsNaN()) return;
    const float Now=GetWorld()->GetTimeSeconds();
    // Releases are not throttled, avoiding stuck guard/sprint.
    if (Action==6) { StopGuard(); return; }
    if (Action==8) { StopSprint(); return; }
    if (Action==10 && !ShadowCombatRules::IsValidDodgeIntent(DodgeIntent)) return;
    if (Now<NextNetworkAction) return;
    NextNetworkAction=Now+.06f;
    Controller->SetControlRotation(FRotator(FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch),-80.f,80.f),
        FRotator::NormalizeAxis(Aim.Yaw),0.f));
    switch (Action)
    {
        case 0: BasicAttack(); break;
        case 1: case 2: case 3: case 4: UseSkill(Action-1); break;
        case 5: StartGuard(); break;
        case 7: StartSprint(); break;
        case 9: TryCombatJump(); break;
        case 10: StartDodgeFromIntent(DodgeIntent); break;
        case 11: CollectLoot(); break;
        case 12: DrinkPotion(); break;
        case 13: case 14: case 15: case 16: UpgradeSkill(Action-13); break;
        default: break;
    }
}

void AShadowHero::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadowHero,Health);
    DOREPLIFETIME(AShadowHero,MaxHealth);
    DOREPLIFETIME(AShadowHero,HeroClass);
    DOREPLIFETIME(AShadowHero,bClassSelected);
    DOREPLIFETIME_CONDITION(AShadowHero,Inventory,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AShadowHero,EquippedWeapon,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AShadowHero,EquippedArmor,COND_OwnerOnly);
    DOREPLIFETIME(AShadowHero,WeaponTier);
    DOREPLIFETIME(AShadowHero,ArmorTier);
    DOREPLIFETIME(AShadowHero,PotionCount);
    DOREPLIFETIME(AShadowHero,HeroLevel);
    DOREPLIFETIME(AShadowHero,Experience);
    DOREPLIFETIME(AShadowHero,SkillPoints);
    DOREPLIFETIME(AShadowHero,bIsBot);
    DOREPLIFETIME(AShadowHero,BotNumber);
    DOREPLIFETIME(AShadowHero,Eliminations);
    DOREPLIFETIME(AShadowHero,FogDamageMultiplier);
    DOREPLIFETIME(AShadowHero,FogDebuffExpires);
    DOREPLIFETIME(AShadowHero,bInFog);
    DOREPLIFETIME(AShadowHero,NextPotionAt);
    DOREPLIFETIME(AShadowHero,StunnedUntil);
    DOREPLIFETIME(AShadowHero,SlowedUntil);
    DOREPLIFETIME(AShadowHero,SkillRanks);
    DOREPLIFETIME(AShadowHero,HurtUntil);
    DOREPLIFETIME(AShadowHero,AttackStyle);
    DOREPLIFETIME(AShadowHero,KnightQStep);
    DOREPLIFETIME(AShadowHero,KnightQReadyAt);
    DOREPLIFETIME(AShadowHero,KnightQDeadline);
    DOREPLIFETIME(AShadowHero,KnightSlowedUntil);
    DOREPLIFETIME(AShadowHero,KnightDashShield);
    DOREPLIFETIME(AShadowHero,KnightShoutShield);
    DOREPLIFETIME(AShadowHero,KnightShoutShieldUntil);
    DOREPLIFETIME(AShadowHero,KnightLungeUntil);
    DOREPLIFETIME(AShadowHero,KnightCharge);
    DOREPLIFETIME(AShadowHero,KnightShoutImpactAt);
    DOREPLIFETIME(AShadowHero,bSprinting);
    DOREPLIFETIME(AShadowHero,bGuarding);
    DOREPLIFETIME(AShadowHero,bAttacking);
    DOREPLIFETIME(AShadowHero,ComboStep);
    DOREPLIFETIME(AShadowHero,AttackStart);
    DOREPLIFETIME(AShadowHero,HitAt);
    DOREPLIFETIME(AShadowHero,AttackEnds);
    DOREPLIFETIME(AShadowHero,DodgeEnds);
    DOREPLIFETIME(AShadowHero,DodgeDirection);
    DOREPLIFETIME(AShadowHero,NextSkill);
}
