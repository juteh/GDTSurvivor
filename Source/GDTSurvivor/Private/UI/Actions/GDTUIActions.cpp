#include "UI/Actions/GDTUIActions.h"

#include "CommonActivatableWidget.h"
#include "Game/GDTMenuPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Progression/RunStateSubsystem.h"
#include "UI/GDTMenuWidget.h"

void UGDTUIAction_OpenLevel::Execute(UGDTMenuWidget& Menu) const
{
	if (bGameInputOnly)
	{
		if (APlayerController* PlayerController = Menu.GetOwningPlayer())
		{
			PlayerController->SetInputMode(FInputModeGameOnly());
		}
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(&Menu, Level);
}

void UGDTUIAction_ShowMenu::Execute(UGDTMenuWidget& Menu) const
{
	if (UGDTMenuRootWidget* Root = Menu.GetMenuRoot())
	{
		Root->PushMenu(MenuClass.LoadSynchronous(), Layer);
	}
}

void UGDTUIAction_SwitchScreen::Execute(UGDTMenuWidget& Menu) const
{
	if (AGDTMenuPlayerController* PlayerController = Cast<AGDTMenuPlayerController>(Menu.GetOwningPlayer()))
	{
		PlayerController->SwitchMenuWidget(ScreenClass.LoadSynchronous());
	}
}

void UGDTUIAction_CloseMenu::Execute(UGDTMenuWidget& Menu) const
{
	Menu.DeactivateWidget();
}

void UGDTUIAction_QuitGame::Execute(UGDTMenuWidget& Menu) const
{
	UKismetSystemLibrary::QuitGame(&Menu, Menu.GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UGDTUIAction_NewGame::Execute(UGDTMenuWidget& Menu) const
{
	URunStateSubsystem* RunState = URunStateSubsystem::GetRunState(&Menu);
	if (!RunState)
	{
		return;
	}

	if (RunState->HasRun())
	{
		if (UGDTMenuRootWidget* Root = Menu.GetMenuRoot())
		{
			Root->ShowNewGameWarning();
		}
		return;
	}

	RunState->StartNewRun();
	UGameplayStatics::OpenLevelBySoftObjectPtr(&Menu, StartLevel);
}
