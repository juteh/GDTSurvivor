#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "LevelUpSelectionWidget.generated.h"

class UCommonButtonBase;
class UGDTUpgradeButton;
class UPanelWidget;
class UTextBlock;
class UUpgradeDefinition;

/**
 * Parent class of WBP_LevelUpSelection. Rolls up to OptionCount level-up options from the owning player's state,
 * shows each as an OptionClass card (icon, name, description, stacks with the new one marked) in OptionBox and
 * adds the chosen one to the player state (the ship's stats follow from there). Closing and resuming the game is
 * done by the owning AShipPlayerController.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API ULevelUpSelectionWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	// Gets one OptionClass card per option; children placed in the designer are only a preview.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UPanelWidget> OptionBox;

	UPROPERTY(EditDefaultsOnly, Category = "Level Up")
	TSubclassOf<UGDTUpgradeButton> OptionClass;

	UPROPERTY(EditDefaultsOnly, Category = "Level Up", meta = (ClampMin = "1"))
	int32 OptionCount = 3;

	// Shows the new level with LevelFormat.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	UPROPERTY(EditAnywhere, Category = "Level Up")
	FText LevelFormat = NSLOCTEXT("LevelUpSelection", "Level", "LEVEL {0}");

	UPROPERTY(EditAnywhere, Category = "Level Up")
	FLinearColor InfoColor = FLinearColor(0.270f, 0.309f, 0.381f);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> WBP_ButtonBase_Skip;

private:
	void HandleOptionClicked(int32 OptionIndex);
	void HandleSkipClicked();
	void FinishSelection();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGDTUpgradeButton>> OptionButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUpgradeDefinition>> Options;
};
