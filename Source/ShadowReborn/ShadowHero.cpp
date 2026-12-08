#include "ShadowHero.h"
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
    CameraBoom->TargetArmLength = 340.f;
    CameraBoom->SocketOffset = FVector(0.f, 55.f, 65.f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 85.f;

    // Geometria provisoria da propria engine: nenhum asset do jogo original.
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeBody"));
    Body->SetupAttachment(GetRootComponent());
    Body->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
    Body->SetRelativeScale3D(FVector(0.48f, 0.34f, 1.1f));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Body->SetStaticMesh(Cube.Object);

    Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeHead"));
    Head->SetupAttachment(GetRootComponent());
    Head->SetRelativeLocation(FVector(0.f, 0.f, 58.f));
    Head->SetRelativeScale3D(FVector(0.35f));
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Head->SetStaticMesh(Sphere.Object);

    WeaponPivot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponPivot"));
    WeaponPivot->SetupAttachment(GetRootComponent());
    WeaponPivot->SetRelativeLocation(FVector(12.f, 48.f, 5.f));
    Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
    Sword->SetupAttachment(WeaponPivot);
    Sword->SetRelativeLocation(FVector(53.f,0.f,0.f));
    Sword->SetRelativeScale3D(FVector(1.05f,0.09f,0.05f));
    Sword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (Cube.Succeeded()) Sword->SetStaticMesh(Cube.Object);
    Shield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shield"));
    Shield->SetupAttachment(GetRootComponent());
    Shield->SetRelativeLocation(FVector(24.f,-42.f,0.f));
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
}

void AShadowHero::MoveForward(float Value)
{
    if (CanMove() && Controller && !FMath::IsNearlyZero(Value))
    {
        const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
    }
}

void AShadowHero::MoveRight(float Value)
{
    if (CanMove() && Controller && !FMath::IsNearlyZero(Value))
    {
        const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
    }
}

