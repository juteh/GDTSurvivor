#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "Blueprint/UserWidget.h"
#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "GameFramework/PlayerController.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "Progression/RunStateSubsystem.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "UI/Actions/GDTUICondition.h"
#include "UI/GDTHangarEntry.h"
#include "UI/GDTHangarWidget.h"

namespace GDTHangarWidgetTest
{
	APlayerController* GetController()
	{
		UWorld* World = GEditor ? GEditor->PlayWorld.Get() : nullptr;
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	const UGDTHangarEntry* FindEntry(const TArray<TObjectPtr<UGDTHangarEntry>>& List, const UGDTItemDefinition* Item)
	{
		for (const UGDTHangarEntry* Entry : List)
		{
			if (Entry->Item == Item)
			{
				return Entry;
			}
		}
		return nullptr;
	}

	const UGDTHangarEntry* FindSlot(const TArray<TObjectPtr<UGDTHangarEntry>>& List, int32 SlotIndex)
	{
		for (const UGDTHangarEntry* Entry : List)
		{
			if (Entry->SlotIndex == SlotIndex)
			{
				return Entry;
			}
		}
		return nullptr;
	}

	// The hangar save is the player's real one: put money, items, loadout and active ship back as they were.
	struct FSnapshot
	{
		int32 Money = 0;
		FName ActiveShipId;
		TArray<FName> ActiveSlots;
	};

	void Restore(UMetaProgressionSubsystem& Meta, const FSnapshot& Snapshot, const UGDTItemDefinition* BoughtItem,
		const UGDTShipDefinition* BoughtShip, const UGDTEquipmentCatalog& Catalog)
	{
		if (BoughtShip)
		{
			Meta.SellShip(BoughtShip);
		}
		Meta.SetActiveShip(Catalog.FindShip(Snapshot.ActiveShipId));
		for (int32 SlotIndex = 0; SlotIndex < Snapshot.ActiveSlots.Num(); ++SlotIndex)
		{
			Meta.UnmountItem(Snapshot.ActiveShipId, SlotIndex);
		}
		for (int32 SlotIndex = 0; SlotIndex < Snapshot.ActiveSlots.Num(); ++SlotIndex)
		{
			if (!Snapshot.ActiveSlots[SlotIndex].IsNone())
			{
				Meta.MountItem(Snapshot.ActiveShipId, SlotIndex, Catalog.FindItem(Snapshot.ActiveSlots[SlotIndex]));
			}
		}
		if (BoughtItem)
		{
			Meta.SellItem(BoughtItem);
		}
		Meta.AddMoney(Snapshot.Money - Meta.GetMoney());
	}
}

// The hangar screen's actions go through the hangar subsystem: buy, mount, unmount, sell, browse and buy ships.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTHangarActionsTest, "GDTSurvivor.UI.Hangar.Actions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTHangarActionsTest::RunTest(const FString& Parameters)
{
	using namespace GDTHangarWidgetTest;

	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/GDTSurvivor/Maps/SurvivorMode/Level_Endless")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(1.f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		APlayerController* Controller = GetController();
		UMetaProgressionSubsystem* Meta = Controller ? Controller->GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
		const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
		if (!TestNotNull(TEXT("Hangar subsystem"), Meta) || !TestNotNull(TEXT("Catalog"), Catalog))
		{
			return true;
		}

		FSnapshot Snapshot;
		Snapshot.Money = Meta->GetMoney();
		Snapshot.ActiveShipId = Meta->GetActiveShip()->ShipId;
		Snapshot.ActiveSlots = Meta->GetActiveLoadout().SlotItems;

		const UGDTItemDefinition* Weapon = nullptr;
		for (const UGDTItemDefinition* Item : Catalog->StarterItems)
		{
			Weapon = (!Weapon && Item && Item->IsWeapon()) ? Item : Weapon;
		}
		if (!TestNotNull(TEXT("Starter weapon"), Weapon))
		{
			return true;
		}

		UGDTHangarWidget* Hangar = CreateWidget<UGDTHangarWidget>(Controller, UGDTHangarWidget::StaticClass());
		Hangar->Refresh();
		Meta->AddMoney(Weapon->Price);
		const int32 OwnedBefore = Meta->GetOwnedCount(Weapon);

		// Buy.
		const int32 MoneyBeforeBuy = Meta->GetMoney();
		Hangar->SelectEntry(FindEntry(Hangar->GetLists().Shop, Weapon));
		TestEqual(TEXT("Bought one copy"), Meta->GetOwnedCount(Weapon), OwnedBefore + 1);
		TestEqual(TEXT("Paid the price"), Meta->GetMoney(), MoneyBeforeBuy - Weapon->Price);

		// Mount into the slot the rule picks.
		const int32 Slot = Meta->GetHangar().FindSlotForItem(Snapshot.ActiveShipId, *Weapon, *Catalog);
		if (!TestTrue(TEXT("Active ship has a weapon slot"), Slot != INDEX_NONE))
		{
			Restore(*Meta, Snapshot, Weapon, nullptr, *Catalog);
			return true;
		}
		Hangar->SelectEntry(FindEntry(Hangar->GetLists().Storage, Weapon));
		TestEqual(TEXT("Mounted"), Meta->GetActiveLoadout().SlotItems[Slot], Weapon->ItemId);

		// Unmount.
		Hangar->SelectEntry(FindSlot(Hangar->GetLists().Equipped, Slot));
		TestTrue(TEXT("Unmounted"), Meta->GetActiveLoadout().SlotItems[Slot].IsNone());

		// Sell the bought copy.
		const int32 MoneyBeforeSell = Meta->GetMoney();
		const UGDTHangarEntry* StorageWeapon = FindEntry(Hangar->GetLists().Storage, Weapon);

		// Sell acts only on the focused storage row: once focus left the rows, Sell does nothing.
		Hangar->SetFocusedEntry(StorageWeapon);
		Hangar->HandleEntryFocusLost(StorageWeapon);
		Hangar->SellFocusedEntry();
		TestEqual(TEXT("Sell without a focused row does nothing"), Meta->GetOwnedCount(Weapon), OwnedBefore + 1);

		if (TestNotNull(TEXT("Weapon in storage"), StorageWeapon) && TestTrue(TEXT("Bought copy sellable"), StorageWeapon->bSellable))
		{
			Hangar->SellEntry(StorageWeapon);
			TestEqual(TEXT("Sold one copy"), Meta->GetOwnedCount(Weapon), OwnedBefore);
			TestTrue(TEXT("Got credits back"), Meta->GetMoney() > MoneyBeforeSell);
		}

		// Browse to a ship that is not owned: nothing becomes active, nothing can be mounted on it.
		const UGDTShipDefinition* BoughtShip = nullptr;
		const int32 ForeignIndex = Catalog->Ships.IndexOfByPredicate([Meta](const UGDTShipDefinition* Ship) { return Ship && !Meta->OwnsShip(Ship); });
		if (ForeignIndex == INDEX_NONE)
		{
			AddInfo(TEXT("Every ship is owned: ship buying not checked."));
		}
		else
		{
			const UGDTShipDefinition* Foreign = Catalog->Ships[ForeignIndex];
			Hangar->ShowShip(ForeignIndex);
			TestTrue(TEXT("Shows the foreign ship"), Hangar->GetShownShip() == Foreign);
			TestEqual(TEXT("Active ship unchanged"), Meta->GetActiveShip()->ShipId, Snapshot.ActiveShipId);
			const TArray<FName> ActiveBefore = Meta->GetActiveLoadout().SlotItems;
			Hangar->SelectEntry(FindEntry(Hangar->GetLists().Storage, Weapon));
			TestTrue(TEXT("Nothing mounted while a foreign ship is shown"), Meta->GetActiveLoadout().SlotItems == ActiveBefore);

			Meta->AddMoney(Foreign->Price);
			Hangar->BuyShownShip();
			TestTrue(TEXT("Ship bought"), Meta->OwnsShip(Foreign));
			TestTrue(TEXT("Bought ship is active"), Meta->GetActiveShip() == Foreign);
			BoughtShip = Meta->OwnsShip(Foreign) ? Foreign : nullptr;
		}

		Restore(*Meta, Snapshot, nullptr, BoughtShip, *Catalog);
		TestEqual(TEXT("Money restored"), Meta->GetMoney(), Snapshot.Money);
		TestTrue(TEXT("Loadout restored"), Meta->GetActiveLoadout().SlotItems == Snapshot.ActiveSlots);
		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

// Launch needs a saved run and a weapon on the active ship. The run itself is the player's real one and is
// not touched: without a saved run only the "false" case can be checked.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTCanLaunchConditionTest, "GDTSurvivor.UI.Condition.CanLaunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTCanLaunchConditionTest::RunTest(const FString& Parameters)
{
	using namespace GDTHangarWidgetTest;

	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/GDTSurvivor/Maps/SurvivorMode/Level_Endless")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(1.f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		APlayerController* Controller = GetController();
		UMetaProgressionSubsystem* Meta = Controller ? Controller->GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
		const URunStateSubsystem* RunState = Controller ? URunStateSubsystem::GetRunState(Controller) : nullptr;
		if (!TestNotNull(TEXT("Subsystems"), Meta) || !TestNotNull(TEXT("Run state"), RunState))
		{
			return true;
		}
		UUserWidget* Context = CreateWidget<UGDTHangarWidget>(Controller, UGDTHangarWidget::StaticClass());
		if (!TestNotNull(TEXT("Context widget"), Context))
		{
			return true;
		}
		const UGDTUICondition_CanLaunch* Condition = GetDefault<UGDTUICondition_CanLaunch>();
		const FName ShipId = Meta->GetActiveShip()->ShipId;
		const TArray<FName> Slots = Meta->GetActiveLoadout().SlotItems;

		TestEqual(TEXT("With the current loadout"), Condition->IsMet(*Context), RunState->HasRun() && Meta->CanStartRun());

		for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
		{
			Meta->UnmountItem(ShipId, SlotIndex);
		}
		TestFalse(TEXT("No weapon: cannot launch"), Condition->IsMet(*Context));

		for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
		{
			if (!Slots[SlotIndex].IsNone())
			{
				Meta->MountItem(ShipId, SlotIndex, UGDTEquipmentCatalog::Get()->FindItem(Slots[SlotIndex]));
			}
		}
		TestTrue(TEXT("Loadout restored"), Meta->GetActiveLoadout().SlotItems == Slots);
		if (RunState->HasRun() && Meta->CanStartRun())
		{
			TestTrue(TEXT("Run + weapon: can launch"), Condition->IsMet(*Context));
		}
		else
		{
			AddInfo(TEXT("No saved run or no weapon: the 'can launch' case is not checked."));
		}
		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
