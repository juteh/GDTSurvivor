#include "Game/GDTMenuPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"

void AGDTMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController() && MenuWidgetClass)
	{
		ShowMenuWidget(MenuWidgetClass);
	}
}

void AGDTMenuPlayerController::SwitchMenuWidget(TSubclassOf<UUserWidget> WidgetClass)
{
	if (!IsLocalController() || !WidgetClass)
	{
		return;
	}

	// Screens outside the pilot menus (highscore, multiplayer) still add themselves to the viewport,
	// so clear everything, not only MenuWidget.
	UWidgetLayoutLibrary::RemoveAllWidgets(this);
	ShowMenuWidget(WidgetClass);
}

void AGDTMenuPlayerController::ShowMenuWidget(TSubclassOf<UUserWidget> WidgetClass)
{
	MenuWidget = CreateWidget<UUserWidget>(this, WidgetClass);
	MenuWidget->AddToViewport();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(MenuWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}
