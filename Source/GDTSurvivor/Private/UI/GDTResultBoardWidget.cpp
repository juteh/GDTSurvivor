#include "UI/GDTResultBoardWidget.h"

#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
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
}
