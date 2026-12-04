#pragma once

#include "CoreMinimal.h"
#include "UI/GDTButton.h"
#include "GDTContinueCard.generated.h"

class UTextBlock;

/**
 * Parent class of WBP_ContinueCard: the main menu's "Continue" button as a card that shows the saved run's pilot,
 * the money and the number of bought upgrade levels. Collapsed while there is no run, so the next button gets the
 * focus. The texts are optional; each one is filled from its format.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTContinueCard : public UGDTButton
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Continue Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PilotNameText;

	UPROPERTY(BlueprintReadOnly, Category = "Continue Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MoneyText;

	UPROPERTY(BlueprintReadOnly, Category = "Continue Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> UpgradeCountText;

	// {Name} = the pilot name entered for the run.
	UPROPERTY(EditAnywhere, Category = "Continue Card")
	FText PilotNameFormat = NSLOCTEXT("GDTContinueCard", "PilotNameFormat", "Pilot {Name}");

	// {Money} = the money of the meta progression.
	UPROPERTY(EditAnywhere, Category = "Continue Card")
	FText MoneyFormat = NSLOCTEXT("GDTContinueCard", "MoneyFormat", "{Money} CR");

	// {Ship} = name of the active ship, {Count} = all owned items (mounted ones included).
	UPROPERTY(EditAnywhere, Category = "Continue Card")
	FText UpgradeCountFormat = NSLOCTEXT("GDTContinueCard", "UpgradeCountFormat", "{Ship}");

private:
	UFUNCTION()
	void HandleMetaProgressionChanged();

	void Refresh();
};
