#include "UI/GDTHangarEntry.h"

#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Progression/GDTHangarState.h"

#define LOCTEXT_NAMESPACE "GDTHangar"

FText GDTGetSlotTypeName(EGDTSlotType SlotType)
{
	switch (SlotType)
	{
	case EGDTSlotType::PrimaryWeapon: return LOCTEXT("PrimaryWeapon", "Primary weapon");
	case EGDTSlotType::SecondaryWeapon: return LOCTEXT("SecondaryWeapon", "Secondary weapon");
	case EGDTSlotType::Shield: return LOCTEXT("Shield", "Shield");
	case EGDTSlotType::Armor: return LOCTEXT("Armor", "Armor");
	case EGDTSlotType::Engine: return LOCTEXT("Engine", "Engine");
	case EGDTSlotType::Module: return LOCTEXT("Module", "Module");
	}
	return FText::GetEmpty();
}

void GDTBuildHangarLists(const FGDTHangarState& State, const UGDTEquipmentCatalog& Catalog,
	const UGDTShipDefinition& ShownShip, UObject* Outer, FGDTHangarLists& Out)
{
	// Reuse the entries of the last build (same item / slot index), so list views keep their rows, scroll and focus.
	const FGDTHangarLists Previous = MoveTemp(Out);
	Out = FGDTHangarLists();
	auto Reuse = [Outer](const TArray<TObjectPtr<UGDTHangarEntry>>& Old, TFunctionRef<bool(const UGDTHangarEntry&)> Matches)
	{
		for (UGDTHangarEntry* Entry : Old)
		{
			if (Entry && Matches(*Entry))
			{
				return Entry;
			}
		}
		return NewObject<UGDTHangarEntry>(Outer);
	};

	for (const UGDTItemDefinition* Item : Catalog.Items)
	{
		if (!Item)
		{
			continue;
		}
		UGDTHangarEntry* Shop = Reuse(Previous.Shop, [Item](const UGDTHangarEntry& E) { return E.Item == Item; });
		Shop->Kind = EGDTHangarEntryKind::ShopItem;
		Shop->Item = Item;
		Shop->SlotType = Item->SlotType;
		Shop->Price = Item->Price;
		Shop->bAffordable = State.Money >= Item->Price;
		Shop->bSelectable = Shop->bAffordable;
		Out.Shop.Add(Shop);

		const int32 Free = State.GetFreeCount(Item->ItemId);
		if (Free > 0)
		{
			UGDTHangarEntry* Storage = Reuse(Previous.Storage, [Item](const UGDTHangarEntry& E) { return E.Item == Item; });
			Storage->Kind = EGDTHangarEntryKind::StorageItem;
			Storage->Item = Item;
			Storage->SlotType = Item->SlotType;
			Storage->Count = Free;
			Storage->bSellable = State.GetSellableCount(*Item, Catalog) > 0;
			Storage->bSelectable = true;
			Out.Storage.Add(Storage);
		}
	}

	const FGDTShipLoadout* Loadout = State.FindLoadout(ShownShip.ShipId);
	TMap<EGDTSlotType, int32> SlotsOfType;
	for (const FGDTShipSlot& Slot : ShownShip.Slots)
	{
		++SlotsOfType.FindOrAdd(Slot.SlotType);
	}
	TMap<EGDTSlotType, int32> Numbered;
	for (int32 SlotIndex = 0; SlotIndex < ShownShip.Slots.Num(); ++SlotIndex)
	{
		const EGDTSlotType SlotType = ShownShip.Slots[SlotIndex].SlotType;
		UGDTHangarEntry* Entry = Reuse(Previous.Equipped, [SlotIndex](const UGDTHangarEntry& E) { return E.SlotIndex == SlotIndex; });
		Entry->Kind = EGDTHangarEntryKind::Slot;
		Entry->SlotIndex = SlotIndex;
		Entry->SlotType = SlotType;
		const int32 Number = ++Numbered.FindOrAdd(SlotType);
		Entry->Label = SlotsOfType[SlotType] > 1
			? FText::Format(LOCTEXT("NumberedSlot", "{0} {1}"), GDTGetSlotTypeName(SlotType), FText::AsNumber(Number))
			: GDTGetSlotTypeName(SlotType);
		Entry->Item = nullptr;
		if (Loadout && Loadout->SlotItems.IsValidIndex(SlotIndex) && !Loadout->SlotItems[SlotIndex].IsNone())
		{
			Entry->Item = Catalog.FindItem(Loadout->SlotItems[SlotIndex]);
		}
		Entry->bSelectable = Entry->Item != nullptr;
		Out.Equipped.Add(Entry);
	}
}

#undef LOCTEXT_NAMESPACE
