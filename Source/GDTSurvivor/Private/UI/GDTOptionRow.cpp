#include "UI/GDTOptionRow.h"

#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Spacer.h"

void UGDTOptionRow::SetOptions(const TArray<FText>& InOptions, int32 InSelectedIndex)
{
	Mode = EGDTOptionRowMode::Choice;
	Options = InOptions;
	SelectedIndex = Options.IsValidIndex(InSelectedIndex) ? InSelectedIndex : INDEX_NONE;
	Refresh();
}

void UGDTOptionRow::SetRange(float InMinValue, float InMaxValue)
{
	Mode = EGDTOptionRowMode::Range;
	MinValue = InMinValue;
	MaxValue = FMath::Max(InMinValue, InMaxValue);
	Value = SnapToStep(Value);
	Refresh();
}

void UGDTOptionRow::SetValue(float InValue)
{
	Value = SnapToStep(InValue);
	Refresh();
}

void UGDTOptionRow::ChangeValue(int32 Direction)
{
	if (Direction == 0 || !GetIsEnabled())
	{
		return;
	}

	if (Mode == EGDTOptionRowMode::Choice)
	{
		if (Options.IsEmpty())
		{
			return;
		}
		// From "no option" the first step lands on the first or last option.
		const int32 Start = SelectedIndex == INDEX_NONE ? (Direction > 0 ? -1 : 0) : SelectedIndex;
		SelectedIndex = (Start + Direction % Options.Num() + Options.Num()) % Options.Num();
	}
	else
	{
		const float NewValue = SnapToStep(Value + Direction * StepSize);
		if (FMath::IsNearlyEqual(NewValue, Value))
		{
			return;
		}
		Value = NewValue;
	}

	Refresh();
	OnValueChanged.Broadcast(this);
}

void UGDTOptionRow::NativePreConstruct()
{
	Super::NativePreConstruct();

	// Also in the designer, so the row shows its label, value and indicator there.
	Value = SnapToStep(Value);
	Refresh();
	RefreshArrows();
}

void UGDTOptionRow::NativeConstruct()
{
	Super::NativeConstruct();

	if (PreviousButton)
	{
		PreviousButton->OnClicked.AddUniqueDynamic(this, &UGDTOptionRow::HandlePreviousClicked);
	}
	if (NextButton)
	{
		NextButton->OnClicked.AddUniqueDynamic(this, &UGDTOptionRow::HandleNextClicked);
	}
}

void UGDTOptionRow::NativeDestruct()
{
	if (PreviousButton)
	{
		PreviousButton->OnClicked.RemoveDynamic(this, &UGDTOptionRow::HandlePreviousClicked);
	}
	if (NextButton)
	{
		NextButton->OnClicked.RemoveDynamic(this, &UGDTOptionRow::HandleNextClicked);
	}

	Super::NativeDestruct();
}

void UGDTOptionRow::NativeOnClicked()
{
	Super::NativeOnClicked();

	ChangeValue(1);
}

void UGDTOptionRow::NativeOnCurrentTextStyleChanged()
{
	Super::NativeOnCurrentTextStyleChanged();

	// The value looks like the label.
	UCommonTextStyle* TextStyle = GetLabelTextStyle();
	if (ValueText && TextStyle)
	{
		ValueText->SetStyle(TextStyle->GetClass());
	}
}

FNavigationReply UGDTOptionRow::NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();
	if (Direction == EUINavigation::Left || Direction == EUINavigation::Right)
	{
		ChangeValue(Direction == EUINavigation::Right ? 1 : -1);
		return FNavigationReply::Stop();
	}

	return Super::NativeOnNavigation(MyGeometry, InNavigationEvent, InDefaultReply);
}

void UGDTOptionRow::HandleFocusReceived()
{
	Super::HandleFocusReceived();

	bRowHasFocus = true;
	RefreshArrows();
}

void UGDTOptionRow::HandleFocusLost()
{
	Super::HandleFocusLost();

	bRowHasFocus = false;
	RefreshArrows();
}

