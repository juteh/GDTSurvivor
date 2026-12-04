#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UI/GDTHangarEntry.h"
#include "UI/GDTMenuWidget.h"
#include "GDTHangarWidget.generated.h"

class UCommonListView;
class UGDTButton;
class UGDTShipDefinition;
class UMetaProgressionSubsystem;
class UTextBlock;
class UUserWidget;

/**
 * Parent class of WBP_Hangar, opened from the ship menu: Shop (left), Equipped with a ship selector (right),
 * Storage (bottom). The lists are built by GDTBuildHangarLists; every click goes to UMetaProgressionSubsystem,
 * which owns the hangar rules. Refreshes itself on OnMetaProgressionChanged.
 * Spec: Docs/Specs/2026-12-04-hangar-ui-design.md.
 */
UCLASS()
class GDTSURVIVOR_API UGDTHangarWidget : public UGDTMenuWidget
{
	GENERATED_BODY()

public:
	// Rebuilds the three lists, the credits and the ship selector from the hangar.
	void Refresh();

	// Shows a ship of the catalog (index into UGDTEquipmentCatalog::Ships). An owned ship becomes the active ship.
	void ShowShip(int32 CatalogShipIndex);

	// Select on an entry: Shop = buy, Storage = mount on the shown ship, Slot = unmount. Ignores what cannot be done.
	void SelectEntry(const UGDTHangarEntry* Entry);

	// Sell on a Storage entry. Ignores starter copies and other entries.
	void SellEntry(const UGDTHangarEntry* Entry);

	// Buys the shown ship (if not owned and affordable) and makes it active.
	void BuyShownShip();

	const UGDTShipDefinition* GetShownShip() const;
	const FGDTHangarLists& GetLists() const { return Lists; }

	// Description line for an entry: what it is and, if needed, why Select or Sell does nothing.
	FText DescribeEntry(const UGDTHangarEntry& Entry) const;

	// Called by the focused entry widget (Sell acts on it, focus is kept across refreshes).
	void SetFocusedEntry(const UGDTHangarEntry* Entry);

	// Called by an entry widget when it loses focus: Sell then has no target, and refreshes leave the focus alone.
	void HandleEntryFocusLost(const UGDTHangarEntry* Entry);

	// Sell on the focused Storage row (the Sell input action). Nothing if no row has focus.
	void SellFocusedEntry();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnActivated() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonListView> ShopList;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonListView> EquippedList;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCommonListView> StorageList;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> ShipNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTButton> PreviousShipButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTButton> NextShipButton;

	// Shown only for ships that are not owned.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTButton> BuyShipButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MoneyText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BuyShipText;

	UPROPERTY(EditDefaultsOnly, Category = "Hangar|Input", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle SellInputAction;

	UPROPERTY(EditDefaultsOnly, Category = "Hangar|Input", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle PreviousShipInputAction;

	UPROPERTY(EditDefaultsOnly, Category = "Hangar|Input", meta = (RowType = "/Script/CommonUI.CommonInputActionDataBase"))
	FDataTableRowHandle NextShipInputAction;

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText MoneyFormat = NSLOCTEXT("GDTHangar", "MoneyFormat", "◆ {Money}");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText BuyShipFormat = NSLOCTEXT("GDTHangar", "BuyShipFormat", "Buy {Ship}  ◆ {Price}");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText NotEnoughCreditsText = NSLOCTEXT("GDTHangar", "NotEnoughCredits", "Not enough credits.");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText StarterItemText = NSLOCTEXT("GDTHangar", "StarterItem", "Starter item: cannot be sold.");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText NoFittingSlotText = NSLOCTEXT("GDTHangar", "NoFittingSlot", "No fitting slot on this ship.");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText ShipNotOwnedText = NSLOCTEXT("GDTHangar", "ShipNotOwned", "Buy this ship to equip it.");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText FitsFormat = NSLOCTEXT("GDTHangar", "FitsFormat", "Fits: {SlotType}.");

private:
	UMetaProgressionSubsystem* GetMeta() const;
	UFUNCTION()
	void HandleMetaProgressionChanged();
	void ShowPreviousShip();
	void ShowNextShip();
	UCommonListView* GetList(EGDTHangarEntryKind Kind) const;
	const TArray<TObjectPtr<UGDTHangarEntry>>& GetEntries(EGDTHangarEntryKind Kind) const;
	// Puts the focus back on the same list and index after a refresh (the Shop list if that list is empty).
	void RestoreFocus();
	// Sets the list's items if they changed and lets the shown rows show the entries' new values.
	void UpdateList(UCommonListView* List, const TArray<TObjectPtr<UGDTHangarEntry>>& Entries);

	UPROPERTY()
	FGDTHangarLists Lists;

	int32 ShownShipIndex = INDEX_NONE;
	EGDTHangarEntryKind FocusedKind = EGDTHangarEntryKind::ShopItem;
	int32 FocusedIndex = 0;
	TWeakObjectPtr<const UGDTHangarEntry> FocusedEntry;
	// A hangar row has focus (not a button): refreshes keep the focus in the lists.
	bool bFocusInList = false;
	// The hangar was just opened: the next refresh focuses the first Shop row.
	bool bFocusRequested = false;
};
