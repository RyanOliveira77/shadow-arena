#include "ShadowHero.h"
#include "ShadowProgression.h"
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
#include "Engine/StaticMesh.h"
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

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 90.f;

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
    if (Sphere.Succeeded()) Head->SetStaticMesh(Sphere.Object);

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
    RightArm = MakePivot(TEXT("RightArm"), FVector(0,36,40));
    LeftArm = MakePivot(TEXT("LeftArm"), FVector(0,-36,40));
    RightLeg = MakePivot(TEXT("RightLeg"), FVector(0,15,-18));
    LeftLeg = MakePivot(TEXT("LeftLeg"), FVector(0,-15,-18));
    MakePart(TEXT("RightGauntlet"),RightArm,FVector(0,0,-27),FVector(.18,.18,.54),CubeMesh);
    MakePart(TEXT("LeftGauntlet"),LeftArm,FVector(0,0,-27),FVector(.18,.18,.54),CubeMesh);
    MakePart(TEXT("RightPauldron"),RightArm,FVector(0,0,-5),FVector(.27,.27,.20),CubeMesh);
    MakePart(TEXT("LeftPauldron"),LeftArm,FVector(0,0,-5),FVector(.27,.27,.20),CubeMesh);
    MakePart(TEXT("RightGreave"),RightLeg,FVector(0,0,-32),FVector(.23,.23,.66),CubeMesh);
    MakePart(TEXT("LeftGreave"),LeftLeg,FVector(0,0,-32),FVector(.23,.23,.66),CubeMesh);
    MakePart(TEXT("RightBoot"),RightLeg,FVector(8,0,-70),FVector(.36,.25,.16),CubeMesh);
    MakePart(TEXT("LeftBoot"),LeftLeg,FVector(8,0,-70),FVector(.36,.25,.16),CubeMesh);
    MakePart(TEXT("Belt"),VisualRoot,FVector(0,0,-14),FVector(.42,.59,.12),CubeMesh);
    MakePart(TEXT("Visor"),Head,FVector(35,0,0),FVector(.25,.85,.20),CubeMesh);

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
    if (Cube.Succeeded()) Shield->SetStaticMesh(Cube.Object);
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

bool AShadowHero::SpendStamina(float Cost)
{
    if (Stamina < Cost) return false;
    Stamina -= Cost;
    RegenAt = GetWorld()->GetTimeSeconds() + 0.65f;
    return true;
}

void AShadowHero::TryCombatJump() { if (ForwardCombatAction(9)) return; if (CanAct()) Jump(); }
void AShadowHero::StartSprint() { if (ForwardCombatAction(7)) return; if (CanMove() && bClassSelected && Health > 0.f && !IsStunned()) bSprinting = true; RefreshSpeed(); }
void AShadowHero::StopSprint() { if (ForwardCombatAction(8)) return; bSprinting = false; RefreshSpeed(); }

void AShadowHero::RefreshSpeed()
{
    GetCharacterMovement()->bOrientRotationToMovement = !bGuarding;
    GetCharacterMovement()->MaxWalkSpeed = bGuarding ? WalkSpeed*0.48f :
        (bSprinting && Stamina > 0.f ? SprintSpeed : WalkSpeed);
    if (GetWorld() && CombatClock()<SlowedUntil) GetCharacterMovement()->MaxWalkSpeed *= .65f;
    if (GetNetMode()!=NM_Standalone && bClassSelected && !CanMove())
        GetCharacterMovement()->MaxWalkSpeed=0.f;
}

void AShadowHero::FaceCamera()
{
    if (Controller) SetActorRotation(FRotator(0.f,Controller->GetControlRotation().Yaw,0.f));
}

void AShadowHero::StartGuard()
{
    if (ForwardCombatAction(5)) return;
    if (!CanAct() || Stamina < 5.f) return;
    bGuarding = true;
    FaceCamera();
    RefreshSpeed();
}

