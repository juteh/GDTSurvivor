#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GDTEquipmentCatalog.generated.h"

class UGDTItemDefinition;
class UGDTShipDefinition;

/**
 * All ships and items the hangar sells, in display order, plus the starter set of a new game.
 * Set in Project Settings > Game > GDTSurvivor > Equipment Catalog.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UGDTEquipmentCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// The catalog from the project settings, or null (with a log error) if none is set.
	static const UGDTEquipmentCatalog* Get();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	TArray<TObjectPtr<UGDTItemDefinition>> Items;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	TArray<TObjectPtr<UGDTShipDefinition>> Ships;

	// Ship of a new game. Cannot be sold.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "New Game")
	TObjectPtr<UGDTShipDefinition> StarterShip;

	// Mounted on the starter ship in a new game. These copies cannot be sold.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "New Game")
	TArray<TObjectPtr<UGDTItemDefinition>> StarterItems;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "New Game", meta = (ClampMin = "0"))
	int32 StartingMoney = 300;

	const UGDTItemDefinition* FindItem(FName ItemId) const;

	const UGDTShipDefinition* FindShip(FName ShipId) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
