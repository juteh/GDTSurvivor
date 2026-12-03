#include "UI/GDTSpaceshipMenuWidget.h"

#include "Components/TextBlock.h"
#include "Progression/RunStateSubsystem.h"

void UGDTSpaceshipMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const URunStateSubsystem* RunState = URunStateSubsystem::GetRunState(this);
	if (RunState && RunState->HasRun())
	{
		TextBlock_PlayerName->SetText(FText::FromString(RunState->GetPlayerName()));
	}
}
