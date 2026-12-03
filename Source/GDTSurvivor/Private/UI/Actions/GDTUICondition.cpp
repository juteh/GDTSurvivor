#include "UI/Actions/GDTUICondition.h"

#include "Blueprint/UserWidget.h"
#include "Progression/RunStateSubsystem.h"

bool UGDTUICondition_HasRun::IsMet(const UUserWidget& Context) const
{
	const URunStateSubsystem* RunState = URunStateSubsystem::GetRunState(&Context);
	return RunState && RunState->HasRun();
}
