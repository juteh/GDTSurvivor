#pragma once

#include "CoreMinimal.h"
#include "UI/GDTButton.h"
#include "GDTOptionRow.generated.h"

class UButton;
class UCommonTextBlock;
class UHorizontalBox;
class UGDTOptionRow;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGDTOptionRowChangedSignature, UGDTOptionRow*, Row);

UENUM()
enum class EGDTOptionRowMode : uint8
{
	// One of a list of texts (e.g. Low / Medium / High). Wraps around at the ends.
	Choice,
	// A number between MinValue and MaxValue in steps of StepSize. Stops at the ends.
	Range,
};

/**
 * Parent class of WBP_OptionRow: one setting as a menu row "Label   < Value >". While the row has focus, Left/Right
 * (arrow keys, D-pad, stick) change the value instead of moving the focus; clicking the row (or Enter / A) picks the
 * next value, and PreviousButton / NextButton do the same for the mouse.
 * Under the value, IndicatorBox shows dots (one per choice) or a segmented bar (range).
 *
 * The menu fills the row (SetOptions / SetRange / SetValue, none of them broadcast) and listens to OnValueChanged,
 * which fires only for changes made by the player.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTOptionRow : public UGDTButton
{
	GENERATED_BODY()

public:
	void SetOptions(const TArray<FText>& InOptions, int32 InSelectedIndex);

	// -1 = none of the options (shows NoOptionText).
	UFUNCTION(BlueprintPure, Category = "Option Row")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	void SetRange(float InMinValue, float InMaxValue);
	void SetValue(float InValue);

	UFUNCTION(BlueprintPure, Category = "Option Row")
	float GetValue() const { return Value; }

	// Next (+1) or previous (-1) choice or step, as if the player changed it.
	UFUNCTION(BlueprintCallable, Category = "Option Row")
	void ChangeValue(int32 Direction);

	UPROPERTY(BlueprintAssignable, Category = "Option Row")
	FGDTOptionRowChangedSignature OnValueChanged;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnClicked() override;
	virtual void NativeOnCurrentTextStyleChanged() override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;
	virtual void HandleFocusReceived() override;
	virtual void HandleFocusLost() override;

	// Shown in ButtonBaseText.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option Row")
	FText Label;

	UPROPERTY(EditAnywhere, Category = "Option Row")
	EGDTOptionRowMode Mode = EGDTOptionRowMode::Choice;

	// Usually filled by the menu at runtime; set here for the designer preview.
	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Choice", EditConditionHides))
	TArray<FText> Options;

	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Choice", EditConditionHides))
	int32 SelectedIndex = 0;

	// Shown while SelectedIndex is not one of the options (e.g. a custom quality).
	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Choice", EditConditionHides))
	FText NoOptionText = NSLOCTEXT("GDTOptionRow", "NoOption", "Custom");

	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	float MinValue = 0.f;

	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	float MaxValue = 1.f;

	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (ClampMin = "0.001", EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	float StepSize = 0.1f;

	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	float Value = 0.5f;

	// The shown number is Value × DisplayMultiplier (e.g. 100 to show a volume of 0.7 as 70).
	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	float DisplayMultiplier = 1.f;

	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (ClampMin = "0", ClampMax = "3", EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	int32 FractionalDigits = 0;

	// Put after the number, e.g. "%".
	UPROPERTY(EditAnywhere, Category = "Option Row", meta = (EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	FText ValueSuffix;

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator", meta = (ClampMin = "1", EditCondition = "Mode == EGDTOptionRowMode::Range", EditConditionHides))
	int32 BarSegments = 10;

	// Height of the bar segments; their width fills the row's value column.
	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	float BarHeight = 4.5f;

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	float BarGap = 2.f;

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	FVector2D DotSize = FVector2D(6.f, 3.f);

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	float SelectedDotWidth = 16.f;

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	float DotGap = 4.5f;

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	FLinearColor IndicatorOnColor = FLinearColor(0.111f, 0.578f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Option Row|Indicator")
	FLinearColor IndicatorOffColor = FLinearColor(1.f, 1.f, 1.f, 0.12f);

	// Color of the arrows; FocusedArrowColor while the row has focus.
	UPROPERTY(EditAnywhere, Category = "Option Row|Arrows")
	FLinearColor ArrowColor = FLinearColor(0.270f, 0.309f, 0.381f);

	UPROPERTY(EditAnywhere, Category = "Option Row|Arrows")
	FLinearColor FocusedArrowColor = FLinearColor(0.111f, 0.578f, 1.f);

	// Uses the same text style as the label.
	UPROPERTY(BlueprintReadOnly, Category = "Option Row", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> ValueText;

	// Should not be focusable, so the focus stays on the row.
	UPROPERTY(BlueprintReadOnly, Category = "Option Row", meta = (BindWidgetOptional))
	TObjectPtr<UButton> PreviousButton;

	UPROPERTY(BlueprintReadOnly, Category = "Option Row", meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextButton;

	// Filled with the dots or bar segments.
	UPROPERTY(BlueprintReadOnly, Category = "Option Row", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> IndicatorBox;

private:
	UFUNCTION()
	void HandlePreviousClicked();

	UFUNCTION()
	void HandleNextClicked();

	void Refresh();
	void RefreshIndicator();
	void RefreshArrows();
	float SnapToStep(float InValue) const;

	bool bRowHasFocus = false;
};
