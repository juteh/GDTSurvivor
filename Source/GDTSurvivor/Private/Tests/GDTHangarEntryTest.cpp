#include "Misc/AutomationTest.h"

#include "Progression/GDTHangarState.h"
#include "UI/GDTHangarEntry.h"
#include "GDTTestCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTHangarListsTest, "GDTSurvivor.UI.Hangar.Lists",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTHangarListsTest::RunTest(const FString& Parameters)
{
	using namespace GDTTestCatalog;
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog); // money 300, Allrounder: Laser1, -, Shield1
	UObject* Outer = GetTransientPackage();

	FGDTHangarLists Lists;
	GDTBuildHangarLists(State, *T.Catalog, *T.Allrounder, Outer, Lists);

	// Shop: every catalog item, in catalog order.
	if (TestEqual(TEXT("Shop entries"), Lists.Shop.Num(), 3))
	{
		TestTrue(TEXT("Shop order"), Lists.Shop[0]->Item == T.Laser && Lists.Shop[1]->Item == T.Shield && Lists.Shop[2]->Item == T.Engine);
		TestTrue(TEXT("Shop kind"), Lists.Shop[0]->Kind == EGDTHangarEntryKind::ShopItem);
		TestEqual(TEXT("Laser price"), Lists.Shop[0]->Price, 100);
		TestEqual(TEXT("Engine price"), Lists.Shop[2]->Price, 400);
		TestTrue(TEXT("Laser affordable"), Lists.Shop[0]->bAffordable && Lists.Shop[0]->bSelectable);
		TestTrue(TEXT("Engine too expensive"), !Lists.Shop[2]->bAffordable && !Lists.Shop[2]->bSelectable);
	}

	// Equipped: one entry per slot of the shown ship.
	if (TestEqual(TEXT("Allrounder slots"), Lists.Equipped.Num(), 3))
	{
		TestEqual(TEXT("Label 1"), Lists.Equipped[0]->Label.ToString(), FString(TEXT("Primary weapon 1")));
		TestEqual(TEXT("Label 2"), Lists.Equipped[1]->Label.ToString(), FString(TEXT("Primary weapon 2")));
		TestEqual(TEXT("Label 3"), Lists.Equipped[2]->Label.ToString(), FString(TEXT("Shield")));
		TestTrue(TEXT("Mounted items"), Lists.Equipped[0]->Item == T.Laser && Lists.Equipped[1]->Item == nullptr && Lists.Equipped[2]->Item == T.Shield);
		TestTrue(TEXT("Filled slots selectable, empty not"), Lists.Equipped[0]->bSelectable && !Lists.Equipped[1]->bSelectable && Lists.Equipped[2]->bSelectable);
		TestEqual(TEXT("Slot index"), Lists.Equipped[2]->SlotIndex, 2);
		TestTrue(TEXT("Slot kind"), Lists.Equipped[0]->Kind == EGDTHangarEntryKind::Slot);
	}

	// Storage: nothing free at the start.
	TestEqual(TEXT("Storage empty"), Lists.Storage.Num(), 0);

	// A bought Laser is free and sellable.
	FGDTHangarState Bought = State;
	TestTrue(TEXT("Buy Laser"), Bought.BuyItem(*T.Laser));
	GDTBuildHangarLists(Bought, *T.Catalog, *T.Allrounder, Outer, Lists);
	if (TestEqual(TEXT("Storage after buying"), Lists.Storage.Num(), 1))
	{
		TestTrue(TEXT("Storage Laser"), Lists.Storage[0]->Item == T.Laser && Lists.Storage[0]->Count == 1);
		TestTrue(TEXT("Bought copy sellable"), Lists.Storage[0]->bSellable && Lists.Storage[0]->bSelectable);
		TestTrue(TEXT("Storage kind"), Lists.Storage[0]->Kind == EGDTHangarEntryKind::StorageItem);
	}
	TestTrue(TEXT("Laser still affordable with 200 left"), Lists.Shop[0]->bAffordable);

	// Only the starter copy in storage: not sellable.
	FGDTHangarState Unmounted = State;
	TestTrue(TEXT("Unmount starter Laser"), Unmounted.UnmountItem(TEXT("Allrounder"), 0));
	GDTBuildHangarLists(Unmounted, *T.Catalog, *T.Allrounder, Outer, Lists);
	if (TestEqual(TEXT("Storage with starter Laser"), Lists.Storage.Num(), 1))
	{
		TestTrue(TEXT("Starter copy not sellable"), !Lists.Storage[0]->bSellable);
	}

	// A ship that is not owned: its slots, empty and not selectable, without numbers for single slots.
	GDTBuildHangarLists(State, *T.Catalog, *T.Fighter, Outer, Lists);
	if (TestEqual(TEXT("Fighter slots"), Lists.Equipped.Num(), 2))
	{
		TestEqual(TEXT("Fighter label 1"), Lists.Equipped[0]->Label.ToString(), FString(TEXT("Primary weapon")));
		TestEqual(TEXT("Fighter label 2"), Lists.Equipped[1]->Label.ToString(), FString(TEXT("Engine")));
		TestTrue(TEXT("Fighter slots empty and not selectable"),
			!Lists.Equipped[0]->Item && !Lists.Equipped[1]->Item && !Lists.Equipped[0]->bSelectable && !Lists.Equipped[1]->bSelectable);
	}
	return true;
}

