#include "UI/GDTPauseScreenWidget.h"

#include "Game/ShipPlayerController.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UGDTPauseScreenWidget::NativeConstruct()
{
	// Bound before the base class pushes the first menu.
	if (UCommonActivatableWidgetStack* Stack = FindStack(EGDTMenuLayer::Menu))
	{
		Stack->OnDisplayedWidgetChanged().AddUObject(this, &UGDTPauseScreenWidget::HandleDisplayedMenuChanged);
	}

	Super::NativeConstruct();
}

void UGDTPauseScreenWidget::NativeDestruct()
{
	if (UCommonActivatableWidgetStack* Stack = FindStack(EGDTMenuLayer::Menu))
	{
		Stack->OnDisplayedWidgetChanged().RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UGDTPauseScreenWidget::HandleDisplayedMenuChanged(UCommonActivatableWidget* Menu)
{
	if (Menu)
	{
		return;
	}

	if (AShipPlayerController* PlayerController = Cast<AShipPlayerController>(GetOwningPlayer()))
	{
		PlayerController->ClosePauseMenu();
	}
}
