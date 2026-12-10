#include "ShadowHero.h"
#include "DrawDebugHelpers.h"
#include "ShadowKnightRules.h"
#include "ShadowTrainingTarget.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

using namespace ShadowKnightRules;

namespace
{
    bool IsLiveOpponent(const AActor* Actor)
    {
        if (const AShadowHero* Hero=Cast<AShadowHero>(Actor))
            return Hero->bClassSelected && Hero->Health>0.f;
        if (const AShadowTrainingTarget* Monster=Cast<AShadowTrainingTarget>(Actor))
            return Monster->Health>0.f;
        return false;
    }
}

int32 AShadowHero::GetKnightQStep() const
{
    return KnightQDeadline>CombatClock()?KnightQStep:0;
}

float AShadowHero::GetKnightShield() const
{
    return KnightDashShield+(KnightShoutShieldUntil>CombatClock()?KnightShoutShield:0.f);
}

bool AShadowHero::IsKnightLungeReady() const
{
    return KnightLungeUntil>CombatClock();
}

void AShadowHero::UseKnightSkill(int32 Index,float Now)
{
    const FShadowSkill& Skill=ClassData().Skills[Index];
    float Damage=Skill.Damage;
    if (Index==0)
    {
        const bool bContinue=KnightQDeadline>Now;
        KnightQStep=bContinue?KnightQStep+1:1;
        Damage*=QMultiplier(KnightQStep);
        KnightQReadyAt=Now+QGap;
        KnightQDeadline=KnightQStep<3?KnightQReadyAt+QWindow:0.f;
        NextSkill[0]=KnightQStep==3?Now+Skill.Duration+QCooldown:0.f;
    }
    else
    {
        NextSkill[Index]=Now+Skill.Cooldown;
    }

    if (Index==1) KnightDashShield=DashShield;
    if (Index==3)
    {
        TickKnight(Now);
        Damage+=KnightCharge/MaxCharge*MaxChargeBonusDamage;
        KnightCharge=0.f;
    }
    ComboStep=0;
    bComboQueued=false;
    AttackStyle=Index+3;
    PendingStun=Skill.Stun;
    PendingSlow=0.f;
    bSingleTarget=Skill.bSingleTarget;
    const float Windup=Index==0?Skill.Windup+.045f*(KnightQStep-1):Skill.Windup;
    BeginAttack(Damage*ShadowProgression::SkillDamageMultiplier(SkillRanks[Index]),
        Skill.Reach,Skill.Radius,Windup,Skill.Duration);
    ForceNetUpdate();
}

void AShadowHero::TickKnight(float Now)
{
    if (KnightQDeadline>0.f && Now>=KnightQDeadline)
    {
        NextSkill[0]=KnightQDeadline+QCooldown;
        KnightQDeadline=0.f;
    }
    KnightCharge=DecayCharge(KnightCharge,Now,KnightChargeUpdatedAt,KnightLastCombat);
    KnightChargeUpdatedAt=Now;
    if (KnightShoutShieldUntil<=Now) KnightShoutShield=0.f;
}

void AShadowHero::ResetKnight()
{
    KnightQReadyAt=KnightQDeadline=KnightSlowedUntil=KnightDashShield=0.f;
    KnightShoutShield=KnightShoutShieldUntil=KnightLungeUntil=KnightCharge=0.f;
    KnightLungeNext=KnightLastCombat=KnightChargeUpdatedAt=KnightWeakenedUntil=0.f;
    KnightTauntedUntil=KnightBasicLunge=0.f;
    KnightQStep=0;
    KnightShoutImpactAt=-1.f;
    KnightLungeTarget.Reset();
    KnightTauntSource.Reset();
}

void AShadowHero::TrackKnightCombat(float Now,float HealthDamage,float Absorbed)
{
    TickKnight(Now);
    KnightLastCombat=Now;
    KnightCharge=FMath::Min(MaxCharge,KnightCharge+ChargeGain(HealthDamage,Absorbed));
}

