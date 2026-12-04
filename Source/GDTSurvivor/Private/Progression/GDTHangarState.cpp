#include "Progression/GDTHangarState.h"

#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"

namespace
{
	FGDTShipLoadout MakeEmptyLoadout(const UGDTShipDefinition& Ship)
	{
		FGDTShipLoadout Loadout;
		Loadout.ShipId = Ship.ShipId;
		Loadout.SlotItems.Init(NAME_None, Ship.Slots.Num());
		return Loadout;
	}
}

FGDTHangarState FGDTHangarState::MakeNew(const UGDTEquipmentCatalog& Catalog)
{
	FGDTHangarState State;
	State.Money = Catalog.StartingMoney;

	const UGDTShipDefinition* Starter = Catalog.StarterShip;
	if (!Starter)
	{
		return State;
	}

	FGDTShipLoadout Loadout = MakeEmptyLoadout(*Starter);
	for (const UGDTItemDefinition* Item : Catalog.StarterItems)
	{
		if (!Item)
		{
			continue;
		}
		State.OwnedItems.FindOrAdd(Item->ItemId)++;
		for (int32 SlotIndex = 0; SlotIndex < Starter->Slots.Num(); ++SlotIndex)
		{
			if (Loadout.SlotItems[SlotIndex].IsNone() && Starter->Slots[SlotIndex].SlotType == Item->SlotType)
			{
				Loadout.SlotItems[SlotIndex] = Item->ItemId;
				break;
			}
		}
	}
	State.Ships.Add(Loadout);
	State.ActiveShipId = Starter->ShipId;
	return State;
}

bool FGDTHangarState::IsValidLoadout(const FGDTShipLoadout& Loadout, const UGDTEquipmentCatalog& Catalog)
{
	const UGDTShipDefinition* Ship = Catalog.FindShip(Loadout.ShipId);
	if (!Ship || Loadout.SlotItems.Num() != Ship->Slots.Num())
	{
		return false;
	}
	for (int32 SlotIndex = 0; SlotIndex < Loadout.SlotItems.Num(); ++SlotIndex)
	{
		const FName ItemId = Loadout.SlotItems[SlotIndex];
		if (ItemId.IsNone())
		{
			continue;
		}
		const UGDTItemDefinition* Item = Catalog.FindItem(ItemId);
		if (!Item || Item->SlotType != Ship->Slots[SlotIndex].SlotType)
		{
			return false;
		}
	}
	return true;
}

int32 FGDTHangarState::GetOwnedCount(FName ItemId) const
{
	const int32* Count = OwnedItems.Find(ItemId);
	return Count ? *Count : 0;
}

int32 FGDTHangarState::GetMountedCount(FName ItemId) const
{
	int32 Count = 0;
	for (const FGDTShipLoadout& Loadout : Ships)
	{
		for (const FName SlotItem : Loadout.SlotItems)
		{
			Count += SlotItem == ItemId ? 1 : 0;
		}
	}
	return Count;
}

int32 FGDTHangarState::GetFreeCount(FName ItemId) const
{
	return FMath::Max(0, GetOwnedCount(ItemId) - GetMountedCount(ItemId));
}

int32 FGDTHangarState::GetSellableCount(const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog) const
{
	int32 StarterCopies = 0;
	for (const UGDTItemDefinition* StarterItem : Catalog.StarterItems)
	{
		StarterCopies += StarterItem && StarterItem->ItemId == Item.ItemId ? 1 : 0;
	}
	const int32 Owned = GetOwnedCount(Item.ItemId);
	return FMath::Max(0, FMath::Min(GetFreeCount(Item.ItemId), Owned - StarterCopies));
}

bool FGDTHangarState::BuyItem(const UGDTItemDefinition& Item)
{
	if (Item.ItemId.IsNone() || Money < Item.Price)
	{
		return false;
	}
	Money -= Item.Price;
	OwnedItems.FindOrAdd(Item.ItemId)++;
	return true;
}

bool FGDTHangarState::SellItem(const UGDTItemDefinition& Item, float RefundFraction, const UGDTEquipmentCatalog& Catalog)
{
	if (GetSellableCount(Item, Catalog) <= 0)
	{
		return false;
	}
	int32& Count = OwnedItems.FindChecked(Item.ItemId);
	if (--Count <= 0)
	{
		OwnedItems.Remove(Item.ItemId);
	}
	Money += GetRefund(Item.Price, RefundFraction);
	return true;
}

bool FGDTHangarState::OwnsShip(FName ShipId) const
{
	return FindLoadout(ShipId) != nullptr;
}

bool FGDTHangarState::BuyShip(const UGDTShipDefinition& Ship)
{
	if (Ship.ShipId.IsNone() || OwnsShip(Ship.ShipId) || Money < Ship.Price)
	{
		return false;
	}
	Money -= Ship.Price;
	Ships.Add(MakeEmptyLoadout(Ship));
	return true;
}

bool FGDTHangarState::SellShip(const UGDTShipDefinition& Ship, float RefundFraction, const UGDTEquipmentCatalog& Catalog)
{
	const bool bIsStarter = Catalog.StarterShip && Catalog.StarterShip->ShipId == Ship.ShipId;
	if (bIsStarter || !OwnsShip(Ship.ShipId))
	{
		return false;
	}
	// Mounted items are counted in OwnedItems, so removing the loadout puts them back into storage.
	Ships.RemoveAll([&Ship](const FGDTShipLoadout& Loadout) { return Loadout.ShipId == Ship.ShipId; });
	Money += GetRefund(Ship.Price, RefundFraction);
	if (ActiveShipId == Ship.ShipId)
	{
		ActiveShipId = Catalog.StarterShip ? Catalog.StarterShip->ShipId : NAME_None;
	}
	return true;
}