void UGDTOptionRow::HandlePreviousClicked()
{
	SetFocus();
	ChangeValue(-1);
}

void UGDTOptionRow::HandleNextClicked()
{
	SetFocus();
	ChangeValue(1);
}

void UGDTOptionRow::Refresh()
{
	if (ButtonBaseText)
	{
		ButtonBaseText->SetText(Label);
	}

	if (ValueText)
	{
		if (Mode == EGDTOptionRowMode::Choice)
		{
			ValueText->SetText(Options.IsValidIndex(SelectedIndex) ? Options[SelectedIndex] : NoOptionText);
		}
		else
		{
			FNumberFormattingOptions Format;
			Format.SetMinimumFractionalDigits(FractionalDigits).SetMaximumFractionalDigits(FractionalDigits).SetUseGrouping(false);
			ValueText->SetText(FText::Format(INVTEXT("{0}{1}"), FText::AsNumber(Value * DisplayMultiplier, &Format), ValueSuffix));
		}
	}

	RefreshIndicator();
}

void UGDTOptionRow::RefreshIndicator()
{
	if (!IndicatorBox || !WidgetTree)
	{
		return;
	}

	IndicatorBox->ClearChildren();

	auto AddImage = [this](const FVector2D& Size, const FLinearColor& Color, float RightGap, bool bFill)
	{
		// The size goes into the brush: an empty brush otherwise draws at its default 32 x 32.
		FSlateBrush Brush;
		Brush.ImageSize = Size;
		UImage* Image = WidgetTree->ConstructWidget<UImage>();
		Image->SetBrush(Brush);
		Image->SetColorAndOpacity(Color);
		UHorizontalBoxSlot* ImageSlot = IndicatorBox->AddChildToHorizontalBox(Image);
		ImageSlot->SetPadding(FMargin(0.f, 0.f, RightGap, 0.f));
		ImageSlot->SetVerticalAlignment(VAlign_Center);
		if (bFill)
		{
			ImageSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	};

	if (Mode == EGDTOptionRowMode::Choice)
	{
		// Dots centered: a fill spacer on both sides.
		auto AddSpacer = [this]()
		{
			UHorizontalBoxSlot* SpacerSlot = IndicatorBox->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>());
			SpacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		};

		AddSpacer();
		for (int32 Index = 0; Index < Options.Num(); ++Index)
		{
			const bool bIsSelectedDot = Index == SelectedIndex;
			const FVector2D Size(bIsSelectedDot ? SelectedDotWidth : DotSize.X, DotSize.Y);
			AddImage(Size, bIsSelectedDot ? IndicatorOnColor : IndicatorOffColor, Index + 1 < Options.Num() ? DotGap : 0.f, false);
		}
		AddSpacer();
	}
	else
	{
		const float Range = MaxValue - MinValue;
		const float Fraction = Range > UE_SMALL_NUMBER ? (Value - MinValue) / Range : 0.f;
		const int32 Filled = FMath::RoundToInt(Fraction * BarSegments);
		for (int32 Index = 0; Index < BarSegments; ++Index)
		{
			AddImage(FVector2D(1.f, BarHeight), Index < Filled ? IndicatorOnColor : IndicatorOffColor, Index + 1 < BarSegments ? BarGap : 0.f, true);
		}
	}
}

void UGDTOptionRow::RefreshArrows()
{
	const FLinearColor Color = bRowHasFocus ? FocusedArrowColor : ArrowColor;
	if (PreviousButton)
	{
		PreviousButton->SetColorAndOpacity(Color);
	}
	if (NextButton)
	{
		NextButton->SetColorAndOpacity(Color);
	}
}

float UGDTOptionRow::SnapToStep(float InValue) const
{
	const float Clamped = FMath::Clamp(InValue, MinValue, MaxValue);
	if (StepSize <= UE_SMALL_NUMBER)
	{
		return Clamped;
	}
	return FMath::Clamp(MinValue + FMath::RoundToFloat((Clamped - MinValue) / StepSize) * StepSize, MinValue, MaxValue);
}
