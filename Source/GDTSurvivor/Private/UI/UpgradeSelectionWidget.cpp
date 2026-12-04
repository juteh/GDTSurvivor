#include "UI/UpgradeSelectionWidget.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Progression/MetaProgressionSubsystem.h"

void UUpgradeSelectionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// The permanent upgrade shop is gone (replaced by the hangar); rows placed in the designer are only a preview.
	if (UpgradeList)
	{
		UpgradeList->ClearChildren();
	}
}

void UUpgradeSelectionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMetaProgressionSubsystem* MetaProgression = GetMetaProgression())
	{
		MetaProgression->OnMetaProgressionChanged.AddUniqueDynamic(this, &UUpgradeSelectionWidget::Refresh);
	}
	Refresh();
}

void UUpgradeSelectionWidget::NativeDestruct()
{
	if (UMetaProgressionSubsystem* MetaProgression = GetMetaProgression())
	{
		MetaProgression->OnMetaProgressionChanged.RemoveDynamic(this, &UUpgradeSelectionWidget::Refresh);
	}

	Super::NativeDestruct();
}

void UUpgradeSelectionWidget::Refresh()
{
	const UMetaProgressionSubsystem* MetaProgression = GetMetaProgression();
	if (MetaProgression && MoneyText)
	{
		MoneyText->SetText(FText::Format(MoneyFormat, MetaProgression->GetMoney()));
	}
}

UMetaProgressionSubsystem* UUpgradeSelectionWidget::GetMetaProgression() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
}
