#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Progression/GDTHangarState.h"
#include "MetaProgressionSubsystem.generated.h"

class UGDTEquipmentCatalog;
class UGDTItemDefinition;
class UGDTShipDefinition;
class UMetaProgressionSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetaProgressionChanged);

/**
 * Owns the persistent meta progression, the hangar: money, owned items, owned ships with their
 * loadouts and the active ship (FGDTHangarState). Saves every change to the "metaprogression" slot
 * and broadcasts OnMetaProgressionChanged. Lives as long as the game instance, so the hangar menu
 * and every level read the same data.
 *
 * The active loadout is sent to the server by AShipPlayerController when a level starts.
 */
UCLASS()
class GDTSURVIVOR_API UMetaProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// Saves with another version are replaced by a new game.
	static constexpr int32 CurrentSaveVersion = 2;

	// Money

	UFUNCTION(BlueprintPure, Category = "MetaProgression")
	int32 GetMoney() const;

	UFUNCTION(BlueprintCallable, Category = "MetaProgression")
	void AddMoney(int32 Amount);

	// Items

	UFUNCTION(BlueprintPure, Category = "MetaProgression|Items")
	int32 GetOwnedCount(const UGDTItemDefinition* Item) const;

	// Owned copies that are not mounted in any ship.
	UFUNCTION(BlueprintPure, Category = "MetaProgression|Items")
	int32 GetFreeCount(const UGDTItemDefinition* Item) const;

	// Free copies that are not part of the starter set.
	UFUNCTION(BlueprintPure, Category = "MetaProgression|Items")
	int32 GetSellableCount(const UGDTItemDefinition* Item) const;

	// All owned item copies together, mounted ones included.
	UFUNCTION(BlueprintPure, Category = "MetaProgression|Items")
	int32 GetTotalOwnedItems() const;

	UFUNCTION(BlueprintPure, Category = "MetaProgression|Items")
	bool CanBuyItem(const UGDTItemDefinition* Item) const;

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Items")
	bool BuyItem(const UGDTItemDefinition* Item);

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Items")
	bool SellItem(const UGDTItemDefinition* Item);

	// Ships

	UFUNCTION(BlueprintPure, Category = "MetaProgression|Ships")
	bool OwnsShip(const UGDTShipDefinition* Ship) const;

	UFUNCTION(BlueprintPure, Category = "MetaProgression|Ships")
	bool CanBuyShip(const UGDTShipDefinition* Ship) const;

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Ships")
	bool BuyShip(const UGDTShipDefinition* Ship);

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Ships")
	bool SellShip(const UGDTShipDefinition* Ship);

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Ships")
	bool SetActiveShip(const UGDTShipDefinition* Ship);

	UFUNCTION(BlueprintPure, Category = "MetaProgression|Ships")
	const UGDTShipDefinition* GetActiveShip() const;

	// Loadouts

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Loadout")
	bool MountItem(FName ShipId, int32 SlotIndex, const UGDTItemDefinition* Item);

	UFUNCTION(BlueprintCallable, Category = "MetaProgression|Loadout")
	bool UnmountItem(FName ShipId, int32 SlotIndex);

	// Empty loadout if the ship is not owned.
	UFUNCTION(BlueprintPure, Category = "MetaProgression|Loadout")
	FGDTShipLoadout GetLoadout(FName ShipId) const;

	UFUNCTION(BlueprintPure, Category = "MetaProgression|Loadout")
	FGDTShipLoadout GetActiveLoadout() const;

	// The active ship has at least one weapon.
	UFUNCTION(BlueprintPure, Category = "MetaProgression|Loadout")
	bool CanStartRun() const;

	const FGDTHangarState& GetHangar() const;

	// Broadcast after any change (money, items, ships, loadouts).
	UPROPERTY(BlueprintAssignable, Category = "MetaProgression")
	FOnMetaProgressionChanged OnMetaProgressionChanged;

private:
	void Save();

	// Saves and broadcasts if bChanged; returns bChanged.
	bool HandleChanged(bool bChanged = true);

	static const UGDTEquipmentCatalog* GetCatalog();

	static float GetRefundFraction();

	UPROPERTY()
	TObjectPtr<UMetaProgressionSaveGame> SaveGame;

	static const FString SaveSlotName;
};
