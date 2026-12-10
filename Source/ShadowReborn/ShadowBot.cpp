#include "ShadowHero.h"
#include "ShadowHitRules.h"
#include "ShadowBotRules.h"
#include "ShadowArena.h"
#include "ShadowGameMode.h"
#include "ShadowLoot.h"
#include "ShadowLegendaryChest.h"
#include "ShadowTrainingTarget.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void AShadowHero::InitializeBot(EShadowHeroClass NewClass,int32 Number)
{
    if (!HasAuthority() || bClassSelected) return;
    bIsBot=true;
    BotNumber=Number;
    SetNetUpdateFrequency(20.f);
    SetMinNetUpdateFrequency(5.f);
    SetNetCullDistanceSquared(FMath::Square(15000.f));
    BotThinkAt=GetWorld()->GetTimeSeconds()+FMath::FRandRange(.15f,.75f);
    BotSteerSign=FMath::RandBool()?1.f:-1.f;
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    SelectClass(NewClass);
}

bool AShadowHero::BotHasSight(const AActor* Target) const
{
    if (!IsValid(Target)) return false;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    Query.AddIgnoredActor(Target);
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Query);
}

void AShadowHero::BotMoveTowards(const FVector& Goal)
{
    if (!CanMove()) { BotNextSteerAt=0.f; BotSteerDirection=FVector::ZeroVector; return; }
    const FVector Here=GetActorLocation();
    const FVector Direction=(Goal-Here).GetSafeNormal2D();
    if (ShadowBotRules::HasArrived(Here,Goal) || Direction.IsNearlyZero())
    {
        BotNextSteerAt=0.f;
        BotSteerDirection=FVector::ZeroVector;
        return;
    }
    const float Now=GetWorld()->GetTimeSeconds();
    if (ShadowBotRules::NeedsSteering(Now,BotNextSteerAt,Goal,BotSteerGoal))
    {
        BotNextSteerAt=Now+FMath::FRandRange(ShadowBotRules::MinSteerInterval,ShadowBotRules::MaxSteerInterval);
        BotSteerGoal=Goal;
        BotSteerDirection=FVector::ZeroVector;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(this);
        const float Angles[]={0.f,45.f*BotSteerSign,-45.f*BotSteerSign,90.f*BotSteerSign,-90.f*BotSteerSign,135.f*BotSteerSign};
        for (float Angle : Angles)
        {
            const FVector Step=Direction.RotateAngleAxis(Angle,FVector::UpVector);
            const FVector Ahead=Here+Step*160.f;
            FHitResult Floor;
            if (!GetWorld()->LineTraceSingleByChannel(Floor,Ahead+FVector(0,0,20),Ahead-FVector(0,0,150),ECC_Visibility,Query)) continue;
            if (Floor.ImpactNormal.Z<.65f || FMath::Abs(Floor.ImpactPoint.Z+96.f-Here.Z)>45.f) continue;
            FHitResult Block;
            if (GetWorld()->SweepSingleByProfile(Block,Here,Ahead,FQuat::Identity,TEXT("Pawn"),
                FCollisionShape::MakeCapsule(40.f,90.f),Query)) continue;
            BotSteerDirection=Step;
            break;
        }
        if (BotSteerDirection.IsNearlyZero())
        {
            BotSteerSign=-BotSteerSign;
            BotWanderUntil=0.f;
        }
    }
    // Movement and capsule collision still run normally every frame.
    if (!BotSteerDirection.IsNearlyZero()) AddMovementInput(BotSteerDirection,1.f,true);
}