// A rebuild keeps the entry objects (by item / slot index) and only updates them, so the list views keep their
// rows, scroll position and focus.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTHangarListsKeepEntriesTest, "GDTSurvivor.UI.Hangar.ListsKeepEntries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTHangarListsKeepEntriesTest::RunTest(const FString& Parameters)
{
	using namespace GDTTestCatalog;
	const FTestCatalog T;
	FGDTHangarState State = FGDTHangarState::MakeNew(*T.Catalog); // money 300
	UObject* Outer = GetTransientPackage();

	FGDTHangarLists Lists;
	GDTBuildHangarLists(State, *T.Catalog, *T.Allrounder, Outer, Lists);
	const UGDTHangarEntry* ShopLaser = Lists.Shop[0];
	const UGDTHangarEntry* Slot0 = Lists.Equipped[0];

	TestTrue(TEXT("Buy Laser"), State.BuyItem(*T.Laser));
	TestTrue(TEXT("Buy Laser"), State.BuyItem(*T.Laser)); // 100 left
	GDTBuildHangarLists(State, *T.Catalog, *T.Allrounder, Outer, Lists);
	TestTrue(TEXT("Same shop entry"), Lists.Shop[0] == ShopLaser);
	TestTrue(TEXT("Same slot entry"), Lists.Equipped[0] == Slot0);
	TestTrue(TEXT("Shield (100) still affordable"), Lists.Shop[1]->bAffordable);
	TestFalse(TEXT("Engine (400) not affordable"), Lists.Shop[2]->bAffordable);
	if (TestEqual(TEXT("Storage Laser"), Lists.Storage.Num(), 1))
	{
		const UGDTHangarEntry* StorageLaser = Lists.Storage[0];
		TestEqual(TEXT("Two free Lasers"), StorageLaser->Count, 2);
		TestTrue(TEXT("Mount one"), State.MountItem(TEXT("Allrounder"), 1, *T.Laser, *T.Catalog));
		GDTBuildHangarLists(State, *T.Catalog, *T.Allrounder, Outer, Lists);
		TestTrue(TEXT("Same storage entry, updated count"), Lists.Storage.Num() == 1 && Lists.Storage[0] == StorageLaser && StorageLaser->Count == 1);
		TestTrue(TEXT("Slot 1 now holds the Laser"), Lists.Equipped[1]->Item == T.Laser && Lists.Equipped[1]->bSelectable);
	}
	return true;
}

#endif
