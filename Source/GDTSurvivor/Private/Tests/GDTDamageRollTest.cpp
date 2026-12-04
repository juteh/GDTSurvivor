#include "Misc/AutomationTest.h"

#include "Combat/GDTDamageRoll.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTDamageRollTest, "GDTSurvivor.Combat.DamageRoll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTDamageRollTest::RunTest(const FString& Parameters)
{
	const FGDTDamageRoll Crit = GDTRollDamage(10.f, 0.05f, 1.5f, 0.04f);
	TestTrue(TEXT("Roll below the chance is a crit"), Crit.bCritical);
	TestEqual(TEXT("Crit damage"), Crit.Damage, 15.f);

	const FGDTDamageRoll Normal = GDTRollDamage(10.f, 0.05f, 1.5f, 0.05f);
	TestFalse(TEXT("Roll at the chance is no crit"), Normal.bCritical);
	TestEqual(TEXT("Normal damage"), Normal.Damage, 10.f);

	const FGDTDamageRoll NoChance = GDTRollDamage(10.f, 0.f, 2.f, 0.f);
	TestFalse(TEXT("Zero chance never crits"), NoChance.bCritical);
	TestEqual(TEXT("Zero chance damage"), NoChance.Damage, 10.f);
	return true;
}

#endif