void AShadowHero::StopGuard() { if (ForwardCombatAction(6)) return; bGuarding = false; RefreshSpeed(); }

void AShadowHero::Dodge()
{
    if (ForwardCombatAction(10)) return;
    if (!CanAct() || !SpendStamina(ClassData().DodgeCost)) return;
    FVector Direction = GetLastMovementInputVector().GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = GetActorForwardVector();
    SetActorRotation(FRotator(0.f,Direction.Rotation().Yaw,0.f));
    DodgeEnds = GetWorld()->GetTimeSeconds() + 0.28f;
    GetCharacterMovement()->StopMovementImmediately();
    LaunchCharacter(Direction * ClassData().DodgeSpeed, true, false);
}

void AShadowHero::BasicAttack()
{
    if (ForwardCombatAction(0)) return;
    const float Now = GetWorld()->GetTimeSeconds();
    if (bAttacking)
    {
        if (Health > 0.f && ComboStep > 0 && ComboStep < 3 && Now >= AttackStart + (AttackEnds-AttackStart)*0.4f)
            bComboQueued = true;
        return;
    }
    if (!CanAct() || !SpendStamina(8.f)) return;
    ComboStep = Now <= ComboExpires && ComboStep < 3 ? ComboStep + 1 : 1;
    const auto& Data=ClassData();
    AttackStyle = ComboStep-1;
    PendingStun=PendingSlow=0.f;
    bSingleTarget=Data.bRanged;
    BeginAttack(Data.BasicDamage[ComboStep-1]*ShadowProgression::BasicMultiplier(HeroLevel),Data.BasicReach,Data.BasicRadius,Data.BasicWindup,Data.BasicDuration+(ComboStep==3?.13f:0.f));
    ComboExpires = AttackEnds + 0.50f;
}

void AShadowHero::SkillQ() { UseSkill(0); }
void AShadowHero::SkillE() { UseSkill(1); }
void AShadowHero::SkillF() { UseSkill(2); }
void AShadowHero::SkillR() { UseSkill(3); }

float AShadowHero::GetSkillCooldown(int32 Index) const
{
    return Index >= 0 && Index < 4 && GetWorld() ?
        FMath::Max(0.f,NextSkill[Index]-CombatClock()) : 0.f;
}

void AShadowHero::UseSkill(int32 Index)
{
    if (Index<0 || Index>3) return;
    if (ForwardCombatAction(static_cast<uint8>(1+Index))) return;
    if (Index<0 || Index>=4 || SkillRanks[Index]<=0 || !CanAct() || GetSkillCooldown(Index)>0.f) return;
    const FShadowSkill& Skill=ClassData().Skills[Index];
    if (!SpendStamina(Skill.Cost)) return;
    NextSkill[Index]=GetWorld()->GetTimeSeconds()+Skill.Cooldown*ShadowProgression::SkillCooldownMultiplier(SkillRanks[Index]);
    ComboStep=0;
    bComboQueued=false;
    AttackStyle=Index+3;
    PendingStun=Skill.Stun;
    PendingSlow=Skill.Slow;
    bSingleTarget=Skill.bSingleTarget;
    if (Index==1 && (HeroClass==EShadowHeroClass::Knight || HeroClass==EShadowHeroClass::Assassin))
    {
        FaceCamera();
        FHitResult Block;
        AddActorWorldOffset(GetActorForwardVector()*90.f,true,&Block);
    }
    BeginAttack(Skill.Damage*ShadowProgression::SkillDamageMultiplier(SkillRanks[Index]),Skill.Reach,Skill.Radius,Skill.Windup,Skill.Duration);
}

