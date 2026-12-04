#include "UI/Actions/GDTUICondition.h"

#include "Blueprint/UserWidget.h"
#include "Progression/RunStateSubsystem.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "Engine/GameInstance.h"

bool UGDTUICondition_HasRun::IsMet(const UUserWidget& Context) const
{
	const URunStateSubsystem* RunState = URunStateSubsystem::GetRunState(&Context);
	return RunState && RunState->HasRun();
}

bool UGDTUICondition_CanLaunch::IsMet(const UUserWidget& Context) const
{
	const UGameInstance* GameInstance = Context.GetGameInstance();
	const UMetaProgressionSubsystem* Meta = GameInstance ? GameInstance->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
	return GetDefault<UGDTUICondition_HasRun>()->IsMet(Context) && Meta && Meta->CanStartRun();
}
