#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/GDTMenuWidget.h"
#include "GDTResultBoardWidget.generated.h"

class UImage;
class UMineralDefinition;
class UPanelWidget;
class UTextBlock;

/** Parent class of WBP_ResultMineralRow: one delivered mineral type on the result board. */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTMineralRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetMineral(const UMineralDefinition& Mineral, int32 Count);

protected:
	// Tinted with the mineral's color.
	UPROPERTY(BlueprintReadOnly, Category = "Mineral", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Swatch;

	UPROPERTY(BlueprintReadOnly, Category = "Mineral", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Mineral", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountText;

	// Count × value of one piece.
	UPROPERTY(BlueprintReadOnly, Category = "Mineral", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ValueText;

	UPROPERTY(EditAnywhere, Category = "Mineral")
	FText CountFormat = NSLOCTEXT("GDTResultBoard", "Count", "x {0}");

	UPROPERTY(EditAnywhere, Category = "Mineral")
	FText ValueFormat = NSLOCTEXT("GDTResultBoard", "Value", "{0} CR");
};

/**
 * Parent class of WBP_ResultBoard, shown at the end of every run: one row per delivered mineral type (from the
 * owning player's AShipPlayerState) and the total value. The Back button carries its own UI action.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTResultBoardWidget : public UGDTMenuWidget
{
	GENERATED_BODY()

public:
	// Empty without deaths (the line is hidden then).
	static FText FormatDeathsLine(const FText& Format, int32 Deaths, int32 MalusPercent);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Result", meta = (BindWidget))
	TObjectPtr<UPanelWidget> MineralList;

	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSubclassOf<UGDTMineralRowWidget> MineralRowClass;

	// Shown instead of the rows when nothing was delivered.
	UPROPERTY(BlueprintReadOnly, Category = "Result", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptyText;

	UPROPERTY(BlueprintReadOnly, Category = "Result", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TotalText;

	UPROPERTY(EditAnywhere, Category = "Result")
	FText TotalFormat = NSLOCTEXT("GDTResultBoard", "Total", "{0} CR");

	// Deaths of this run and the payout malus they cost. Hidden without deaths.
	UPROPERTY(BlueprintReadOnly, Category = "Result", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DeathsText;

	UPROPERTY(EditAnywhere, Category = "Result")
	FText DeathsFormat = NSLOCTEXT("GDTResultBoard", "Deaths", "{0} deaths: -{1} %");

	// Money credited to the hangar: total value minus the death malus.
	UPROPERTY(BlueprintReadOnly, Category = "Result", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PayoutText;

	UPROPERTY(EditAnywhere, Category = "Result")
	FText PayoutFormat = NSLOCTEXT("GDTResultBoard", "Payout", "Payout {0} CR");
};
