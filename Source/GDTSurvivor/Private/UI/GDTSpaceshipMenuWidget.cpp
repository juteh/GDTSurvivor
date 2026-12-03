#include "UI/GDTSpaceshipMenuWidget.h"

#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "Progression/RunStateSubsystem.h"

void UGDTSpaceshipMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const URunStateSubsystem* RunState = URunStateSubsystem::GetRunState(this);
	if (RunState && RunState->HasRun())
	{
		TextBlock_PlayerName->SetText(FText::FromString(RunState->GetPlayerName()));
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UMetaProgressionSubsystem* MetaProgression = GameInstance ? GameInstance->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
	if (MetaProgression && CreditsText)
	{
		CreditsText->SetText(FText::Format(CreditsFormat, MetaProgression->GetMoney()));
	}
	if (MetaProgression && UpgradesText)
	{
		UpgradesText->SetText(FText::AsNumber(MetaProgression->GetBoughtUpgradeLevels()));
	}
}
