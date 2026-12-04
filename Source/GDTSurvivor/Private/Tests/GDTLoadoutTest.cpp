#include "Misc/AutomationTest.h"

#include "Game/ShipPlayerState.h"
#include "Progression/GDTHangarState.h"
#include "GDTTestCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTLoadoutSanitizeTest, "GDTSurvivor.Loadout.Sanitize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTLoadoutSanitizeTest::RunTest(const FString& Parameters)
{
	using namespace GDTTestCatalog;
	const FTestCatalog T;
	const FGDTShipLoadout Starter = *FGDTHangarState::MakeNew(*T.Catalog).GetActiveLoadout();

	FGDTShipLoadout Valid;
	Valid.ShipId = TEXT("Fighter");
	Valid.SlotItems = { TEXT("Laser1"), TEXT("Engine1") };
	TestTrue(TEXT("Valid loadout stays"), AShipPlayerState::SanitizeLoadout(Valid, *T.Catalog) == Valid);

	FGDTShipLoadout UnknownShip = Valid;
	UnknownShip.ShipId = TEXT("Ghost");
	TestTrue(TEXT("Unknown ship -> starter loadout"), AShipPlayerState::SanitizeLoadout(UnknownShip, *T.Catalog) == Starter);

	FGDTShipLoadout WrongSlot;
	WrongSlot.ShipId = TEXT("Allrounder");
	WrongSlot.SlotItems = { TEXT("Shield1"), NAME_None, TEXT("Shield1") };
	TestTrue(TEXT("Shield in a primary slot -> starter loadout"), AShipPlayerState::SanitizeLoadout(WrongSlot, *T.Catalog) == Starter);

	const TArray<FName> ExpectedStarter = { TEXT("Laser1"), NAME_None, TEXT("Shield1") };
	TestTrue(TEXT("Starter loadout content"), Starter.ShipId == FName(TEXT("Allrounder")) && Starter.SlotItems == ExpectedStarter);
	return true;
}

#endif
