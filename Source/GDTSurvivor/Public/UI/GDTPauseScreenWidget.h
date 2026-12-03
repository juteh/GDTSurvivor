#pragma once

#include "CoreMinimal.h"
#include "UI/GDTMenuRootWidget.h"
#include "GDTPauseScreenWidget.generated.h"

class UCommonActivatableWidget;

/**
 * Parent class of WBP_PauseMenuStack: the screen AShipPlayerController shows while the game is paused. The pause
 * menu and the menus it opens (settings, manual) are pushed onto its menu stack. When the last menu closes
 * (Resume, Back), the screen asks the player controller to continue the game.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTPauseScreenWidget : public UGDTMenuRootWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void HandleDisplayedMenuChanged(UCommonActivatableWidget* Menu);
};
