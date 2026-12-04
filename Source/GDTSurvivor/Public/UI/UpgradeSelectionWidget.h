#pragma once

#include "CoreMinimal.h"
#include "UI/GDTMenuWidget.h"
#include "UpgradeSelectionWidget.generated.h"

class UCommonButtonBase;
class UGDTUpgradeButton;
class UMetaProgressionSubsystem;
class UPanelWidget;
class UTextBlock;

/**
 * Parent class of WBP_UpgradeSelection, the former shop for permanent upgrades. Permanent upgrades are replaced by
 * the hangar (ships and equipment, see Docs/Specs/HangarAndEquipment.md); until the hangar menu replaces this
 * widget it only shows the credits.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UUpgradeSelectionWidget : public UGDTMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Shows the player's credits.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> MoneyText;

	// Emptied at runtime.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UPanelWidget> UpgradeList;

	UPROPERTY(EditDefaultsOnly, Category = "Shop")
	TSubclassOf<UGDTUpgradeButton> RowClass;

	// Unused since the permanent upgrades are gone.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> WBP_ButtonBase_Reset;

	UPROPERTY(EditAnywhere, Category = "Shop")
	FText MoneyFormat = NSLOCTEXT("UpgradeSelection", "Money", "{0} CR");

private:
	UFUNCTION()
	void Refresh();

	UMetaProgressionSubsystem* GetMetaProgression() const;
};
