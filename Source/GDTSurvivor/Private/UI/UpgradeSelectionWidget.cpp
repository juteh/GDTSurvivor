#include "UI/UpgradeSelectionWidget.h"

#include "CommonButtonBase.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "UI/GDTUpgradeButton.h"
#include "Upgrades/UpgradeCatalog.h"
#include "Upgrades/UpgradeDefinition.h"

void UUpgradeSelectionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// One row per upgrade sold as permanent, in catalog order.
	const UUpgradeCatalog* Catalog = UUpgradeCatalog::Get();
	if (UpgradeList && Catalog && RowClass)
	{
		UpgradeList->ClearChildren();
		for (const UUpgradeDefinition* Upgrade : Catalog->Upgrades)
		{
			if (!Upgrade || !Upgrade->bSellAsPermanent)
			{
				continue;
			}
			UGDTUpgradeButton* Row = CreateWidget<UGDTUpgradeButton>(this, RowClass);
			Row->SetUpgrade(Upgrade, 0, Upgrade->MaxPermanentLevel, false);
			Row->OnClicked().AddWeakLambda(this, [this, Row]() { HandleRowClicked(Row); });
			UpgradeList->AddChild(Row);
			Rows.Add(Row);
		}
	}

	if (WBP_ButtonBase_Reset)
	{
		WBP_ButtonBase_Reset->OnClicked().AddUObject(this, &UUpgradeSelectionWidget::HandleResetClicked);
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
	if (!MetaProgression)
	{
		return;
	}

	if (MoneyText)
	{
		MoneyText->SetText(FText::Format(MoneyFormat, MetaProgression->GetMoney()));
	}

	for (UGDTUpgradeButton* Row : Rows)
	{
		const UUpgradeDefinition* Upgrade = Row->GetUpgrade();
		if (!Upgrade)
		{
			continue;
		}

		const int32 Level = MetaProgression->GetUpgradeLevel(Upgrade);
		const int32 MaxLevel = Upgrade->MaxPermanentLevel;
		Row->SetUpgrade(Upgrade, Level, MaxLevel, false);

		if (Level >= MaxLevel)
		{
			Row->SetInfo(MaxedText, MaxedColor);
		}
		else
		{
			// Rows stay focusable when the player cannot pay, so they still show their description.
			const FLinearColor Color = MetaProgression->CanBuyUpgrade(Upgrade) ? CostColor : TooExpensiveColor;
			Row->SetInfo(FText::Format(CostFormat, Upgrade->PermanentCost), Color);
		}
	}
}

void UUpgradeSelectionWidget::HandleRowClicked(UGDTUpgradeButton* Row)
{
	UMetaProgressionSubsystem* MetaProgression = GetMetaProgression();
	if (MetaProgression && Row && MetaProgression->CanBuyUpgrade(Row->GetUpgrade()))
	{
		MetaProgression->BuyUpgrade(Row->GetUpgrade());
	}
}

void UUpgradeSelectionWidget::HandleResetClicked()
{
	if (UMetaProgressionSubsystem* MetaProgression = GetMetaProgression())
	{
		MetaProgression->ResetUpgrades();
	}
}

UMetaProgressionSubsystem* UUpgradeSelectionWidget::GetMetaProgression() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
}