bool AShadowHero::CanMove() const
{
    return Health > 0.f && !bAttacking && GetWorld()->GetTimeSeconds() >= DodgeEnds;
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

void AShadowHero::TryCombatJump() { if (CanAct()) Jump(); }
void AShadowHero::StartSprint() { if (Health > 0.f) bSprinting = true; RefreshSpeed(); }
void AShadowHero::StopSprint() { bSprinting = false; RefreshSpeed(); }

void AShadowHero::RefreshSpeed()
{
    GetCharacterMovement()->MaxWalkSpeed = bGuarding ? WalkSpeed*0.48f :
        (bSprinting && Stamina > 0.f ? SprintSpeed : WalkSpeed);
}

void AShadowHero::FaceCamera()
{
    if (Controller) SetActorRotation(FRotator(0.f,Controller->GetControlRotation().Yaw,0.f));
}

void AShadowHero::StartGuard()
{
    if (!CanAct() || Stamina < 5.f) return;
    bGuarding = true;
    FaceCamera();
    RefreshSpeed();
}

void AShadowHero::StopGuard() { bGuarding = false; RefreshSpeed(); }

void AShadowHero::Dodge()
{
    if (!CanAct() || !SpendStamina(24.f)) return;
    FVector Direction = GetLastMovementInputVector().GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = GetActorForwardVector();
    SetActorRotation(FRotator(0.f,Direction.Rotation().Yaw,0.f));
    DodgeEnds = GetWorld()->GetTimeSeconds() + 0.28f;
    GetCharacterMovement()->StopMovementImmediately();
    LaunchCharacter(Direction * 1050.f, true, false);
}

void AShadowHero::BasicAttack()
{
    const float Now = GetWorld()->GetTimeSeconds();
    if (bAttacking)
    {
        if (Health > 0.f && ComboStep > 0 && ComboStep < 3 && Now >= AttackStart + (AttackEnds-AttackStart)*0.4f)
            bComboQueued = true;
        return;
    }
    if (!CanAct() || !SpendStamina(8.f)) return;
    ComboStep = Now <= ComboExpires && ComboStep < 3 ? ComboStep + 1 : 1;
    const float Damage[] = {24.f,30.f,42.f};
    const float Durations[] = {0.42f,0.48f,0.64f};
    BeginAttack(Damage[ComboStep-1],155.f,62.f,0.16f,Durations[ComboStep-1]);
    ComboExpires = AttackEnds + 0.50f;
}

void AShadowHero::SkillQ() { UseSkill(0); }
void AShadowHero::SkillE() { UseSkill(1); }
void AShadowHero::SkillF() { UseSkill(2); }
void AShadowHero::SkillR() { UseSkill(3); }

float AShadowHero::GetSkillCooldown(int32 Index) const
{
    return Index >= 0 && Index < 4 && GetWorld() ?
        FMath::Max(0.f,NextSkill[Index]-GetWorld()->GetTimeSeconds()) : 0.f;
}

void AShadowHero::UseSkill(int32 Index)
{
    static const float Costs[] = {16.f,20.f,14.f,30.f};
    static const float Cooldowns[] = {4.f,6.f,5.f,12.f};
    static const float Damage[] = {44.f,55.f,36.f,80.f};
    static const float Reach[] = {170.f,245.f,115.f,190.f};
    static const float Radius[] = {100.f,45.f,65.f,125.f};
    static const float Windups[] = {0.22f,0.25f,0.16f,0.42f};
    static const float Durations[] = {0.65f,0.72f,0.50f,1.05f};
    if (Index < 0 || Index >= 4 || !CanAct() || GetSkillCooldown(Index) > 0.f || !SpendStamina(Costs[Index])) return;
    NextSkill[Index] = GetWorld()->GetTimeSeconds() + Cooldowns[Index];
    ComboStep = 0;
    bComboQueued = false;
    BeginAttack(Damage[Index],Reach[Index],Radius[Index],Windups[Index],Durations[Index]);
}

void AShadowHero::BeginAttack(float Damage,float Reach,float Radius,float Windup,float Duration)
{
    FaceCamera();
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
    const FVector End = Start + GetActorForwardVector()*PendingReach;
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    TArray<FHitResult> Hits;
    GetWorld()->SweepMultiByObjectType(Hits,Start,End,FQuat::Identity,Objects,
        FCollisionShape::MakeSphere(PendingRadius),Params);
    TSet<AActor*> Damaged;
    for (const FHitResult& Hit : Hits)
    {
        AActor* Target = Hit.GetActor();
        if (!IsValid(Target) || Target == this || Damaged.Contains(Target)) continue;
        const FVector Offset = (Target->GetActorLocation()-Start).GetSafeNormal2D();
        if (FVector::DotProduct(GetActorForwardVector(),Offset) < 0.15f) continue;
        FHitResult Wall;
        FCollisionQueryParams Sight;
        Sight.AddIgnoredActor(this);
        Sight.AddIgnoredActor(Target);
        if (GetWorld()->LineTraceSingleByChannel(Wall,Start,Target->GetActorLocation(),ECC_Visibility,Sight)) continue;
        Damaged.Add(Target);
        UGameplayStatics::ApplyDamage(Target,PendingDamage,GetController(),this,UDamageType::StaticClass());
    }
    DrawDebugLine(GetWorld(),Start,End,FColor::Yellow,false,0.15f,0,3.f);
}

void AShadowHero::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Now = GetWorld()->GetTimeSeconds();
    if (Health <= 0.f) return;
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
        Stamina = FMath::Min(100.f,Stamina+20.f*DeltaSeconds);
    }
    if (bAttacking)
    {
        const float Alpha = FMath::Clamp((Now-AttackStart)/FMath::Max(0.01f,AttackEnds-AttackStart),0.f,1.f);
        WeaponPivot->SetRelativeRotation(FRotator(0.f,FMath::Lerp(-85.f,85.f,Alpha),0.f));
        if (bHitPending && Now >= HitAt) { bHitPending=false; ResolveHit(); }
        if (Now >= AttackEnds)
        {
            bAttacking=false;
            WeaponPivot->SetRelativeRotation(FRotator::ZeroRotator);
            if (bComboQueued) { bComboQueued=false; BasicAttack(); }
        }
    }
    if (!bAttacking && Now > ComboExpires) ComboStep=0;
}

float AShadowHero::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator,AActor* DamageCauser)
{
    if (Health <= 0.f || DamageAmount <= 0.f || GetWorld()->GetTimeSeconds() < DodgeEnds) return 0.f;
    float Actual = DamageAmount;
    if (bGuarding && IsValid(DamageCauser))
    {
        const FVector Direction=(DamageCauser->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
        if (FVector::DotProduct(GetActorForwardVector(),Direction) >= 0.35f)
        {
            if (SpendStamina(DamageAmount*0.5f)) Actual *= 0.20f;
            else StopGuard();
        }
    }
    Actual = FMath::Min(Health,Actual);
    Health -= Actual;
    if (Health <= 0.f)
    {
        bAttacking=bHitPending=bComboQueued=bSprinting=bGuarding=false;
        WeaponPivot->SetRelativeRotation(FRotator::ZeroRotator);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
    }
    Super::TakeDamage(Actual,DamageEvent,EventInstigator,DamageCauser);
    return Actual;
}

void AShadowHero::ResetTraining()
{
    if (Health > 0.f) return;
    Health=Stamina=100.f;
    ComboStep=0;
    ComboExpires=AttackStart=HitAt=AttackEnds=DodgeEnds=RegenAt=0.f;
    for (float& Time : NextSkill) Time=0.f;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    RefreshSpeed();
}
