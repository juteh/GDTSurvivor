#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Equipment/GDTEquipmentTypes.h"
#include "Upgrades/UpgradeDefinition.h"
#include "GDTItemDefinition.generated.h"

class UTexture2D;

/**
 * One piece of equipment that can be bought in the hangar and mounted in a ship slot.
 * Every level is its own asset ("Laser Level 2"); all levels share the ItemFamily.
 * Adding equipment: see Docs/Guides/AddingEquipment.md.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UGDTItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Stable id used in save games. Never change it once players have saves.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FName ItemId;

	// Shared by all levels of the same item (e.g. "Laser"). Level-ups bound to an item use it.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FName ItemFamily;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 Level = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 Price = 100;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	EGDTSlotType SlotType = EGDTSlotType::Module;

	// Stat changes while the item is mounted (applied once, source "Equipment").
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TArray<FUpgradeEffect> Effects;

	UFUNCTION(BlueprintPure, Category = "Item")
	bool IsWeapon() const { return SlotType == EGDTSlotType::PrimaryWeapon || SlotType == EGDTSlotType::SecondaryWeapon; }
};
