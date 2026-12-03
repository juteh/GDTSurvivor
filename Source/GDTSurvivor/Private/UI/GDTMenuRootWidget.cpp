#include "UI/GDTMenuRootWidget.h"

#include "Widgets/CommonActivatableWidgetContainer.h"

UCommonActivatableWidget* UGDTMenuRootWidget::PushMenu(TSubclassOf<UCommonActivatableWidget> MenuClass, EGDTMenuLayer Layer)
{
	UCommonActivatableWidgetStack* Stack = FindStack(Layer);
	if (!MenuClass || !Stack)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: cannot push %s, stack for layer %d not found."),
			*GetName(), *GetNameSafe(MenuClass), static_cast<int32>(Layer));
		return nullptr;
	}

	return Stack->AddWidget(MenuClass);
}

void UGDTMenuRootWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Construct runs again whenever the screen is re-added to the viewport: push the first menu only once.
	const UCommonActivatableWidgetStack* Stack = FindStack(EGDTMenuLayer::Menu);
	if (!InitialMenu.IsNull() && Stack && Stack->GetNumWidgets() == 0)
	{
		PushMenu(InitialMenu.LoadSynchronous(), EGDTMenuLayer::Menu);
	}
}

UCommonActivatableWidgetStack* UGDTMenuRootWidget::FindStack(EGDTMenuLayer Layer) const
{
	const FName StackName = Layer == EGDTMenuLayer::Overlay ? OverlayStackName : MenuStackName;
	return Cast<UCommonActivatableWidgetStack>(GetWidgetFromName(StackName));
}
