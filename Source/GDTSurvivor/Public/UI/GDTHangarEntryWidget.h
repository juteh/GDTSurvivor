#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "CommonUserWidget.h"
#include "GDTHangarEntryWidget.generated.h"

class UGDTHangarEntry;
class UGDTHangarWidget;
class UImage;
class UTextBlock;

/**
 * Parent class of WBP_HangarEntry, one row of a hangar list (UGDTHangarWidget). Shows a UGDTHangarEntry.
 * Accept (Enter, Space, gamepad) or a left click selects it (buy / mount / unmount), a right click sells it.
 * Like UGDTButton: hovering moves the focus here, the focused row shows FocusFrame and its description
 * appears in the hangar's DescriptionText.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTHangarEntryWidget : public UCommonUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	// Shows the entry's current values (the hangar updates its entries in place on every change).
	void UpdateDisplay();

	const UGDTHangarEntry* GetEntry() const { return Entry; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

	UPROPERTY(BlueprintReadOnly, Category = "Hangar", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(BlueprintReadOnly, Category = "Hangar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Hangar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	// Shop: price. Storage: ×count. Slot: slot label.
	UPROPERTY(BlueprintReadOnly, Category = "Hangar", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InfoText;

	// Visible while Select does nothing (too expensive, empty slot).
	UPROPERTY(BlueprintReadOnly, Category = "Hangar", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> DimOverlay;

	// Visible while the row has focus.
	UPROPERTY(BlueprintReadOnly, Category = "Hangar", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> FocusFrame;

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText EmptySlotText = NSLOCTEXT("GDTHangar", "EmptySlot", "— empty —");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText PriceFormat = NSLOCTEXT("GDTHangar", "PriceFormat", "◆ {Price}");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText CountFormat = NSLOCTEXT("GDTHangar", "CountFormat", "×{Count}");

	UPROPERTY(EditAnywhere, Category = "Hangar|Text")
	FText LevelFormat = NSLOCTEXT("GDTHangar", "LevelFormat", "L{Level}");

private:
	void SetFocusFrameVisible(bool bVisible);

	UPROPERTY()
	TObjectPtr<const UGDTHangarEntry> Entry;

	TWeakObjectPtr<UGDTHangarWidget> Hangar;
};