void AShadowHero::BeginAttack(float Damage,float Reach,float Radius,float Windup,float Duration)
{
    FaceCamera();
    if (Controller) NetworkAttackAim=Controller->GetControlRotation().Vector().GetSafeNormal();
    GetCharacterMovement()->StopMovementImmediately();
    AttackStart = GetWorld()->GetTimeSeconds();
    HitAt = AttackStart + Windup;
    AttackEnds = AttackStart + Duration;
    PendingDamage = Damage;
    PendingReach = Reach;
    PendingRadius = Radius;
    bAttacking = true;
    bHitPending = true;
}

void AShadowHero::ResolveHit()
{
    const FVector Start = GetActorLocation();
    FVector Aim=GetActorForwardVector();
    if (!HasAuthority()) return;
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
    TArray<FHitResult> Hits;
    GetWorld()->SweepMultiByObjectType(Hits,Start,End,FQuat::Identity,Objects,
        FCollisionShape::MakeSphere(PendingRadius),Params);
    Hits.Sort([Start](const FHitResult& A,const FHitResult& B)
    {
        return FVector::DistSquared(Start,A.ImpactPoint)<FVector::DistSquared(Start,B.ImpactPoint);
    });
    UpdateFogDebuff();
    const float ZoneMultiplier=GetFogDamageMultiplier();
    const float EquippedDamage=PendingDamage*(1.f+AShadowLoot::WeaponBonus(WeaponTier))*(HeroClass==EShadowHeroClass::Mage && AttackStyle>=3?1.15f:1.f);
    TSet<AActor*> Damaged;
    for (const FHitResult& Hit : Hits)
    {
        AActor* Target = Hit.GetActor();
        if (!IsValid(Target) || Target == this || Damaged.Contains(Target)) continue;
        if (const AShadowHero* Other=Cast<AShadowHero>(Target))
            if (!Other->bClassSelected || Other->Health<=0.f) continue;
        const FVector Offset = (Target->GetActorLocation()-Start).GetSafeNormal2D();
        if (FVector::DotProduct(GetActorForwardVector(),Offset) < 0.15f) continue;
        FHitResult Wall;
        FCollisionQueryParams Sight;
        Sight.AddIgnoredActor(this);
        Sight.AddIgnoredActor(Target);
        if (GetWorld()->LineTraceSingleByChannel(Wall,Start,Target->GetActorLocation(),ECC_Visibility,Sight)) continue;
        Damaged.Add(Target);
        float Passive=1.f;
        if (HeroClass==EShadowHeroClass::Assassin && FVector::DotProduct(Target->GetActorForwardVector(),(Start-Target->GetActorLocation()).GetSafeNormal2D())<-.5f) Passive=1.3f;
        if (HeroClass==EShadowHeroClass::Archer && FVector::DistSquared2D(Start,Target->GetActorLocation())>=FMath::Square(800.f)) Passive=1.2f;
        const float Dealt=UGameplayStatics::ApplyDamage(Target,EquippedDamage*ZoneMultiplier*Passive,GetController(),this,UDamageType::StaticClass());
        if (Dealt>0.f)
        {
            if (AShadowTrainingTarget* Monster=Cast<AShadowTrainingTarget>(Target)) Monster->ApplyControl(PendingStun,PendingSlow);
            else if (AShadowHero* Other=Cast<AShadowHero>(Target)) Other->ApplyControl(PendingStun,PendingSlow);
        }
        const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
        if (bSingleTarget || (Mode && Mode->IsMatchFinished())) break;
    }
    DrawDebugLine(GetWorld(),Start,End,FColor::Yellow,false,0.15f,0,3.f);
}

