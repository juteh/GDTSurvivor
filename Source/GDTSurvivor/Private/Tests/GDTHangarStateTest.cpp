#include "Misc/AutomationTest.h"

#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Progression/GDTHangarState.h"
#include "GDTTestCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace GDTTestCatalog;

#define GDT_HANGAR_TEST(ClassName, TestName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, "GDTSurvivor.Hangar." TestName, \
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

GDT_HANGAR_TEST(FGDTHangarMakeNewTest, "MakeNew")
bool FGDTHangarMakeNewTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	const FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);

	TestEqual(TEXT("Starting money"), State.Money, 300);
	TestEqual(TEXT("Owns one Laser1"), State.GetOwnedCount(TEXT("Laser1")), 1);
	TestEqual(TEXT("Owns one Shield1"), State.GetOwnedCount(TEXT("Shield1")), 1);
	TestEqual(TEXT("Starter ship active"), State.ActiveShipId, FName(TEXT("Allrounder")));

	const FGDTShipLoadout* Loadout = State.GetActiveLoadout();
	if (TestNotNull(TEXT("Active loadout"), Loadout))
	{
		const TArray<FName> Expected = { TEXT("Laser1"), NAME_None, TEXT("Shield1") };
		TestTrue(TEXT("Starter items mounted in the first fitting slots"), Loadout->SlotItems == Expected);
	}
	TestTrue(TEXT("Can start a run"), State.CanStartRun(*T.Catalog));
	return true;
}

GDT_HANGAR_TEST(FGDTHangarFindSlotForItemTest, "FindSlotForItem")
bool FGDTHangarFindSlotForItemTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog); // Allrounder: Laser1, -, Shield1

	TestEqual(TEXT("Laser -> first empty primary"), State.FindSlotForItem(TEXT("Allrounder"), *T.Laser, *T.Catalog), 1);
	TestEqual(TEXT("Shield -> the shield slot"), State.FindSlotForItem(TEXT("Allrounder"), *T.Shield, *T.Catalog), 2);
	TestEqual(TEXT("Engine -> no engine slot"), State.FindSlotForItem(TEXT("Allrounder"), *T.Engine, *T.Catalog), int32(INDEX_NONE));
	TestEqual(TEXT("Ship not owned"), State.FindSlotForItem(TEXT("Fighter"), *T.Laser, *T.Catalog), int32(INDEX_NONE));

	TestTrue(TEXT("Buy a second Laser"), State.BuyItem(*T.Laser));
	TestTrue(TEXT("Mount it in slot 1"), State.MountItem(TEXT("Allrounder"), 1, *T.Laser, *T.Catalog));
	TestEqual(TEXT("All primaries full -> first primary"), State.FindSlotForItem(TEXT("Allrounder"), *T.Laser, *T.Catalog), 0);
	return true;
}

GDT_HANGAR_TEST(FGDTHangarBuyItemTest, "BuyItem")
bool FGDTHangarBuyItemTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);

	TestTrue(TEXT("Buy Laser1"), State.BuyItem(*T.Laser));
	TestEqual(TEXT("Money after buying"), State.Money, 200);
	TestEqual(TEXT("Owned"), State.GetOwnedCount(TEXT("Laser1")), 2);
	TestEqual(TEXT("Free"), State.GetFreeCount(TEXT("Laser1")), 1);

	TestFalse(TEXT("Engine1 too expensive"), State.BuyItem(*T.Engine));
	TestEqual(TEXT("Money unchanged"), State.Money, 200);
	TestEqual(TEXT("Engine1 not owned"), State.GetOwnedCount(TEXT("Engine1")), 0);
	return true;
}

GDT_HANGAR_TEST(FGDTHangarSellStarterItemTest, "SellStarterItemRefused")
bool FGDTHangarSellStarterItemTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);

	TestEqual(TEXT("Starter copy is not sellable"), State.GetSellableCount(*T.Laser, *T.Catalog), 0);
	TestFalse(TEXT("Selling the starter copy fails"), State.SellItem(*T.Laser, 1.f, *T.Catalog));

	State.BuyItem(*T.Laser);
	TestEqual(TEXT("Bought copy is sellable"), State.GetSellableCount(*T.Laser, *T.Catalog), 1);
	TestTrue(TEXT("Sell at full price"), State.SellItem(*T.Laser, 1.f, *T.Catalog));
	TestEqual(TEXT("Full refund"), State.Money, 300);

	State.BuyItem(*T.Laser);
	TestTrue(TEXT("Sell at half price"), State.SellItem(*T.Laser, 0.5f, *T.Catalog));
	TestEqual(TEXT("Half refund"), State.Money, 250);
	return true;
}

GDT_HANGAR_TEST(FGDTHangarMountRequiresFreeCopyTest, "MountRequiresFreeCopy")
bool FGDTHangarMountRequiresFreeCopyTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);

	TestFalse(TEXT("No free copy"), State.MountItem(TEXT("Allrounder"), 1, *T.Laser, *T.Catalog));
	State.BuyItem(*T.Laser);
	TestTrue(TEXT("Free copy mounts"), State.MountItem(TEXT("Allrounder"), 1, *T.Laser, *T.Catalog));
	TestEqual(TEXT("Both copies mounted"), State.GetMountedCount(TEXT("Laser1")), 2);
	TestEqual(TEXT("No free copy left"), State.GetFreeCount(TEXT("Laser1")), 0);
	return true;
}