bool FGDTHangarState::MountItem(FName ShipId, int32 SlotIndex, const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog)
{
	FGDTShipLoadout* Loadout = FindLoadoutMutable(ShipId);
	const UGDTShipDefinition* Ship = Catalog.FindShip(ShipId);
	if (!Loadout || !Ship || !Ship->Slots.IsValidIndex(SlotIndex) || !Loadout->SlotItems.IsValidIndex(SlotIndex)
		|| Ship->Slots[SlotIndex].SlotType != Item.SlotType)
	{
		return false;
	}
	if (Loadout->SlotItems[SlotIndex] == Item.ItemId)
	{
		return true;
	}
	if (GetFreeCount(Item.ItemId) < 1)
	{
		return false;
	}
	Loadout->SlotItems[SlotIndex] = Item.ItemId;
	return true;
}

bool FGDTHangarState::UnmountItem(FName ShipId, int32 SlotIndex)
{
	FGDTShipLoadout* Loadout = FindLoadoutMutable(ShipId);
	if (!Loadout || !Loadout->SlotItems.IsValidIndex(SlotIndex) || Loadout->SlotItems[SlotIndex].IsNone())
	{
		return false;
	}
	Loadout->SlotItems[SlotIndex] = NAME_None;
	return true;
}

bool FGDTHangarState::SetActiveShip(FName ShipId)
{
	if (!OwnsShip(ShipId))
	{
		return false;
	}
	ActiveShipId = ShipId;
	return true;
}

const FGDTShipLoadout* FGDTHangarState::FindLoadout(FName ShipId) const
{
	return Ships.FindByPredicate([ShipId](const FGDTShipLoadout& Loadout) { return Loadout.ShipId == ShipId; });
}

FGDTShipLoadout* FGDTHangarState::FindLoadoutMutable(FName ShipId)
{
	return Ships.FindByPredicate([ShipId](const FGDTShipLoadout& Loadout) { return Loadout.ShipId == ShipId; });
}

bool FGDTHangarState::CanStartRun(const UGDTEquipmentCatalog& Catalog) const
{
	const FGDTShipLoadout* Loadout = GetActiveLoadout();
	if (!Loadout)
	{
		return false;
	}
	for (const FName ItemId : Loadout->SlotItems)
	{
		const UGDTItemDefinition* Item = ItemId.IsNone() ? nullptr : Catalog.FindItem(ItemId);
		if (Item && Item->IsWeapon())
		{
			return true;
		}
	}
	return false;
}

void FGDTHangarState::RemoveUnknownIds(const UGDTEquipmentCatalog& Catalog)
{
	for (auto It = OwnedItems.CreateIterator(); It; ++It)
	{
		if (!Catalog.FindItem(It.Key()) || It.Value() <= 0)
		{
			It.RemoveCurrent();
		}
	}

	Ships.RemoveAll([&Catalog](const FGDTShipLoadout& Loadout) { return Catalog.FindShip(Loadout.ShipId) == nullptr; });
	for (FGDTShipLoadout& Loadout : Ships)
	{
		const UGDTShipDefinition* Ship = Catalog.FindShip(Loadout.ShipId);
		Loadout.SlotItems.SetNum(Ship->Slots.Num());
		for (int32 SlotIndex = 0; SlotIndex < Loadout.SlotItems.Num(); ++SlotIndex)
		{
			const UGDTItemDefinition* Item = Catalog.FindItem(Loadout.SlotItems[SlotIndex]);
			if (!Item || Item->SlotType != Ship->Slots[SlotIndex].SlotType)
			{
				Loadout.SlotItems[SlotIndex] = NAME_None;
			}
		}
	}

	if (Catalog.StarterShip && !OwnsShip(Catalog.StarterShip->ShipId))
	{
		Ships.Insert(MakeEmptyLoadout(*Catalog.StarterShip), 0);
	}
	if (!OwnsShip(ActiveShipId))
	{
		ActiveShipId = Catalog.StarterShip ? Catalog.StarterShip->ShipId : NAME_None;
	}
}

int32 FGDTHangarState::GetRefund(int32 Price, float RefundFraction)
{
	return FMath::FloorToInt(Price * FMath::Clamp(RefundFraction, 0.f, 1.f));
}

int32 FGDTHangarState::FindSlotForItem(FName ShipId, const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog) const
{
	const FGDTShipLoadout* Loadout = FindLoadout(ShipId);
	const UGDTShipDefinition* Ship = Catalog.FindShip(ShipId);
	if (!Loadout || !Ship)
	{
		return INDEX_NONE;
	}

	int32 FirstOfType = INDEX_NONE;
	for (int32 SlotIndex = 0; SlotIndex < Ship->Slots.Num(); ++SlotIndex)
	{
		if (Ship->Slots[SlotIndex].SlotType != Item.SlotType)
		{
			continue;
		}
		if (!Loadout->SlotItems.IsValidIndex(SlotIndex) || Loadout->SlotItems[SlotIndex].IsNone())
		{
			return SlotIndex;
		}
		if (FirstOfType == INDEX_NONE)
		{
			FirstOfType = SlotIndex;
		}
	}
	return FirstOfType;
}
