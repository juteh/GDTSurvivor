#include "UI/GDTResultBoardWidget.h"

#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Game/ShipPlayerController.h"
#include "Game/ShipPlayerState.h"
#include "Minerals/MineralDefinition.h"

void UGDTMineralRowWidget::SetMineral(const UMineralDefinition& Mineral, int32 Count)
{
	if (Swatch)
	{
		Swatch->SetColorAndOpacity(Mineral.Color);
	}
	if (NameText)
	{
		NameText->SetText(Mineral.DisplayName);
	}
	if (CountText)
	{
		CountText->SetText(FText::Format(CountFormat, Count));
	}
	if (ValueText)
	{
		ValueText->SetText(FText::Format(ValueFormat, Count * Mineral.Value));
	}
}

void UGDTResultBoardWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const AShipPlayerState* PlayerState = GetOwningPlayerState<AShipPlayerState>();

	int32 RowCount = 0;
	if (MineralList && PlayerState && MineralRowClass)
	{
		MineralList->ClearChildren();
		for (const FMineralCount& Entry : PlayerState->GetDeliveredMinerals())
		{
			if (!Entry.Mineral || Entry.Count <= 0)
			{
				continue;
			}
			UGDTMineralRowWidget* Row = CreateWidget<UGDTMineralRowWidget>(this, MineralRowClass);
			Row->SetMineral(*Entry.Mineral, Entry.Count);
			MineralList->AddChild(Row);
			++RowCount;
		}
	}

	if (EmptyText)
	{
		EmptyText->SetVisibility(RowCount == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (TotalText)
	{
		TotalText->SetText(FText::Format(TotalFormat, PlayerState ? PlayerState->GetDeliveredMineralValue() : 0));
	}

	const AShipPlayerController* PlayerController = Cast<AShipPlayerController>(GetOwningPlayer());
	if (DeathsText)
	{
		const FText Line = FormatDeathsLine(DeathsFormat, PlayerState ? PlayerState->GetDeaths() : 0,
			PlayerController ? PlayerController->GetRunMalusPercent() : 0);
		DeathsText->SetText(Line);
		DeathsText->SetVisibility(Line.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (PayoutText)
	{
		PayoutText->SetText(FText::Format(PayoutFormat, PlayerController ? PlayerController->GetRunPayout() : 0));
	}
}

FText UGDTResultBoardWidget::FormatDeathsLine(const FText& Format, int32 Deaths, int32 MalusPercent)
{
	return Deaths > 0 ? FText::Format(Format, Deaths, MalusPercent) : FText::GetEmpty();
}
