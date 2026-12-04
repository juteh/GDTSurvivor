#pragma once

#include "CoreMinimal.h"
#include "GDTHangarState.generated.h"

class UGDTEquipmentCatalog;
class UGDTItemDefinition;
class UGDTShipDefinition;

// What is mounted in one ship. SlotItems[i] belongs to the ship definition's Slots[i]; NAME_None = empty.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTShipLoadout
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hangar")
	FName ShipId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Hangar")
	TArray<FName> SlotItems;

	bool operator==(const FGDTShipLoadout& Other) const { return ShipId == Other.ShipId && SlotItems == Other.SlotItems; }
};

/**
 * Everything the player owns in the hangar: money, items, ships and their loadouts, the active ship.
 * Pure data + rules (no saving, no events), so the rules can be tested. Owned and saved by
 * UMetaProgressionSubsystem.
 */
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTHangarState
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	int32 Money = 0;

	// All owned copies per item id, mounted ones included.
	UPROPERTY(SaveGame)
	TMap<FName, int32> OwnedItems;

	// One entry per owned ship.
	UPROPERTY(SaveGame)
	TArray<FGDTShipLoadout> Ships;

	UPROPERTY(SaveGame)
	FName ActiveShipId;

	// Starting money, the starter ship (active) with the starter items mounted in the first fitting slots.
	static FGDTHangarState MakeNew(const UGDTEquipmentCatalog& Catalog);

	// The ship exists, has one entry per slot, and every mounted item exists and fits its slot.
	// Ownership is not checked (the server cannot see the client's save).
	static bool IsValidLoadout(const FGDTShipLoadout& Loadout, const UGDTEquipmentCatalog& Catalog);

	int32 GetOwnedCount(FName ItemId) const;
	int32 GetMountedCount(FName ItemId) const;
	int32 GetFreeCount(FName ItemId) const;

	// Free copies minus the starter copies (those cannot be sold).
	int32 GetSellableCount(const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog) const;

	bool BuyItem(const UGDTItemDefinition& Item);
	bool SellItem(const UGDTItemDefinition& Item, float RefundFraction, const UGDTEquipmentCatalog& Catalog);

	bool OwnsShip(FName ShipId) const;

	// False if already owned or too expensive. The new ship has empty slots.
	bool BuyShip(const UGDTShipDefinition& Ship);

	// False for the starter ship. Mounted items go back to storage; the starter ship becomes active if needed.
	bool SellShip(const UGDTShipDefinition& Ship, float RefundFraction, const UGDTEquipmentCatalog& Catalog);

	// Needs a free copy and a slot of the item's type. An item already in the slot goes back to storage.
	bool MountItem(FName ShipId, int32 SlotIndex, const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog);
	bool UnmountItem(FName ShipId, int32 SlotIndex);

	// Slot an item goes into on an owned ship: the first empty slot of its type, else the first slot of its type
	// (MountItem then swaps). INDEX_NONE if the ship is not owned or has no slot of that type.
	int32 FindSlotForItem(FName ShipId, const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog) const;

	bool SetActiveShip(FName ShipId);

	const FGDTShipLoadout* FindLoadout(FName ShipId) const;
	const FGDTShipLoadout* GetActiveLoadout() const { return FindLoadout(ActiveShipId); }

	// The active ship has at least one mounted weapon.
	bool CanStartRun(const UGDTEquipmentCatalog& Catalog) const;

	// Drops ids the catalog does not know (renamed or removed assets) after loading a save.
	void RemoveUnknownIds(const UGDTEquipmentCatalog& Catalog);

private:
	FGDTShipLoadout* FindLoadoutMutable(FName ShipId);

	static int32 GetRefund(int32 Price, float RefundFraction);
};