void AShadowHero::TickBot(float DeltaSeconds,float Now)
{
    if (!HasAuthority()) return;
    if (!CanMove())
    {
        BotNextSteerAt=0.f;
        BotSteerDirection=FVector::ZeroVector;
        return;
    }
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowArena* Arena=Mode?Mode->GetActiveArena():nullptr;
    if (!IsValid(Arena)) return;
    if (Now<BotThinkAt)
    {
        if (bBotMove) BotMoveTowards(BotMoveGoal);
        return;
    }
    BotThinkAt=Now+FMath::FRandRange(.20f,.38f);
    bBotMove=false;
    BotNextSteerAt=0.f;
    bSprinting=false;
    const FVector Here=GetActorLocation();
    const FVector Center=Arena->GetActorLocation();
    const auto& Data=ClassData();

    for (int32 Index : {3,0,1,2})
        if (CanUpgradeSkill(Index)) { UpgradeSkill(Index); break; }

    if (Health<MaxHealth*.60f && PotionCount>0 && GetPotionCooldown()<=0.f && CanAct())
        DrinkPotion();

    // A shrinking zone has priority over farming. No extra fog immunity.
    if (Arena->IsOutsideSafeZone(Here))
    {
        BotMoveGoal=Center;
        bBotMove=true;
        bSprinting=true;
        RefreshSpeed();
        BotMoveTowards(BotMoveGoal);
        return;
    }

    AActor* Target=nullptr;
    float Best=FMath::Square(2400.f);
    if (AShadowHero* Provoker=KnightTauntSource.Get(); Now<KnightTauntedUntil && Provoker &&
        Provoker->bClassSelected && Provoker->Health>0.f &&
        FVector::DistSquared2D(Here,Provoker->GetActorLocation())<Best && BotHasSight(Provoker))
    {
        Target=Provoker;
        Best=FVector::DistSquared2D(Here,Provoker->GetActorLocation());
    }
    else
    {
        for (TActorIterator<AShadowHero> It(GetWorld());It;++It)
        {
            AShadowHero* Other=*It;
            if (Other==this || !Other->bClassSelected || Other->Health<=0.f) continue;
            const float D=FVector::DistSquared2D(Here,Other->GetActorLocation());
            if (D<Best && BotHasSight(Other)) { Best=D; Target=Other; }
        }
    }
    if (Target && Best<FMath::Square(450.f))
    {
        const AShadowHero* Other=Cast<AShadowHero>(Target);
        if (Other && Other->bAttacking && Other->bHitPending && FMath::FRand()<.20f && CanAct())
        {
            Dodge();
            return;
        }
    }

    if (!Target || Best>FMath::Square(450.f))
    {
        if (FindNearbyLoot()) { CollectLoot(); return; }
        AShadowLegendaryChest* Chest=nullptr;
        float ChestDistance=FMath::Square(1500.f);
        for (TActorIterator<AShadowLegendaryChest> It(GetWorld());It;++It)
        {
            const float D=FVector::DistSquared2D(Here,It->GetActorLocation());
            if (D<ChestDistance && Mode->IsRegisteredChest(*It) && !It->IsOpened() && BotHasSight(*It)
                && !Arena->IsOutsideSafeZone(It->GetActorLocation()))
            { Chest=*It; ChestDistance=D; }
        }
        if (IsValid(Chest))
        {
            if (Chest->CanInteract(this)) { CollectLoot(); return; }
            BotMoveGoal=Chest->GetActorLocation();
            bBotMove=true;
            BotMoveTowards(BotMoveGoal);
            return;
        }
        AShadowLoot* Loot=nullptr;
        float LootDist=FMath::Square(1000.f);
        for (TActorIterator<AShadowLoot> It(GetWorld());It;++It)
        {
            const float D=FVector::DistSquared2D(Here,It->GetActorLocation());
            if (D<LootDist && CanReceiveLoot(*It) && BotHasSight(*It) && !Arena->IsOutsideSafeZone(It->GetActorLocation()))
            { Loot=*It; LootDist=D; }
        }
        if (Loot)
        {
            BotMoveGoal=Loot->GetActorLocation();
            bBotMove=true;
            BotMoveTowards(BotMoveGoal);
            return;
        }
    }

    if (!Target && Arena->GetMatchSeconds()<AShadowArena::ClosingSeconds-AShadowArena::StageSeconds)
    {
        Best=FMath::Square(2400.f);
        for (TActorIterator<AShadowTrainingTarget> It(GetWorld());It;++It)
        {
            const float D=FVector::DistSquared2D(Here,It->GetActorLocation());
            if (It->Health<=0.f || (It->Rank==EShadowMonsterRank::Boss && HeroLevel<4)) continue;
            if (D<Best && BotHasSight(*It) && !Arena->IsOutsideSafeZone(It->GetActorLocation()))
            { Best=D; Target=*It; }
        }
    }
    if (IsValid(Target))
    {
        const FVector To=Target->GetActorLocation()-Here;
        const float Distance=To.Size2D();
        SetActorRotation(FRotator(0,To.Rotation().Yaw,0));
        const AShadowHero* Enemy=Cast<AShadowHero>(Target);
        if (ShadowBotRules::ShouldRetreat(Data.bRanged,Enemy && Enemy->bAttacking && Enemy->bHitPending,Distance))
        {
            const FVector Retreat=Here-To.GetSafeNormal2D()*350.f;
            if (!Arena->IsOutsideSafeZone(Retreat))
            {
                BotMoveGoal=Retreat;
                bBotMove=true;
                BotMoveTowards(BotMoveGoal);
                return;
            }
        }
        if (CanAct())
        {
            for (int32 I : {3,2,1,0})
            {
                const FShadowSkill& Skill=Data.Skills[I];
                const float Reach=Skill.Reach+(ShadowHitRules::IsRadial(HeroClass,static_cast<uint8>(I+3))?0.f:30.f);
                if (GetSkillRank(I)>0 && GetSkillCooldown(I)<=0.f && Distance<=Reach)
                { UseSkill(I); return; }
            }
            if (Distance<=Data.BasicReach+30.f) { BasicAttack(); return; }
        }
        if (Data.bRanged && Distance<400.f)
        {
            const FVector Retreat=Here-To.GetSafeNormal2D()*350.f;
            if (!Arena->IsOutsideSafeZone(Retreat)) { BotMoveGoal=Retreat; bBotMove=true; }
        }
        else if (Distance>Data.BasicReach*.75f)
        {
            BotMoveGoal=Target->GetActorLocation();
            bBotMove=true;
        }
        if (bBotMove) BotMoveTowards(BotMoveGoal);
        return;
    }

    // Patrol within the current circle, converging as it closes.
    if (Now>=BotWanderUntil || Arena->IsOutsideSafeZone(BotWander) ||
        FVector::DistSquared2D(Here,BotWander)<FMath::Square(160.f))
    {
        const float Radius=FMath::Min(AShadowArena::HalfMapSize*.88f,Arena->GetSafeRadius()*.80f);
        const float Angle=FMath::FRandRange(0.f,2.f*PI);
        BotWander=Center+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Radius*FMath::Sqrt(FMath::FRand());
        BotWanderUntil=Now+FMath::FRandRange(8.f,15.f);
    }
    BotMoveGoal=BotWander;
    bBotMove=true;
    BotMoveTowards(BotMoveGoal);
}
