#pragma once

#include "CoreMinimal.h"
#include "UI/GDTButton.h"
#include "GDTUpgradeButton.generated.h"

class UHorizontalBox;
class UImage;
class UTextBlock;
class UUpgradeDefinition;

/**
 * Parent class of the buttons that show one upgrade: WBP_ShopUpgradeRow (permanent upgrade shop) and
 * WBP_LevelUpCard (level-up choice). Shows the upgrade's icon (or its first letter), name, a line of info
 * (cost, effect …) and its level as pips. The upgrade's description becomes the button's description.
 * The owning menu fills it and reacts to OnClicked.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTUpgradeButton : public UGDTButton
{
	GENERATED_BODY()

public:
	/**
	 * Shows the upgrade at Level of MaxLevel.
	 * @param bMarkNext Draws the pip of the level this button would add in NextPipColor.
	 */
	void SetUpgrade(const UUpgradeDefinition* InUpgrade, int32 Level, int32 MaxLevel, bool bMarkNext);

	void SetInfo(const FText& Text, const FLinearColor& Color);

	const UUpgradeDefinition* GetUpgrade() const { return Upgrade.Get(); }

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Upgrade", meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage;

	// Shows the first letter of the name when the upgrade has no icon.
	UPROPERTY(BlueprintReadOnly, Category = "Upgrade", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IconLetter;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrade", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrade", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InfoText;

	// Filled with one pip per level.
	UPROPERTY(BlueprintReadOnly, Category = "Upgrade", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> LevelBox;

	// The pips share the box's width; otherwise each is PipSize wide.
	UPROPERTY(EditAnywhere, Category = "Upgrade|Pips")
	bool bFillLevelBox = true;

	UPROPERTY(EditAnywhere, Category = "Upgrade|Pips")
	FVector2D PipSize = FVector2D(18.f, 5.f);

	UPROPERTY(EditAnywhere, Category = "Upgrade|Pips")
	float PipGap = 3.f;

	UPROPERTY(EditAnywhere, Category = "Upgrade|Pips")
	FLinearColor PipOnColor = FLinearColor(0.111f, 0.578f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Upgrade|Pips")
	FLinearColor PipOffColor = FLinearColor(1.f, 1.f, 1.f, 0.12f);

	UPROPERTY(EditAnywhere, Category = "Upgrade|Pips")
	FLinearColor NextPipColor = FLinearColor(1.f, 0.462f, 0.063f);

private:
	TWeakObjectPtr<const UUpgradeDefinition> Upgrade;
};
