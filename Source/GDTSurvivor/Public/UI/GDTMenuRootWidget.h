#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonUserWidget.h"
#include "GDTMenuRootWidget.generated.h"

class UCommonActivatableWidgetStack;

UENUM(BlueprintType)
enum class EGDTMenuLayer : uint8
{
	// The normal menu stack.
	Menu,
	// Popups above the menus, e.g. warnings.
	Overlay,
};

/**
 * Parent class of a menu screen (WBP_MainMenuStack, WBP_SpaceshipMenuStack, WBP_UpgradeSelectionStack): holds the
 * CommonUI stacks the menus are pushed onto. The menu player controller shows exactly one screen at a time
 * (AGDTMenuPlayerController::SwitchMenuWidget).
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTMenuRootWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Menu")
	UCommonActivatableWidget* PushMenu(TSubclassOf<UCommonActivatableWidget> MenuClass, EGDTMenuLayer Layer = EGDTMenuLayer::Menu);

	// Asked by "New Game" when a run is saved. Implemented in Blueprint until the warning moves to C++.
	UFUNCTION(BlueprintImplementableEvent, Category = "Menu")
	void ShowNewGameWarning();

protected:
	virtual void NativeConstruct() override;

	// Pushed onto the menu stack when the screen is created. Empty = the Blueprint pushes it itself.
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSoftClassPtr<UCommonActivatableWidget> InitialMenu;

	// Names of the stack widgets in the designer.
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	FName MenuStackName = TEXT("MenuStack");

	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	FName OverlayStackName = TEXT("WarningStack");

private:
	UCommonActivatableWidgetStack* FindStack(EGDTMenuLayer Layer) const;
};
