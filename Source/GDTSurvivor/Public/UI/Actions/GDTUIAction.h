#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GDTUIAction.generated.h"

class UGDTMenuWidget;

/**
 * What a menu button does when it is clicked. Picked per button instance in the widget designer
 * (UGDTButton.ClickAction) from the subclasses in GDTUIActions.h, so menus need no click logic in their graphs.
 * New actions are new subclasses; see Docs/Guides/AddingAUIAction.md.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class GDTSURVIVOR_API UGDTUIAction : public UObject
{
	GENERATED_BODY()

public:
	// Runs the action. Menu is the menu that contains the clicked button.
	virtual void Execute(UGDTMenuWidget& Menu) const PURE_VIRTUAL(UGDTUIAction::Execute, );

	// Plays the menu's open animation backwards first and runs the action after the menu's close delay.
	UPROPERTY(EditAnywhere, Category = "Action")
	bool bPlayCloseAnimation = false;
};
