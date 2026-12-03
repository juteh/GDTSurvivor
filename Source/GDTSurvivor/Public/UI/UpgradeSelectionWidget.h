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
 * Parent class of WBP_UpgradeSelection, the shop for permanent upgrades. Creates one RowClass button per upgrade
 * of the upgrade catalog that is sold as permanent (icon, name, level pips, cost or MAX) in UpgradeList; clicking
 * a row buys the next level. Follows UMetaProgressionSubsystem::OnMetaProgressionChanged.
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

	// Gets one RowClass widget per upgrade; children placed in the designer are only a preview.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UPanelWidget> UpgradeList;

	UPROPERTY(EditDefaultsOnly, Category = "Shop")
	TSubclassOf<UGDTUpgradeButton> RowClass;

	// Refunds all permanent upgrades.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> WBP_ButtonBase_Reset;

	UPROPERTY(EditAnywhere, Category = "Shop")
	FText MoneyFormat = NSLOCTEXT("UpgradeSelection", "Money", "{0} CR");

	UPROPERTY(EditAnywhere, Category = "Shop")
	FText CostFormat = NSLOCTEXT("UpgradeSelection", "Cost", "{0} CR");

	UPROPERTY(EditAnywhere, Category = "Shop")
	FText MaxedText = NSLOCTEXT("UpgradeSelection", "Maxed", "MAX");

	UPROPERTY(EditAnywhere, Category = "Shop")
	FLinearColor CostColor = FLinearColor(1.f, 0.462f, 0.063f);

	UPROPERTY(EditAnywhere, Category = "Shop")
	FLinearColor TooExpensiveColor = FLinearColor(1.f, 0.147f, 0.111f);

	UPROPERTY(EditAnywhere, Category = "Shop")
	FLinearColor MaxedColor = FLinearColor(0.111f, 0.578f, 1.f);

private:
	UFUNCTION()
	void Refresh();

	void HandleRowClicked(UGDTUpgradeButton* Row);
	void HandleResetClicked();
	UMetaProgressionSubsystem* GetMetaProgression() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGDTUpgradeButton>> Rows;
};
