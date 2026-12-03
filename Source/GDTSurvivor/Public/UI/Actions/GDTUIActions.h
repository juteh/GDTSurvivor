#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "UI/Actions/GDTUIAction.h"
#include "UI/GDTMenuRootWidget.h"
#include "GDTUIActions.generated.h"

class UUserWidget;

/** Opens a map. */
UCLASS(DisplayName = "Open Level")
class GDTSURVIVOR_API UGDTUIAction_OpenLevel : public UGDTUIAction
{
	GENERATED_BODY()

public:
	virtual void Execute(UGDTMenuWidget& Menu) const override;

	UPROPERTY(EditAnywhere, Category = "Action")
	TSoftObjectPtr<UWorld> Level;

	// Switches input to the game before the map loads (for maps you fly in, not for menu maps).
	UPROPERTY(EditAnywhere, Category = "Action")
	bool bGameInputOnly = false;
};

/** Puts a menu on top of the current menu screen's stack (e.g. settings, manual). Close it with "Close Menu". */
UCLASS(DisplayName = "Show Menu")
class GDTSURVIVOR_API UGDTUIAction_ShowMenu : public UGDTUIAction
{
	GENERATED_BODY()

public:
	virtual void Execute(UGDTMenuWidget& Menu) const override;

	UPROPERTY(EditAnywhere, Category = "Action")
	TSoftClassPtr<UCommonActivatableWidget> MenuClass;

	UPROPERTY(EditAnywhere, Category = "Action")
	EGDTMenuLayer Layer = EGDTMenuLayer::Menu;
};

/** Replaces the whole menu screen (e.g. ship menu → upgrade shop, main menu → highscores). */
UCLASS(DisplayName = "Switch Screen")
class GDTSURVIVOR_API UGDTUIAction_SwitchScreen : public UGDTUIAction
{
	GENERATED_BODY()

public:
	virtual void Execute(UGDTMenuWidget& Menu) const override;

	UPROPERTY(EditAnywhere, Category = "Action")
	TSoftClassPtr<UUserWidget> ScreenClass;
};

/** Closes the menu that contains the button and returns to the menu below it on the stack. */
UCLASS(DisplayName = "Close Menu")
class GDTSURVIVOR_API UGDTUIAction_CloseMenu : public UGDTUIAction
{
	GENERATED_BODY()

public:
	virtual void Execute(UGDTMenuWidget& Menu) const override;
};

/** Quits the game. */
UCLASS(DisplayName = "Quit Game")
class GDTSURVIVOR_API UGDTUIAction_QuitGame : public UGDTUIAction
{
	GENERATED_BODY()

public:
	virtual void Execute(UGDTMenuWidget& Menu) const override;
};

/**
 * Starts a new run. Without a saved run it starts right away and opens StartLevel; with a saved run the
 * menu screen first asks whether to overwrite it (UGDTMenuRootWidget::ShowNewGameWarning).
 */
UCLASS(DisplayName = "New Game")
class GDTSURVIVOR_API UGDTUIAction_NewGame : public UGDTUIAction
{
	GENERATED_BODY()

public:
	virtual void Execute(UGDTMenuWidget& Menu) const override;

	UPROPERTY(EditAnywhere, Category = "Action")
	TSoftObjectPtr<UWorld> StartLevel;
};
