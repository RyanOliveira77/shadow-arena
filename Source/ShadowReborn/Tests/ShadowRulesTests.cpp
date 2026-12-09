#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "../ShadowArena.h"
#include "../ShadowLoot.h"
#include "../ShadowProgression.h"
#include "../ShadowClassData.h"
#include "../ShadowPlayerController.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowZoneRulesTest,"ShadowReborn.Rules.Zone",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowZoneRulesTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Initial radius"),FMath::IsNearlyEqual(AShadowArena::RadiusAtTime(0.f),34000.f));
    TestTrue(TEXT("Final radius"),FMath::IsNearlyEqual(AShadowArena::RadiusAtTime(600.f),500.f));
    TestTrue(TEXT("Initial damage"),FMath::IsNearlyEqual(AShadowArena::OutsideDamageAtTime(0.f),1.f));
    TestTrue(TEXT("Halfway damage"),FMath::IsNearlyEqual(AShadowArena::OutsideDamageAtTime(300.f),.6f));
    TestTrue(TEXT("Final damage"),FMath::IsNearlyEqual(AShadowArena::OutsideDamageAtTime(600.f),.2f));
    TestTrue(TEXT("Damage clamps before start"),FMath::IsNearlyEqual(AShadowArena::OutsideDamageAtTime(-10.f),1.f));
    TestTrue(TEXT("Damage clamps after ten minutes"),FMath::IsNearlyEqual(AShadowArena::OutsideDamageAtTime(900.f),.2f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadowProgressionRulesTest,"ShadowReborn.Rules.Progression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadowProgressionRulesTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Maximum level"),ShadowProgression::MaxLevel,10);
    TestEqual(TEXT("First level XP"),ShadowProgression::XPToNext(1),60);
    TestEqual(TEXT("Max level XP requirement"),ShadowProgression::XPToNext(10),0);
    TestEqual(TEXT("Normal enemy XP"),ShadowProgression::KillXP(0),60);
    TestEqual(TEXT("Elite XP"),ShadowProgression::KillXP(1),180);
    TestEqual(TEXT("Boss XP"),ShadowProgression::KillXP(2),400);
    TestEqual(TEXT("Ultimate unlock"),ShadowProgression::RequiredLevel(3,1),4);
    TestEqual(TEXT("Ultimate rank three"),ShadowProgression::RequiredLevel(3,3),10);
    TestTrue(TEXT("Level ten health"),FMath::IsNearlyEqual(ShadowProgression::HealthMultiplier(10),1.45f));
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
#endif
