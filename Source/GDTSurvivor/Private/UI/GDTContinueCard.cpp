#include "UI/GDTContinueCard.h"

#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Equipment/GDTShipDefinition.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "Progression/RunStateSubsystem.h"

void UGDTContinueCard::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMetaProgressionSubsystem* MetaProgression = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>() : nullptr)
	{
		MetaProgression->OnMetaProgressionChanged.AddUniqueDynamic(this, &UGDTContinueCard::HandleMetaProgressionChanged);
	}
	Refresh();
}

void UGDTContinueCard::NativeDestruct()
{
	if (UMetaProgressionSubsystem* MetaProgression = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>() : nullptr)
	{
		MetaProgression->OnMetaProgressionChanged.RemoveDynamic(this, &UGDTContinueCard::HandleMetaProgressionChanged);
	}

	Super::NativeDestruct();
}

void UGDTContinueCard::HandleMetaProgressionChanged()
{
	Refresh();
}

void UGDTContinueCard::Refresh()
{
	// No game instance in the widget designer: keep the texts as designed.
	if (!GetGameInstance())
	{
		return;
	}

	const URunStateSubsystem* RunState = URunStateSubsystem::GetRunState(this);
	const bool bHasRun = RunState && RunState->HasRun();
	SetVisibility(bHasRun ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bHasRun)
	{
		return;
	}

	if (PilotNameText)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Name"), FText::FromString(RunState->GetPlayerName()));
		PilotNameText->SetText(FText::Format(PilotNameFormat, Args));
	}

	const UMetaProgressionSubsystem* MetaProgression = GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>();
	if (MoneyText && MetaProgression)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Money"), FText::AsNumber(MetaProgression->GetMoney()));
		MoneyText->SetText(FText::Format(MoneyFormat, Args));
	}
	if (UpgradeCountText && MetaProgression)
	{
		FFormatNamedArguments Args;
		const UGDTShipDefinition* Ship = MetaProgression->GetActiveShip();
		Args.Add(TEXT("Ship"), Ship ? Ship->DisplayName : FText::GetEmpty());
		Args.Add(TEXT("Count"), FText::AsNumber(MetaProgression->GetTotalOwnedItems()));
		UpgradeCountText->SetText(FText::Format(UpgradeCountFormat, Args));
	}
}
