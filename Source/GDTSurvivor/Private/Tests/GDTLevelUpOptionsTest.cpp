#include "Misc/AutomationTest.h"

#include "Upgrades/UpgradeDefinition.h"
#include "GDTTestCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTLevelUpAvailabilityTest, "GDTSurvivor.LevelUp.Availability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTLevelUpAvailabilityTest::RunTest(const FString& Parameters)
{
	using namespace GDTTestCatalog;
	const FTestCatalog T;

	UUpgradeDefinition* General = NewObject<UUpgradeDefinition>(GetTransientPackage());
	UUpgradeDefinition* LaserBound = NewObject<UUpgradeDefinition>(GetTransientPackage());
	LaserBound->RequiredItemFamily = TEXT("Laser");
	UUpgradeDefinition* ScatterBound = NewObject<UUpgradeDefinition>(GetTransientPackage());
	ScatterBound->RequiredItemFamily = TEXT("Scatter");

	const TArray<const UGDTItemDefinition*> WithLaser = { T.Laser };
	const TArray<const UGDTItemDefinition*> Nothing;

	TestTrue(TEXT("General upgrade with a laser"), UUpgradeDefinition::IsAvailableFor(*General, WithLaser));
	TestTrue(TEXT("General upgrade without items"), UUpgradeDefinition::IsAvailableFor(*General, Nothing));
	TestTrue(TEXT("Laser upgrade with a laser"), UUpgradeDefinition::IsAvailableFor(*LaserBound, WithLaser));
	TestFalse(TEXT("Scatter upgrade with a laser"), UUpgradeDefinition::IsAvailableFor(*ScatterBound, WithLaser));
	TestFalse(TEXT("Laser upgrade without items"), UUpgradeDefinition::IsAvailableFor(*LaserBound, Nothing));
	return true;
}

#endif
