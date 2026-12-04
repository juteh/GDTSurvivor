#include "Misc/AutomationTest.h"

#include "Equipment/GDTEquipmentTypes.h"
#include "Game/GDTRunPayout.h"
#include "UI/GDTResultBoardWidget.h"
#include "World/GDTCargoWreck.h"
#include "Game/ShipPlayerState.h"
#include "Minerals/MineralDefinition.h"
#include "Ship/ShipStatsComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GDTDeathAndPayoutTest
{
	FGDTShipBaseValues MakeValues()
	{
		FGDTShipBaseValues Values;
		Values.MaxHealth = 100.f;
		Values.MaxShield = 50.f;
		return Values;
	}
}

// A late loadout (second SetBaseValues) must not heal a damaged ship.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTStatsRefillOnlyOnceTest, "GDTSurvivor.Ship.Stats.RefillOnlyOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTStatsRefillOnlyOnceTest::RunTest(const FString& Parameters)
{
	UShipStatsComponent* Stats = NewObject<UShipStatsComponent>(GetTransientPackage());
	const FGDTShipBaseValues Values = GDTDeathAndPayoutTest::MakeValues();
	Stats->SetBaseValues(Values);
	TestEqual(TEXT("First call fills health"), Stats->GetHealth(), 100.f);
	TestEqual(TEXT("First call fills shield"), Stats->GetShield(), 50.f);

	Stats->ApplyIncomingDamage(80.f);
	TestEqual(TEXT("Shield absorbed first"), Stats->GetShield(), 0.f);
	TestEqual(TEXT("Rest hit the hull"), Stats->GetHealth(), 70.f);

	Stats->SetBaseValues(Values);
	TestEqual(TEXT("No refill on a second call"), Stats->GetHealth(), 70.f);
	TestEqual(TEXT("No shield refill"), Stats->GetShield(), 0.f);
	return true;
}

// Spawn protection: no damage at all while invulnerable.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTStatsInvulnerableTest, "GDTSurvivor.Ship.Stats.Invulnerable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTStatsInvulnerableTest::RunTest(const FString& Parameters)
{
	UShipStatsComponent* Stats = NewObject<UShipStatsComponent>(GetTransientPackage());
	Stats->SetBaseValues(GDTDeathAndPayoutTest::MakeValues());
	Stats->SetInvulnerable(true);
	TestTrue(TEXT("Invulnerable"), Stats->IsInvulnerable());
	TestFalse(TEXT("No death while invulnerable"), Stats->ApplyIncomingDamage(1000.f));
	TestEqual(TEXT("Health untouched"), Stats->GetHealth(), 100.f);
	TestEqual(TEXT("Shield untouched"), Stats->GetShield(), 50.f);

	Stats->SetInvulnerable(false);
	TestTrue(TEXT("Damage counts again"), Stats->ApplyIncomingDamage(1000.f));
	return true;
}

// Payout = delivered value × (1 − deaths × malus), rounded down, floor 0 %.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTRunPayoutTest, "GDTSurvivor.Run.Payout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTRunPayoutTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("No deaths"), GDTComputeRunPayout(1000, 0, 0.1f), 1000);
	TestEqual(TEXT("One death"), GDTComputeRunPayout(1000, 1, 0.1f), 900);
	TestEqual(TEXT("Three deaths stack"), GDTComputeRunPayout(1000, 3, 0.1f), 700);
	TestEqual(TEXT("Rounded down"), GDTComputeRunPayout(999, 1, 0.1f), 899);
	TestEqual(TEXT("Floor at 0 %"), GDTComputeRunPayout(1000, 10, 0.1f), 0);
	TestEqual(TEXT("Never negative"), GDTComputeRunPayout(1000, 12, 0.1f), 0);
	TestEqual(TEXT("Nothing delivered"), GDTComputeRunPayout(0, 2, 0.1f), 0);
	return true;
}

// Cargo from a wreck merges into the carried minerals by kind.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTMergeMineralsTest, "GDTSurvivor.Run.MergeMinerals",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTMergeMineralsTest::RunTest(const FString& Parameters)
{
	UMineralDefinition* A = NewObject<UMineralDefinition>(GetTransientPackage());
	UMineralDefinition* B = NewObject<UMineralDefinition>(GetTransientPackage());
	auto Make = [](UMineralDefinition* Mineral, int32 Count)
	{
		FMineralCount Entry;
		Entry.Mineral = Mineral;
		Entry.Count = Count;
		return Entry;
	};

	TArray<FMineralCount> Into = { Make(A, 2) };
	AShipPlayerState::AddMineralCounts(Into, { Make(A, 3), Make(B, 1) });
	TestEqual(TEXT("Two kinds"), Into.Num(), 2);
	TestEqual(TEXT("A merged"), Into[0].Count, 5);
	TestEqual(TEXT("B added"), Into[1].Count, 1);

	AShipPlayerState::AddMineralCounts(Into, {});
	TestEqual(TEXT("Empty cargo changes nothing"), Into.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTResultBoardDeathsLineTest, "GDTSurvivor.UI.ResultBoard.DeathsLine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTResultBoardDeathsLineTest::RunTest(const FString& Parameters)
{
	const FText Format = FText::FromString(TEXT("{0} deaths: -{1} %"));
	TestTrue(TEXT("No line without deaths"), UGDTResultBoardWidget::FormatDeathsLine(Format, 0, 0).IsEmpty());
	TestEqual(TEXT("Deaths and malus"), UGDTResultBoardWidget::FormatDeathsLine(Format, 3, 30).ToString(), FString(TEXT("3 deaths: -30 %")));
	return true;
}

// The HUD arrow points at every wreck, however far away: clients must always know all wrecks.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTCargoWreckAlwaysRelevantTest, "GDTSurvivor.World.CargoWreck.AlwaysRelevant",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTCargoWreckAlwaysRelevantTest::RunTest(const FString& Parameters)
{
	const AGDTCargoWreck* Wreck = GetDefault<AGDTCargoWreck>();
	TestTrue(TEXT("Replicated"), Wreck->GetIsReplicated());
	TestTrue(TEXT("Relevant to every client"), Wreck->bAlwaysRelevant);
	return true;
}

#endif