void AShadowHero::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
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
    if (!bClassSelected) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->IsMatchFinished()) { UpdatePrototypePose(DeltaSeconds,Now); return; }
    RefreshSpeed();
    if (Health <= 0.f) { UpdatePrototypePose(DeltaSeconds,Now); return; }
    UpdateFogDebuff();
    if (bIsBot) TickBot(DeltaSeconds,Now);
    if (bGuarding)
    {
        FaceCamera();
        if (!SpendStamina(5.f*DeltaSeconds)) StopGuard();
    }
    else if (bSprinting && CanMove() && GetVelocity().SizeSquared2D() > FMath::Square(30.f))
    {
        if (!SpendStamina(10.f*DeltaSeconds)) { bSprinting=false; RefreshSpeed(); }
    }
    else if (Now >= RegenAt)
    {
        Stamina = FMath::Min(100.f,Stamina+ClassData().Regen*DeltaSeconds);
    }
    if (bAttacking)
    {
        if (bHitPending && Now >= HitAt) { bHitPending=false; ResolveHit(); }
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
    if (!HasAuthority() || (Mode && Mode->IsMatchFinished()) || !bClassSelected || Health <= 0.f || DamageAmount <= 0.f || GetWorld()->GetTimeSeconds() < DodgeEnds) return 0.f;
    float Actual = DamageAmount;
    if (bGuarding && IsValid(DamageCauser))
    {
        const FVector Direction=(DamageCauser->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
        if (FVector::DotProduct(GetActorForwardVector(),Direction) >= 0.35f)
        {
            if (SpendStamina(DamageAmount*0.5f)) Actual *= ClassData().GuardMultiplier;
            else StopGuard();
        }
    }
    Actual *= (1.f-AShadowLoot::ArmorReduction(ArmorTier))*ClassData().DamageTakenMultiplier;
    Actual = FMath::Min(Health,Actual);
    Health -= Actual;
    HurtUntil = GetWorld()->GetTimeSeconds()+0.16f;
    if (Health <= 0.f)
    {
        bAttacking=bHitPending=bComboQueued=bSprinting=bGuarding=false;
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
    Stamina=100.f;
    StunnedUntil=SlowedUntil=NextControlAt=0.f;
    WeaponTier=ArmorTier=PotionCount=0;
    NextPotionAt=0.f;
    ClearFogDebuff();
    UpdateFogDebuff();
    HurtUntil=0.f;
    ComboStep=0;
    ComboExpires=AttackStart=HitAt=AttackEnds=DodgeEnds=RegenAt=0.f;
    for (float& Time : NextSkill) Time=0.f;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    RefreshSpeed();
}

void AShadowHero::UpdatePrototypePose(float DeltaSeconds, float Now)
{
    const float Speed = GetVelocity().Size2D();
    const float Weight = FMath::Clamp(Speed/WalkSpeed,0.f,1.f);
    GaitPhase = FMath::Fmod(GaitPhase+DeltaSeconds*(Speed/55.f),2.f*PI);
    const float Stride = FMath::Sin(GaitPhase)*34.f*Weight;
    FRotator Torso(0,0,0), ArmR(-12.f-Stride*.65f,0,0), ArmL(-12.f+Stride*.65f,0,0);
    FRotator LegR(Stride,0,0), LegL(-Stride,0,0), Weapon(0,0,0);
    FVector RootOffset(0,0,FMath::Abs(FMath::Sin(GaitPhase))*2.5f*Weight);
    if (Health <= 0.f)
    {
        Torso = FRotator(-85,0,0); RootOffset.Z=-62.f;
        ArmR=ArmL=LegR=LegL=FRotator::ZeroRotator;
    }
    else if (Now < DodgeEnds)
    {
        Torso=FRotator(35,0,0); RootOffset.Z=-35.f;
        LegR=FRotator(-55,0,0); LegL=FRotator(35,0,0);
        ArmR=ArmL=FRotator(-40,0,0);
    }
    else if (bAttacking)
    {
        const float Wind = FMath::Clamp((Now-AttackStart)/FMath::Max(.01f,HitAt-AttackStart),0.f,1.f);
        const float Recovery = FMath::Clamp((Now-HitAt)/FMath::Max(.01f,AttackEnds-HitAt),0.f,1.f);
        const float Stroke = Now < HitAt ? FMath::Lerp(-1.f,0.65f,Wind) : FMath::Lerp(.65f,0.f,Recovery);
        const float Direction = AttackStyle == 1 ? -1.f : 1.f;
        LegR=FRotator(-14,0,0); LegL=FRotator(14,0,0);
        Torso=FRotator(0,Stroke*25.f*Direction,0);
        if (AttackStyle == 5) { ArmL=FRotator(65.f*FMath::Sin(Wind*PI*.5f)*(1.f-Recovery),0,0); Torso.Pitch=12.f; }
        else if (AttackStyle == 4) { ArmR=FRotator(75.f*FMath::Sin(Wind*PI*.5f)*(1.f-Recovery),0,0); Torso.Pitch=12.f; }
        else if (AttackStyle == 6) { ArmR=FRotator(FMath::Lerp(-100.f,65.f,Wind)*(1.f-Recovery),0,0); Weapon.Pitch=-35.f; }
        else { ArmR=FRotator(55,Stroke*75.f*Direction,0); Weapon.Yaw=Stroke*55.f*Direction; }
    }
    else if (bGuarding) { ArmL=FRotator(70,0,0); ArmR=FRotator(20,0,0); Torso.Pitch=8.f; }
    else if (GetCharacterMovement()->IsFalling()) { LegR=FRotator(-35,0,0); LegL=FRotator(25,0,0); ArmR=ArmL=FRotator(-25,0,0); }
    if (Health > 0.f && Now < HurtUntil) Torso.Pitch-=18.f*(HurtUntil-Now)/.16f;
    const float Blend = bAttacking ? 35.f : 14.f;
    auto Pose = [DeltaSeconds,Blend](USceneComponent* Part, FRotator Target)
    { Part->SetRelativeRotation(FMath::RInterpTo(Part->GetRelativeRotation(),Target,DeltaSeconds,Blend)); };
    Pose(VisualRoot,Torso); Pose(RightArm,ArmR); Pose(LeftArm,ArmL); Pose(RightLeg,LegR); Pose(LeftLeg,LegL); Pose(WeaponPivot,Weapon);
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
    return !bInFog && GetWorld() ? FMath::Max(0.f,FogDebuffExpires-CombatClock()) : 0.f;
}

void AShadowHero::UpdateFogDebuff()
{
    if (!GetWorld() || !HasAuthority()) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowArena* Arena=Mode ? Mode->GetActiveArena() : nullptr;
    if (!IsValid(Arena)) { ClearFogDebuff(); return; }

    const float Now=GetWorld()->GetTimeSeconds();
    const bool bOutside=Arena->IsOutsideSafeZone(GetActorLocation());
    if (bOutside)
    {
        bInFog=true;
        FogDamageMultiplier=Arena->GetOutgoingDamageMultiplier(GetActorLocation());
        FogDebuffExpires=0.f;
        return;
    }
    if (bInFog)
    {
        bInFog=false;
        // Preserve the penalty at exit, independently of the match clock.
        FogDamageMultiplier=AShadowArena::OutsideDamageAtTime(Arena->GetMatchSeconds());
        FogDebuffExpires=Now+FMath::Max(0.f,FogDebuffDuration);
    }
    if (Now>=FogDebuffExpires)
    {
        FogDamageMultiplier=1.f;
        FogDebuffExpires=0.f;
    }
}

bool AShadowHero::CanReceiveLoot(const AShadowLoot* Item) const
{
    if (!IsValid(Item) || Health<=0.f) return false;
    switch (Item->Kind)
    {
        case EShadowLootKind::Weapon: return Item->Tier>WeaponTier;
        case EShadowLootKind::Armor: return Item->Tier>ArmorTier;
        case EShadowLootKind::Potion: return PotionCount<MaxPotions;
        default: return false;
    }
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
    switch (Item->Kind)
    {
        case EShadowLootKind::Weapon: WeaponTier=Item->Tier; break;
        case EShadowLootKind::Armor: ArmorTier=Item->Tier; break;
        case EShadowLootKind::Potion: ++PotionCount; break;
        default: return;
    }
    Item->Destroy();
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
    StunnedUntil=Now+FMath::Min(1.5f,Stun);
    NextControlAt=StunnedUntil+1.5f;
    bAttacking=bHitPending=bComboQueued=bSprinting=false;
    StopGuard();
    GetCharacterMovement()->StopMovementImmediately();
}

void AShadowHero::ResetProgression()
{
    HeroLevel=1;
    Experience=SkillPoints=0;
    SkillRanks[0]=SkillRanks[1]=SkillRanks[2]=1;
    SkillRanks[3]=0;
    MaxHealth=ClassData().Health;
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
        MaxHealth=ClassData().Health*ShadowProgression::HealthMultiplier(HeroLevel);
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

void AShadowHero::StopForMatchEnd()
{
    bAttacking=bHitPending=bComboQueued=bSprinting=bGuarding=false;
    bBotMove=false;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
}

void AShadowHero::DropEquipment()
{
    const FVector Center=GetActorLocation()-FVector(0,0,50);
    auto Drop=[this,Center](EShadowLootKind Kind,int32 Tier,float Offset)
    {
        if (Tier<=0) return;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (AShadowLoot* Item=GetWorld()->SpawnActor<AShadowLoot>(AShadowLoot::StaticClass(),Center+FVector(0,Offset,0),FRotator::ZeroRotator,Params))
            Item->InitializeLoot(Kind,Tier);
    };
    Drop(EShadowLootKind::Weapon,WeaponTier,-40.f);
    Drop(EShadowLootKind::Armor,ArmorTier,40.f);
    for (int32 I=0;I<PotionCount;++I) Drop(EShadowLootKind::Potion,1,100.f+I*35.f);
    WeaponTier=ArmorTier=PotionCount=0;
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
    Shield->SetVisibility(Appearance==EShadowHeroClass::Knight);
    Sword->SetVisibility(Appearance!=EShadowHeroClass::Fighter);
    FVector WeaponScale(.95,.10,.08);
    if (Appearance==EShadowHeroClass::Assassin) WeaponScale=FVector(.50,.08,.06);
    if (Appearance==EShadowHeroClass::Mage) WeaponScale=FVector(1.5,.10,.10);
    if (Appearance==EShadowHeroClass::Archer) WeaponScale=FVector(.1,.12,1.25);
    Sword->SetRelativeScale3D(WeaponScale);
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
        ServerCombatAction(Action,Controller->GetControlRotation());
    return true;
}

void AShadowHero::ServerCombatAction_Implementation(uint8 Action,FRotator Aim)
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || !Mode->IsNetworkLobby() || !Mode->IsMatchInputAllowed() ||
        !bClassSelected || Health<=0.f || !Controller || Action>16 || Aim.ContainsNaN()) return;
    const float Now=GetWorld()->GetTimeSeconds();
    // Releases are not throttled, avoiding stuck guard/sprint.
    if (Action==6) { StopGuard(); return; }
    if (Action==8) { StopSprint(); return; }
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
        case 10: Dodge(); break;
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
    DOREPLIFETIME(AShadowHero,Stamina);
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
    DOREPLIFETIME(AShadowHero,bSprinting);
    DOREPLIFETIME(AShadowHero,bGuarding);
    DOREPLIFETIME(AShadowHero,bAttacking);
    DOREPLIFETIME(AShadowHero,ComboStep);
    DOREPLIFETIME(AShadowHero,AttackStart);
    DOREPLIFETIME(AShadowHero,HitAt);
    DOREPLIFETIME(AShadowHero,AttackEnds);
    DOREPLIFETIME(AShadowHero,DodgeEnds);
    DOREPLIFETIME(AShadowHero,NextSkill);
}