GDT_HANGAR_TEST(FGDTHangarMountWrongSlotTypeTest, "MountWrongSlotType")
bool FGDTHangarMountWrongSlotTypeTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);
	State.Money = 1000;
	State.BuyItem(*T.Shield);

	TestFalse(TEXT("Shield does not fit a primary slot"), State.MountItem(TEXT("Allrounder"), 0, *T.Shield, *T.Catalog));
	TestEqual(TEXT("Laser stays mounted"), State.GetActiveLoadout()->SlotItems[0], FName(TEXT("Laser1")));
	return true;
}

GDT_HANGAR_TEST(FGDTHangarSellActiveShipTest, "SellActiveShip")
bool FGDTHangarSellActiveShipTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);
	State.Money = 2000;

	TestTrue(TEXT("Buy Fighter"), State.BuyShip(*T.Fighter));
	TestFalse(TEXT("Fighter cannot be bought twice"), State.BuyShip(*T.Fighter));
	TestTrue(TEXT("Buy Engine1"), State.BuyItem(*T.Engine));
	TestTrue(TEXT("Mount Engine1"), State.MountItem(TEXT("Fighter"), 1, *T.Engine, *T.Catalog));
	TestTrue(TEXT("Activate Fighter"), State.SetActiveShip(TEXT("Fighter")));

	TestTrue(TEXT("Sell Fighter"), State.SellShip(*T.Fighter, 1.f, *T.Catalog));
	TestEqual(TEXT("Money"), State.Money, 1600);
	TestEqual(TEXT("Starter ship active again"), State.ActiveShipId, FName(TEXT("Allrounder")));
	TestEqual(TEXT("Engine1 back in storage"), State.GetFreeCount(TEXT("Engine1")), 1);
	TestFalse(TEXT("Fighter no longer owned"), State.SetActiveShip(TEXT("Fighter")));
	return true;
}

GDT_HANGAR_TEST(FGDTHangarSellStarterShipTest, "SellStarterShipRefused")
bool FGDTHangarSellStarterShipTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);
	TestFalse(TEXT("Starter ship cannot be sold"), State.SellShip(*T.Allrounder, 1.f, *T.Catalog));
	TestEqual(TEXT("Money unchanged"), State.Money, 300);
	return true;
}

GDT_HANGAR_TEST(FGDTHangarCanStartRunTest, "CanStartRunWithoutWeapon")
bool FGDTHangarCanStartRunTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);
	TestTrue(TEXT("Unmount the laser"), State.UnmountItem(TEXT("Allrounder"), 0));
	TestFalse(TEXT("No weapon, no run"), State.CanStartRun(*T.Catalog));
	return true;
}

GDT_HANGAR_TEST(FGDTHangarIsValidLoadoutTest, "IsValidLoadout")
bool FGDTHangarIsValidLoadoutTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	const FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);
	const FGDTShipLoadout Valid = *State.GetActiveLoadout();
	TestTrue(TEXT("Starter loadout"), FGDTHangarState::IsValidLoadout(Valid, *T.Catalog));

	FGDTShipLoadout Unknown = Valid;
	Unknown.SlotItems[1] = TEXT("Ghost");
	TestFalse(TEXT("Unknown item"), FGDTHangarState::IsValidLoadout(Unknown, *T.Catalog));

	FGDTShipLoadout WrongType = Valid;
	WrongType.SlotItems[0] = TEXT("Shield1");
	TestFalse(TEXT("Shield in a primary slot"), FGDTHangarState::IsValidLoadout(WrongType, *T.Catalog));

	FGDTShipLoadout WrongCount = Valid;
	WrongCount.SlotItems.Add(NAME_None);
	TestFalse(TEXT("Wrong slot count"), FGDTHangarState::IsValidLoadout(WrongCount, *T.Catalog));

	FGDTShipLoadout UnknownShip = Valid;
	UnknownShip.ShipId = TEXT("Ghost");
	TestFalse(TEXT("Unknown ship"), FGDTHangarState::IsValidLoadout(UnknownShip, *T.Catalog));
	return true;
}

GDT_HANGAR_TEST(FGDTHangarRemoveUnknownIdsTest, "RemoveUnknownIds")
bool FGDTHangarRemoveUnknownIdsTest::RunTest(const FString& Parameters)
{
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog);
	State.OwnedItems.Add(TEXT("Ghost"), 1);
	State.Ships[0].SlotItems[1] = TEXT("Ghost");
	FGDTShipLoadout GhostShip;
	GhostShip.ShipId = TEXT("GhostShip");
	State.Ships.Add(GhostShip);
	State.ActiveShipId = TEXT("GhostShip");

	State.RemoveUnknownIds(*T.Catalog);

	TestEqual(TEXT("Ghost item dropped"), State.GetOwnedCount(TEXT("Ghost")), 0);
	TestEqual(TEXT("Ghost slot emptied"), State.Ships[0].SlotItems[1], FName(NAME_None));
	TestEqual(TEXT("Laser1 untouched"), State.Ships[0].SlotItems[0], FName(TEXT("Laser1")));
	TestEqual(TEXT("Ghost ship removed"), State.Ships.Num(), 1);
	TestEqual(TEXT("Starter ship active"), State.ActiveShipId, FName(TEXT("Allrounder")));
	return true;
}

#undef GDT_HANGAR_TEST

#endif
