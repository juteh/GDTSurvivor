#pragma once

#include "CoreMinimal.h"
#include "Equipment/GDTEquipmentTypes.h"
#include "UObject/Object.h"
#include "GDTHangarEntry.generated.h"

class UGDTEquipmentCatalog;
class UGDTItemDefinition;
class UGDTShipDefinition;
struct FGDTHangarState;

UENUM()
enum class EGDTHangarEntryKind : uint8
{
	ShopItem,
	StorageItem,
	Slot
};

/**
 * One row of the hangar screen (UGDTHangarWidget): what WBP_HangarEntry shows. Built by GDTBuildHangarLists from
 * the hangar state; holds no rules of its own.
 */
UCLASS()
class GDTSURVIVOR_API UGDTHangarEntry : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	EGDTHangarEntryKind Kind = EGDTHangarEntryKind::ShopItem;

	// Null for an empty slot.
	UPROPERTY()
	TObjectPtr<const UGDTItemDefinition> Item;

	// Slots only.
	UPROPERTY()
	int32 SlotIndex = INDEX_NONE;

	UPROPERTY()
	EGDTSlotType SlotType = EGDTSlotType::Module;

	// Storage: free copies.
	UPROPERTY()
	int32 Count = 0;

	// Shop: item price.
	UPROPERTY()
	int32 Price = 0;

	UPROPERTY()
	bool bAffordable = false;

	UPROPERTY()
	bool bSellable = false;

	// Select does something (buy, mount, unmount). Not selectable entries still take focus for their description.
	UPROPERTY()
	bool bSelectable = false;

	// Slots: e.g. "Primary weapon 2".
	UPROPERTY()
	FText Label;
};

USTRUCT()
struct FGDTHangarLists
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<UGDTHangarEntry>> Shop;

	UPROPERTY()
	TArray<TObjectPtr<UGDTHangarEntry>> Storage;

	UPROPERTY()
	TArray<TObjectPtr<UGDTHangarEntry>> Equipped;
};

// Fills the three hangar lists, reusing the entry objects already in Out (same item / slot index): Shop = every catalog item; Storage = owned items with free copies;
// Equipped = the slots of ShownShip (empty and not selectable when the ship is not owned).
GDTSURVIVOR_API void GDTBuildHangarLists(const FGDTHangarState& State, const UGDTEquipmentCatalog& Catalog,
	const UGDTShipDefinition& ShownShip, UObject* Outer, FGDTHangarLists& Out);

// "Primary weapon", "Secondary weapon", "Shield", "Armor", "Engine", "Module".
GDTSURVIVOR_API FText GDTGetSlotTypeName(EGDTSlotType SlotType);
