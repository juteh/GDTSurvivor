#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Equipment/GDTEquipmentTypes.h"
#include "Ship/ShipStatsComponent.h"
#include "UpgradeDefinition.generated.h"

class UGDTItemDefinition;
class UTexture2D;

// What one stack of an upgrade does to one ship stat: (value + Additive) * Multiplier.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FUpgradeEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	EShipStat Stat = EShipStat::MaxHealth;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	float Additive = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	float Multiplier = 1.f;
};

/**
 * One level-up choice. It changes ship stats (Effects) and/or, if bound to an item family, the weapons of
 * that family (WeaponEffects). A bound upgrade is only offered while an item of its family is mounted.
 * Adding a new upgrade = creating one of these assets and listing it in the upgrade catalog.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UUpgradeDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Stable id used in save games. Never change it once players have saves.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade")
	FName UpgradeId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade")
	TObjectPtr<UTexture2D> Icon;

	// Applied once per stack.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade")
	TArray<FUpgradeEffect> Effects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade", meta = (ClampMin = "1"))
	int32 MaxLevelUpStacks = 10;

	// None = always offered. Else only offered while an item with this ItemFamily is mounted (e.g. "Laser").
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade|Equipment")
	FName RequiredItemFamily;

	// Applied once per stack to every mounted weapon of RequiredItemFamily.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Upgrade|Equipment", meta = (EditCondition = "RequiredItemFamily != None"))
	TArray<FGDTWeaponEffect> WeaponEffects;

	// Modifiers for the given number of stacks, tagged with Source.
	void AppendModifiers(int32 Stacks, FName Source, TArray<FShipStatModifier>& OutModifiers) const;

	// Not bound to a family, or an item of its family is among MountedItems.
	static bool IsAvailableFor(const UUpgradeDefinition& Upgrade, const TArray<const UGDTItemDefinition*>& MountedItems);
};
