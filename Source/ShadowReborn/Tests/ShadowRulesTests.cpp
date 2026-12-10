#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "../ShadowArena.h"
#include "../ShadowLoot.h"
#include "../ShadowProgression.h"
#include "../ShadowClassData.h"
#include "../ShadowPlayerController.h"
#include "../ShadowInventoryLayout.h"
#include "../ShadowCombatFeedback.h"
#include "../ShadowHitRules.h"
#include "../ShadowKnightRules.h"
#include "../ShadowBotRules.h"
#include "../ShadowMenuPresentation.h"
#include "../ShadowMatchConfirmation.h"
#include "../ShadowOfflineMenuLayout.h"
#include "../ShadowHeroVisualCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowZoneRulesTest,"ShadowReborn.Rules.Zone",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowZoneRulesTest::RunTest(const FString& Parameters)
{
    constexpr float RadiusTolerance=.01f; // 0.1 mm in Unreal centimeters.
    constexpr float DamageTolerance=.000001f;
    const auto CheckRadius=[this,RadiusTolerance](const TCHAR* Label,float Time,float Expected)
    {
        const float Actual=AShadowArena::RadiusAtTime(Time);
        TestTrue(FString::Printf(TEXT("%s: expected %.6f actual %.6f"),Label,Expected,Actual),
            FMath::IsNearlyEqual(Actual,Expected,RadiusTolerance));
    };
    const auto CheckDamage=[this,DamageTolerance](const TCHAR* Label,float Time,float Expected)
    {
        const float Actual=AShadowArena::OutsideDamageAtTime(Time);
        TestTrue(FString::Printf(TEXT("%s: expected %.9f actual %.9f"),Label,Expected,Actual),
            FMath::IsNearlyEqual(Actual,Expected,DamageTolerance));
    };
    CheckRadius(TEXT("Initial radius"),0.f,200000.f);
    CheckRadius(TEXT("No shrink before five minutes"),299.f,200000.f);
    CheckRadius(TEXT("First stage"),300.f,130000.f);
    CheckRadius(TEXT("Second stage"),600.f,75000.f);
    CheckRadius(TEXT("Third stage"),900.f,30000.f);
    CheckRadius(TEXT("Fourth stage"),1200.f,8000.f);
    CheckRadius(TEXT("Final radius"),1500.f,500.f);
    CheckRadius(TEXT("Radius before start"),-10.f,200000.f);
    CheckRadius(TEXT("Radius after final stage"),1800.f,500.f);
    CheckDamage(TEXT("Initial damage"),0.f,1.f);
    CheckDamage(TEXT("No change before stage"),299.f,1.f);
    CheckDamage(TEXT("First stage damage"),300.f,.84f);
    CheckDamage(TEXT("Final damage"),1500.f,.2f);
    CheckDamage(TEXT("Damage clamps after final stage"),1800.f,.2f);
    TestEqual(TEXT("Countdown resets"),AShadowArena::SecondsToNextStage(300.f),300.f);
    TestEqual(TEXT("Countdown ends"),AShadowArena::SecondsToNextStage(1500.f),0.f);
    const float R=AShadowArena::RadiusAtTime(300.f);
    TestFalse(TEXT("Center is safe"),AShadowArena::IsOutsideRadius(FVector::ZeroVector,R));
    TestFalse(TEXT("Boundary is safe"),AShadowArena::IsOutsideRadius(FVector(R,0,2000),R));
    TestTrue(TEXT("Outside positive X"),AShadowArena::IsOutsideRadius(FVector(R+1,0,0),R));
    TestTrue(TEXT("Outside negative Y"),AShadowArena::IsOutsideRadius(FVector(0,-R-1,0),R));
    TestFalse(TEXT("Height does not affect zone"),AShadowArena::IsOutsideRadius(FVector(0,0,100000),R));
    TestFalse(TEXT("Initial map corner is safe"),AShadowArena::IsOutsideRadius(FVector(AShadowArena::HalfMapSize,AShadowArena::HalfMapSize,0),AShadowArena::StartRadius));
    TestEqual(TEXT("Safe zone full attack even after closure"),AShadowArena::DamageMultiplierAtPosition(FVector::ZeroVector,1500.f),1.f);
    TestEqual(TEXT("Outside final attack multiplier"),AShadowArena::DamageMultiplierAtPosition(FVector(501,0,0),1500.f),.2f);
    TestEqual(TEXT("Reentering restores full attack immediately"),AShadowArena::DamageMultiplierAtPosition(FVector(499,0,0),1500.f),1.f);
    float Previous=1.f;
    for (int32 Second=1;Second<=1500;++Second)
    {
        const float Current=AShadowArena::OutsideDamageAtTime(static_cast<float>(Second));
        if (Current>Previous || Current<.2f || Current>1.f)
        {
            AddError(FString::Printf(TEXT("Damage out of range or increasing at %d seconds: %.9f"),Second,Current));
            break;
        }
        Previous=Current;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowProgressionRulesTest,"ShadowReborn.Rules.Progression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowProgressionRulesTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Maximum level"),ShadowProgression::MaxLevel,20);
    TestEqual(TEXT("First level XP"),ShadowProgression::XPToNext(1),60);
    TestEqual(TEXT("Max level XP requirement"),ShadowProgression::XPToNext(20),0);
    TestEqual(TEXT("Normal enemy XP"),ShadowProgression::KillXP(0),60);
    TestEqual(TEXT("Elite XP"),ShadowProgression::KillXP(1),180);
    TestEqual(TEXT("Boss XP"),ShadowProgression::KillXP(2),400);
    TestEqual(TEXT("Ultimate unlock"),ShadowProgression::RequiredLevel(3,1),4);
    TestEqual(TEXT("Ultimate rank three"),ShadowProgression::RequiredLevel(3,3),10);
    TestTrue(TEXT("Level ten health"),FMath::IsNearlyEqual(ShadowProgression::HealthMultiplier(10),1.45f));
    TestTrue(TEXT("Level twenty health"),FMath::IsNearlyEqual(ShadowProgression::HealthMultiplier(20),1.95f));
    TestTrue(TEXT("Level twenty damage"),FMath::IsNearlyEqual(ShadowProgression::BasicMultiplier(20),1.57f));
    TestEqual(TEXT("Ultimate rank five"),ShadowProgression::RequiredLevel(3,5),20);
    for (int32 I=0;I<5;++I)
    {
        const FShadowClassData& Data=GetShadowClassData(static_cast<EShadowHeroClass>(I));
        TestTrue(TEXT("Class has health"),Data.Health>0.f);
        TestTrue(TEXT("Class has name"),Data.Name!=nullptr && FCString::Strlen(Data.Name)>0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowLootRulesTest,"ShadowReborn.Rules.Loot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowLootRulesTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Lowest normal roll"),AShadowLoot::RollTier(0.f),1);
    TestEqual(TEXT("Highest normal roll"),AShadowLoot::RollTier(.99f),5);
    TestEqual(TEXT("Elite low roll"),AShadowLoot::RollMonsterTier(1,0.f),3);
    TestEqual(TEXT("Boss low roll"),AShadowLoot::RollMonsterTier(2,0.f),4);
    TestEqual(TEXT("Boss high roll"),AShadowLoot::RollMonsterTier(2,.99f),5);
    TestTrue(TEXT("Legendary weapon bonus"),FMath::IsNearlyEqual(AShadowLoot::WeaponBonus(5),.75f));
    TestTrue(TEXT("Legendary armor reduction"),FMath::IsNearlyEqual(AShadowLoot::ArmorReduction(5),.30f));
    TestTrue(TEXT("Combined protection"),FMath::IsNearlyEqual(FShadowEquipment::Protection(100.f,.2f),.6f));
    TestTrue(TEXT("Protection capped"),FMath::IsNearlyEqual(FShadowEquipment::Protection(1000.f,.9f),.65f));
    for (int32 Tier=1;Tier<=5;++Tier)
    {
        TestTrue(TEXT("Weapon upgrade increases damage"),AShadowLoot::WeaponBonus(Tier)>AShadowLoot::WeaponBonus(Tier-1));
        TestTrue(TEXT("Armor upgrade increases protection"),AShadowLoot::ArmorReduction(Tier)>AShadowLoot::ArmorReduction(Tier-1));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowRoomCodeRulesTest,"ShadowReborn.Rules.RoomCode",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowRoomCodeRulesTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Valid disposable room code"),AShadowPlayerController::IsValidRoomCode(TEXT("Arena_42")));
    TestFalse(TEXT("Short code"),AShadowPlayerController::IsValidRoomCode(TEXT("12345")));
    TestFalse(TEXT("Travel option injection rejected"),AShadowPlayerController::IsValidRoomCode(TEXT("Arena42?listen")));
    TestFalse(TEXT("Spaces rejected"),AShadowPlayerController::IsValidRoomCode(TEXT("Arena 42")));
    TestFalse(TEXT("Long code"),AShadowPlayerController::IsValidRoomCode(FString::ChrN(33,TEXT('a'))));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowCombatFreedomTest,"ShadowReborn.Rules.CombatFreedom",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowCombatFreedomTest::RunTest(const FString& Parameters)
{
    TestFalse(TEXT("No protection when not dodging"),ShadowCombatRules::IsDodgeProtected(10.f,0.f,.4f));
    TestFalse(TEXT("Windup vulnerable"),ShadowCombatRules::IsDodgeProtected(1.02f,1.4f,.4f));
    TestTrue(TEXT("Middle of dodge protected"),ShadowCombatRules::IsDodgeProtected(1.20f,1.4f,.4f));
    TestFalse(TEXT("Recovery vulnerable"),ShadowCombatRules::IsDodgeProtected(1.36f,1.4f,.4f));
    TestFalse(TEXT("Finished dodge vulnerable"),ShadowCombatRules::IsDodgeProtected(1.4f,1.4f,.4f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowInventoryLayoutTest,"ShadowReborn.Rules.InventoryLayout",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowInventoryLayoutTest::RunTest(const FString& Parameters)
{
    for (const FVector2D Size : {FVector2D(1280,720),FVector2D(1920,1080)})
    {
        const FShadowInventoryLayout L(static_cast<float>(Size.X),static_cast<float>(Size.Y));
        TestEqual(TEXT("First row"),L.HitRow(L.X+20,L.RowY(0)+5,8),0);
        TestEqual(TEXT("Last row"),L.HitRow(L.X+20,L.RowY(7)+5,8),7);
        TestEqual(TEXT("Empty row"),L.HitRow(L.X+20,L.RowY(7)+5,2),INDEX_NONE);
        for (int32 I=0;I<3;++I)
            TestEqual(TEXT("Button"),L.HitButton(L.ButtonX(I)+2,L.ButtonY()+2),I);
        TestEqual(TEXT("Outside panel"),L.HitRow(0,0,8),INDEX_NONE);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowFeedbackRulesTest,"ShadowReborn.Rules.Feedback",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowFeedbackRulesTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Positive confirmed hit"),ShadowFeedbackRules::IsValidEvent(25.f,FVector::ZeroVector,FVector::ForwardVector,0,0));
    TestTrue(TEXT("Cosmetic miss"),ShadowFeedbackRules::IsValidEvent(0.f,FVector::ZeroVector,FVector::ForwardVector,6,4));
    TestFalse(TEXT("Negative damage rejected"),ShadowFeedbackRules::IsValidEvent(-1.f,FVector::ZeroVector,FVector::ZeroVector,0,0));
    TestFalse(TEXT("Invalid style rejected"),ShadowFeedbackRules::IsValidEvent(10.f,FVector::ZeroVector,FVector::ZeroVector,7,0));
    TestFalse(TEXT("Invalid class rejected"),ShadowFeedbackRules::IsValidEvent(10.f,FVector::ZeroVector,FVector::ZeroVector,0,5));
    TestTrue(TEXT("Bounded event buffer"),ShadowFeedbackRules::MaxEvents==32);
    TestTrue(TEXT("Effect expires before number"),ShadowFeedbackRules::EffectLifetime<ShadowFeedbackRules::Lifetime);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowHitRulesTest,"ShadowReborn.Rules.HitResolution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowHitRulesTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Fighter whirlwind radial"),ShadowHitRules::IsRadial(EShadowHeroClass::Fighter,4));
    TestTrue(TEXT("Fighter earthquake radial"),ShadowHitRules::IsRadial(EShadowHeroClass::Fighter,6));
    TestTrue(TEXT("Knight ultimate radial"),ShadowHitRules::IsRadial(EShadowHeroClass::Knight,6));
    TestFalse(TEXT("Basic directional"),ShadowHitRules::IsRadial(EShadowHeroClass::Fighter,0));
    TestFalse(TEXT("Archer ultimate directional"),ShadowHitRules::IsRadial(EShadowHeroClass::Archer,6));
    TestTrue(TEXT("Behind inside radius"),ShadowHitRules::InRadialRange(FVector(-150,0,0),200,150));
    TestTrue(TEXT("Boundary included"),ShadowHitRules::InRadialRange(FVector(0,200,0),200,150));
    TestFalse(TEXT("Beyond radius"),ShadowHitRules::InRadialRange(FVector(201,0,0),200,150));
    TestFalse(TEXT("Different floor"),ShadowHitRules::InRadialRange(FVector(0,0,151),200,150));
    TestTrue(TEXT("Base damage"),FMath::IsNearlyEqual(ShadowHitRules::Outgoing(100,1,0,1,1,false,0),100.f,.001f));
    TestTrue(TEXT("Level 20 damage"),FMath::IsNearlyEqual(ShadowHitRules::Outgoing(100,20,0,1,1,false,0),157.f,.001f));
    TestTrue(TEXT("Zone and critical"),FMath::IsNearlyEqual(ShadowHitRules::Outgoing(100,1,.2f,.2f,1,true,.5f),48.f,.001f));
    TestTrue(TEXT("Critical cap"),FMath::IsNearlyEqual(ShadowHitRules::CriticalChance(1.f),.60f));
    TestTrue(TEXT("Guard armor passive"),FMath::IsNearlyEqual(ShadowHitRules::Incoming(100,150,.2f,.6f,.85f),6.8f,.001f));
    TestEqual(TEXT("Overkill limited to health"),ShadowHitRules::Incoming(100,10,1,0,1),10.f);
    TestEqual(TEXT("Negative damage rejected"),ShadowHitRules::Incoming(-1,100,1,0,1),0.f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowVisualRulesTest,"ShadowReborn.Rules.VisualTiming",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowVisualRulesTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Before attack"),ShadowVisualRules::AttackPhase(9,10,11,12,.4f),0.f);
    TestTrue(TEXT("Contact follows server hit"),FMath::IsNearlyEqual(ShadowVisualRules::AttackPhase(11,10,11,12,.4f),.4f,.001f));
    TestTrue(TEXT("Recovery phase"),FMath::IsNearlyEqual(ShadowVisualRules::AttackPhase(11.5,10,11,12,.4f),.7f,.001f));
    TestEqual(TEXT("After attack"),ShadowVisualRules::AttackPhase(13,10,11,12,.4f),1.f);
    TestTrue(TEXT("Basic clip"),ShadowVisualRules::AttackClip(0)==EShadowVisualClip::Basic1);
    TestTrue(TEXT("Ultimate clip"),ShadowVisualRules::AttackClip(6)==EShadowVisualClip::SkillR);
    TestTrue(TEXT("Melee dodge"),ShadowVisualRules::ChooseDodge(false,1)==EShadowVisualClip::Dodge);
    TestTrue(TEXT("Ranged left"),ShadowVisualRules::ChooseDodge(true,-1)==EShadowVisualClip::DodgeLeft);
    TestTrue(TEXT("Ranged right"),ShadowVisualRules::ChooseDodge(true,1)==EShadowVisualClip::DodgeRight);
    TestTrue(TEXT("Ranged retreat"),ShadowVisualRules::ChooseDodge(true,0)==EShadowVisualClip::DodgeBack);
    FShadowClassVisual Empty;
    TestFalse(TEXT("Incomplete content falls back"),Empty.IsComplete());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowVisualTransitionTest,"ShadowReborn.Rules.VisualTransitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowVisualTransitionTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Zero duration"),ShadowVisualRules::BlendAlpha(0.f,0.f),1.f);
    TestEqual(TEXT("Before blend"),ShadowVisualRules::BlendAlpha(-1.f,.12f),0.f);
    TestTrue(TEXT("Half blend"),FMath::IsNearlyEqual(ShadowVisualRules::BlendAlpha(.06f,.12f),.5f,.001f));
    TestEqual(TEXT("Complete blend"),ShadowVisualRules::BlendAlpha(.2f,.12f),1.f);
    TestTrue(TEXT("Attack blend ends before impact"),FMath::IsNearlyEqual(ShadowVisualRules::TransitionDuration(.2f,true,false,.1f),.05f,.001f));
    TestTrue(TEXT("Quick dodge transition"),FMath::IsNearlyEqual(ShadowVisualRules::TransitionDuration(.12f,false,true,0.f),.05f,.001f));
    TestTrue(TEXT("Blend capped"),FMath::IsNearlyEqual(ShadowVisualRules::TransitionDuration(1.f,false,false,0.f),.25f,.001f));
    FShadowVisualAttachment Empty;
    TestTrue(TEXT("No required equipment by default"),Empty.Mesh==nullptr && Empty.Socket.IsNone());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowInventoryIdentityTest,"ShadowReborn.Rules.InventoryIdentity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowInventoryIdentityTest::RunTest(const FString& Parameters)
{
    FShadowEquipment A=FShadowEquipment::Roll(EShadowLootKind::Weapon,2);
    FShadowEquipment B=FShadowEquipment::Roll(EShadowLootKind::Armor,3);
    A.InventoryToken=FGuid::NewGuid();
    B.InventoryToken=FGuid::NewGuid();
    const FGuid Original=A.InventoryToken;
    TArray<FShadowEquipment> Items={A,B};
    TestTrue(TEXT("Valid selection"),ShadowInventoryRules::MatchesSelection(Items,0,Original));
    TestFalse(TEXT("Wrong token"),ShadowInventoryRules::MatchesSelection(Items,0,B.InventoryToken));
    TestFalse(TEXT("Invalid token"),ShadowInventoryRules::MatchesSelection(Items,0,FGuid()));
    TestFalse(TEXT("Out of range"),ShadowInventoryRules::MatchesSelection(Items,9,Original));
    Items.RemoveAt(0);
    TestFalse(TEXT("Stale index after drop"),ShadowInventoryRules::MatchesSelection(Items,0,Original));
    A.InventoryToken=FGuid::NewGuid();
    Items.Insert(A,0);
    TestFalse(TEXT("Old request after reacquisition"),ShadowInventoryRules::MatchesSelection(Items,0,Original));
    TestTrue(TEXT("New request after reacquisition"),ShadowInventoryRules::MatchesSelection(Items,0,A.InventoryToken));
    Items[0].Tier=0;
    TestFalse(TEXT("Invalid equipment"),ShadowInventoryRules::MatchesSelection(Items,0,A.InventoryToken));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowDodgeDirectionTest,"ShadowReborn.Rules.DodgeDirection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowDodgeDirectionTest::RunTest(const FString& Parameters)
{
    const FVector Forward=FVector::ForwardVector;
    const FVector Right=FVector::RightVector;
    TestTrue(TEXT("Idle intent valid"),ShadowCombatRules::IsValidDodgeIntent(FVector::ZeroVector));
    TestTrue(TEXT("Side intent valid"),ShadowCombatRules::IsValidDodgeIntent(Right));
    TestFalse(TEXT("Oversized intent rejected"),ShadowCombatRules::IsValidDodgeIntent(FVector(2,0,0)));
    TestFalse(TEXT("Vertical intent rejected"),ShadowCombatRules::IsValidDodgeIntent(FVector(0,0,1)));
    TestTrue(TEXT("Melee idle rolls forward"),ShadowCombatRules::ChooseDodgeDirection(false,Forward,FVector::ZeroVector).Equals(Forward));
    TestTrue(TEXT("Melee can roll backward"),ShadowCombatRules::ChooseDodgeDirection(false,Forward,-Forward).Equals(-Forward));
    TestTrue(TEXT("Ranged idle retreats"),ShadowCombatRules::ChooseDodgeDirection(true,Forward,FVector::ZeroVector).Equals(-Forward));
    TestTrue(TEXT("Ranged forward intent retreats"),ShadowCombatRules::ChooseDodgeDirection(true,Forward,Forward).Equals(-Forward));
    TestTrue(TEXT("Ranged right step"),ShadowCombatRules::ChooseDodgeDirection(true,Forward,Right).Equals(Right));
    TestTrue(TEXT("Ranged left step"),ShadowCombatRules::ChooseDodgeDirection(true,Forward,-Right).Equals(-Right));
    TestTrue(TEXT("Direction follows rotated facing"),ShadowCombatRules::ChooseDodgeDirection(true,Right,-Forward).Equals(-Forward));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowBotSteeringTest,"ShadowReborn.Rules.BotSteering",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowBotSteeringTest::RunTest(const FString& Parameters)
{
    const FVector Origin=FVector::ZeroVector;
    TestTrue(TEXT("Arrival ignores elevation"),ShadowBotRules::HasArrived(Origin,FVector(30,0,200)));
    TestFalse(TEXT("Not arrived"),ShadowBotRules::HasArrived(Origin,FVector(66,0,0)));
    TestFalse(TEXT("Reuse steering before deadline"),ShadowBotRules::NeedsSteering(1.f,1.1f,Origin,Origin));
    TestTrue(TEXT("Refresh at deadline"),ShadowBotRules::NeedsSteering(1.1f,1.1f,Origin,Origin));
    TestTrue(TEXT("Goal change refreshes immediately"),ShadowBotRules::NeedsSteering(1.f,1.1f,FVector(100,0,0),Origin));
    TestFalse(TEXT("Small goal change can reuse"),ShadowBotRules::NeedsSteering(1.f,1.1f,FVector(20,0,0),Origin));
    TestTrue(TEXT("Ranged retreats from close windup"),ShadowBotRules::ShouldRetreat(true,true,200.f));
    TestFalse(TEXT("Melee stays engaged"),ShadowBotRules::ShouldRetreat(false,true,200.f));
    TestFalse(TEXT("No windup"),ShadowBotRules::ShouldRetreat(true,false,200.f));
    TestFalse(TEXT("Distant windup"),ShadowBotRules::ShouldRetreat(true,true,400.f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowMenuPresentationTest,"ShadowReborn.Rules.MenuPresentation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowMenuPresentationTest::RunTest(const FString& Parameters)
{
    for (int32 I=0;I<120;++I)
    {
        const FRotator R=ShadowMenuPresentation::CameraRotation(static_cast<float>(I),false);
        TestTrue(TEXT("Bounded main camera"),FMath::Abs(R.Yaw-180.f)<=13.01f && FMath::Abs(R.Pitch+5.f)<=2.01f);
        const float Arm=ShadowMenuPresentation::ArmLength(static_cast<float>(I),true);
        TestTrue(TEXT("Bounded lobby distance"),Arm>=307.99f && Arm<=332.01f);
    }
    TestTrue(TEXT("Lobby centered"),ShadowMenuPresentation::SocketOffset(true).IsNearlyZero());
    TestTrue(TEXT("Main character offset"),ShadowMenuPresentation::SocketOffset(false).Y<0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowMatchConfirmationTest,"ShadowReborn.Rules.MatchConfirmation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowMatchConfirmationTest::RunTest(const FString& Parameters)
{
    using namespace ShadowMatchConfirmation;
    const FGuid Current(1,2,3,4);
    const FGuid Previous(1,2,3,5);
    TestTrue(TEXT("Current prompt before deadline"),CanRespond(Current,Current,114.99,115.0));
    TestFalse(TEXT("Reply from canceled prompt"),CanRespond(Current,Previous,114.99,115.0));
    TestFalse(TEXT("Reply when no prompt is open"),CanRespond(FGuid(),FGuid(),114.99,115.0));
    TestFalse(TEXT("Reply at deadline"),CanRespond(Current,Current,115.0,115.0));
    TestFalse(TEXT("Empty roster"),IsUnanimous(0,0));
    TestFalse(TEXT("Missing one of eight"),IsUnanimous(7,8));
    TestTrue(TEXT("All eight accepted"),IsUnanimous(8,8));

    const FBox2D Bounds=Panel(1280.f,720.f);
    const FBox2D Accept=Button(Bounds,true);
    const FBox2D Decline=Button(Bounds,false);
    TestTrue(TEXT("Accept stays inside panel"),Bounds.IsInside(Accept.GetCenter()));
    TestTrue(TEXT("Decline stays inside panel"),Bounds.IsInside(Decline.GetCenter()));
    TestTrue(TEXT("Buttons do not overlap"),Accept.Max.X<Decline.Min.X);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowOfflineMenuLayoutTest,"ShadowReborn.Rules.OfflineMenuLayout",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowOfflineMenuLayoutTest::RunTest(const FString& Parameters)
{
    using namespace ShadowOfflineMenuLayout;
    for (const FVector2D& Viewport : {FVector2D(1280,720),FVector2D(1920,1080)})
    {
        const float W=Viewport.X,H=Viewport.Y;
        TestTrue(TEXT("Controls and Account have separate targets"),MainButton(W,H,2).Max.X<MainButton(W,H,3).Min.X);
        TestTrue(TEXT("Last class stays clear of lobby actions"),ClassButton(W,H,4).Max.X<LobbyButton(W,H,0).Min.X);
        TestTrue(TEXT("Start and Back do not overlap"),LobbyButton(W,H,0).Max.X<LobbyButton(W,H,1).Min.X);
        TestTrue(TEXT("Back is visible"),LobbyButton(W,H,1).Max.Y<H);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowKnightKitTest,"ShadowReborn.Rules.KnightKit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowKnightKitTest::RunTest(const FString& Parameters)
{
    using namespace ShadowKnightRules;
    const auto& Knight=GetShadowClassData(EShadowHeroClass::Knight);
    TestTrue(TEXT("Rupture deals 100%, 130% and 160% in sequence"),
        QMultiplier(1)==1.f && FMath::IsNearlyEqual(QMultiplier(2),1.3f) &&
        FMath::IsNearlyEqual(QMultiplier(3),1.6f));
    TestTrue(TEXT("Charge counts actual health and shield separately"),
        FMath::IsNearlyEqual(ChargeGain(20.f,30.f),28.f));
    TestEqual(TEXT("Charge holds for six seconds"),DecayCharge(100.f,16.f,10.f,10.f),100.f);
    TestTrue(TEXT("Only time beyond grace contributes to decay"),
        FMath::IsNearlyEqual(DecayCharge(100.f,22.f,10.f,10.f),50.f));
    TestTrue(TEXT("Decay reaches zero after twelve seconds"),
        FMath::IsNearlyZero(DecayCharge(100.f,28.f,10.f,10.f)));
    TestTrue(TEXT("Slow ends before next strike is ready"),QSlowTime<QGap);
    TestEqual(TEXT("Dash stun"),Knight.Skills[1].Stun,.65f);
    TestTrue(TEXT("Shout is non-damaging"),Knight.Skills[2].Damage==0.f);
    return true;
}
#endif