float AShadowHero::TakeKnightDamage(float Damage,AActor* Source,float Now)
{
    const bool bOpponent=Source!=this && IsLiveOpponent(Source);
    if (bOpponent && GetCharacterMovement()->IsMovingOnGround())
    {
        const FVector Toward=(Source->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
        if (FVector::DotProduct(GetActorForwardVector(),Toward)>=.5 &&
            FVector::DotProduct(GetVelocity(),Toward)>50.0)
        {
            Damage*=AdvanceReduction;
            if (KnightLungeNext<=Now && KnightLungeUntil<=Now)
            {
                KnightLungeTarget=Source;
                KnightLungeUntil=Now+LungeReadyTime;
                KnightLungeNext=Now+LungeCooldown;
            }
        }
    }
    const float DashAbsorbed=FMath::Min(KnightDashShield,Damage);
    KnightDashShield-=DashAbsorbed;
    Damage-=DashAbsorbed;
    float ShoutAbsorbed=0.f;
    if (Now<KnightShoutShieldUntil)
    {
        ShoutAbsorbed=FMath::Min(KnightShoutShield,Damage);
        KnightShoutShield-=ShoutAbsorbed;
        Damage-=ShoutAbsorbed;
    }
    Damage=FMath::Min(Damage,Health);
    if (bOpponent) TrackKnightCombat(Now,Damage,DashAbsorbed+ShoutAbsorbed);
    return Damage;
}

void AShadowHero::PrepareKnightLunge()
{
    KnightBasicLunge=0.f;
    if (KnightLungeUntil<=CombatClock()) return;
    const AActor* Target=KnightLungeTarget.Get();
    KnightLungeUntil=0.f;
    KnightLungeTarget.Reset();
    if (!IsLiveOpponent(Target)) return;

    const FVector Offset=Target->GetActorLocation()-GetActorLocation();
    const double Distance=Offset.Size2D();
    const FVector Direction=Offset.GetSafeNormal2D();
    if (Distance<=ClassData().BasicReach || Distance>ClassData().BasicReach+LungeDistance ||
        FMath::Abs(Offset.Z)>100.f || FVector::DotProduct(AttackDirection,Direction)<.5 ||
        !BotHasSight(Target)) return;
    AttackDirection=Direction;
    SetActorRotation(FRotator(0.f,Direction.Rotation().Yaw,0.f));
    KnightBasicLunge=LungeDistance;
}

void AShadowHero::ApplyKnightSlow(float Now)
{
    if (HasAuthority() && Health>0.f) KnightSlowedUntil=FMath::Max(KnightSlowedUntil,Now+QSlowTime);
}

void AShadowHero::ApplyKnightShout(AShadowHero* Source,float Now)
{
    if (!HasAuthority() || Health<=0.f || !bClassSelected) return;
    KnightWeakenedUntil=FMath::Max(KnightWeakenedUntil,Now+ShoutDuration);
    if (bIsBot)
    {
        KnightTauntSource=Source;
        KnightTauntedUntil=Now+TauntDuration;
        BotThinkAt=Now;
    }
}

void AShadowHero::ResolveKnightShout(float Now)
{
    KnightShoutShield=ShoutShield;
    KnightShoutShieldUntil=Now+ShoutDuration;
    KnightShoutImpactAt=Now;
    const FVector Origin=GetActorLocation();
    FCollisionObjectQueryParams ObjectTypes(ECC_Pawn);
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    TArray<FOverlapResult> Hits;
    GetWorld()->OverlapMultiByObjectType(Hits,Origin,FQuat::Identity,ObjectTypes,
        FCollisionShape::MakeSphere(ClassData().Skills[2].Reach),Query);
    TSet<AActor*> Affected;
    for (const FOverlapResult& Hit : Hits)
    {
        AActor* Opponent=Hit.GetActor();
        if (!IsLiveOpponent(Opponent) || Opponent==this || Affected.Contains(Opponent) ||
            !BotHasSight(Opponent)) continue;
        Affected.Add(Opponent);
        if (AShadowHero* Hero=Cast<AShadowHero>(Opponent)) Hero->ApplyKnightShout(this,Now);
        else if (AShadowTrainingTarget* Monster=Cast<AShadowTrainingTarget>(Opponent)) Monster->ApplyKnightShout(this,Now);
    }
    ForceNetUpdate();
}


void AShadowHero::DrawKnightTelegraph()
{
    if (!IsKnight() || !bClassSelected || Health<=0.f || GetNetMode()==NM_DedicatedServer) return;
    const float Now=CombatClock();
    const FVector Center=GetActorLocation()-FVector(0,0,88.f);
    if (KnightShoutImpactAt>=0.f && Now>=KnightShoutImpactAt && Now<KnightShoutImpactAt+.24f)
    {
        const float Radius=ClassData().Skills[2].Reach*
            FMath::Clamp((Now-KnightShoutImpactAt)/.24f,.1f,1.f);
        DrawDebugCircle(GetWorld(),Center,Radius,28,FColor::Cyan,false,0.f,0,2.f,
            FVector::ForwardVector,FVector::RightVector,false);
    }
    if (bAttacking && AttackStyle==6 && Now<HitAt)
    {
        const FVector Forward=GetActorForwardVector();
        const float Edge=FMath::RadiansToDegrees(FMath::Acos(RDot));
        const float Radius=ClassData().Skills[3].Reach;
        FVector Previous=Center+Forward.RotateAngleAxis(-Edge,FVector::UpVector)*Radius;
        DrawDebugLine(GetWorld(),Center,Previous,FColor::Orange,false,0.f,0,2.f);
        for (int32 Segment=1;Segment<=16;++Segment)
        {
            const float Angle=FMath::Lerp(-Edge,Edge,Segment/16.f);
            const FVector Point=Center+Forward.RotateAngleAxis(Angle,FVector::UpVector)*Radius;
            DrawDebugLine(GetWorld(),Previous,Point,FColor::Orange,false,0.f,0,2.f);
            Previous=Point;
        }
        DrawDebugLine(GetWorld(),Previous,Center,FColor::Orange,false,0.f,0,2.f);
    }
}
