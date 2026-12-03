#include "UI/LevelUpSelectionWidget.h"

#include "CommonButtonBase.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Game/ShipPlayerController.h"
#include "Game/ShipPlayerState.h"
#include "UI/GDTUpgradeButton.h"
#include "Upgrades/UpgradeDefinition.h"

void ULevelUpSelectionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (WBP_ButtonBase_Skip)
	{
		WBP_ButtonBase_Skip->OnClicked().AddUObject(this, &ULevelUpSelectionWidget::HandleSkipClicked);
	}
}

void ULevelUpSelectionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const AShipPlayerState* PlayerState = GetOwningPlayerState<AShipPlayerState>();

	Options.Reset();
	OptionButtons.Reset();
	if (OptionBox)
	{
		OptionBox->ClearChildren();
	}
	if (PlayerState)
	{
		Options.Append(PlayerState->GetLevelUpOptions(OptionCount));
	}

	if (LevelText && PlayerState)
	{
		LevelText->SetText(FText::Format(LevelFormat, PlayerState->GetPlayerLevel()));
	}

	for (int32 Index = 0; Index < Options.Num() && OptionBox && OptionClass; ++Index)
	{
		const UUpgradeDefinition* Upgrade = Options[Index];
		UGDTUpgradeButton* Button = CreateWidget<UGDTUpgradeButton>(this, OptionClass);
		Button->SetUpgrade(Upgrade, PlayerState->GetUpgradeStackCount(Upgrade), Upgrade->MaxLevelUpStacks, true);
		Button->SetInfo(Upgrade->Description, InfoColor);
		Button->OnClicked().AddWeakLambda(this, [this, Index]() { HandleOptionClicked(Index); });
		OptionBox->AddChild(Button);
		OptionButtons.Add(Button);
	}

	// Shown directly in the viewport (not in a stack): give the first card the focus here.
	if (UWidget* FocusTarget = GetDesiredFocusTarget())
	{
		FocusTarget->SetFocus();
	}
}

UWidget* ULevelUpSelectionWidget::NativeGetDesiredFocusTarget() const
{
	if (!OptionButtons.IsEmpty())
	{
		return OptionButtons[0];
	}
	return WBP_ButtonBase_Skip ? WBP_ButtonBase_Skip.Get() : Super::NativeGetDesiredFocusTarget();
}

void ULevelUpSelectionWidget::HandleOptionClicked(int32 OptionIndex)
{
	AShipPlayerState* PlayerState = GetOwningPlayerState<AShipPlayerState>();
	if (PlayerState && Options.IsValidIndex(OptionIndex))
	{
		PlayerState->AddUpgradeStack(Options[OptionIndex]);
	}
	FinishSelection();
}

void ULevelUpSelectionWidget::HandleSkipClicked()
{
	FinishSelection();
}

void ULevelUpSelectionWidget::FinishSelection()
{
	if (AShipPlayerController* PlayerController = GetOwningPlayer<AShipPlayerController>())
	{
		PlayerController->CloseLevelUpSelection();
	}
}
