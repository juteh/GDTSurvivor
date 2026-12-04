#include "Misc/AutomationTest.h"

#include "Combat/ProjectileBase.h"
#include "Ship/ShipStatsComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// A raised maximum fills the current value by the increase, a lowered one only clamps (health, shield, boost).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTCurrentForNewMaximumTest, "GDTSurvivor.Ship.Stats.CurrentForNewMaximum",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTCurrentForNewMaximumTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Full tank stays full when the maximum rises"), UShipStatsComponent::GetCurrentForNewMaximum(100.f, 100.f, 150.f), 150.f);
	TestEqual(TEXT("Partial value gains the increase"), UShipStatsComponent::GetCurrentForNewMaximum(40.f, 100.f, 150.f), 90.f);
	TestEqual(TEXT("Lowered maximum clamps"), UShipStatsComponent::GetCurrentForNewMaximum(100.f, 100.f, 60.f), 60.f);
	TestEqual(TEXT("Lowered maximum keeps a smaller value"), UShipStatsComponent::GetCurrentForNewMaximum(30.f, 100.f, 60.f), 30.f);
	return true;
}

// Only the server scales a critical projectile; clients get the scale with the spawn and must not scale again.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTCriticalScaleAuthorityTest, "GDTSurvivor.Combat.CriticalScale.OnlyServerScales",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTCriticalScaleAuthorityTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Server scales a fresh crit"), AProjectileBase::ShouldApplyCriticalScale(true, true, false));
	TestFalse(TEXT("Client never scales (scale arrives with the spawn)"), AProjectileBase::ShouldApplyCriticalScale(false, true, false));
	TestFalse(TEXT("Server scales only once"), AProjectileBase::ShouldApplyCriticalScale(true, true, true));
	TestFalse(TEXT("No crit, no scale"), AProjectileBase::ShouldApplyCriticalScale(true, false, false));
	return true;
}

#endif
