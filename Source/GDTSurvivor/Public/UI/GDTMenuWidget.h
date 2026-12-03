#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Containers/Ticker.h"
#include "GDTMenuWidget.generated.h"

class UCommonTextBlock;
class UGDTMenuRootWidget;
class UGDTUIAction;
class UWidgetAnimation;

/**
 * Parent class of the menus whose buttons are UGDTButtons (main menu, settings, ship menu, upgrade shop).
 * Plays the open animation when activated, gives focus to the start focus widget and runs the buttons' actions,
 * optionally after playing the open animation backwards. A menu Blueprint only sets the values below.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTMenuWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	// Called by UGDTButton. Ignored while an earlier action waits for the close animation.
	void RunAction(const UGDTUIAction& Action);

	// The menu screen (stack widget) this menu is shown in, if any.
	UGDTMenuRootWidget* GetMenuRoot() const;

	// Called by the focused UGDTButton with its description. Hides the line when the text is empty.
	void ShowDescription(const FText& Text);

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeDestruct() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	// Name of a widget animation of this menu, played forwards on open and backwards before closing actions.
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	FName OpenAnimationName;

	UPROPERTY(EditDefaultsOnly, Category = "Menu", meta = (ClampMin = "0.01"))
	float CloseAnimationSpeed = 1.f;

	// Seconds between starting the close animation and running the action.
	UPROPERTY(EditDefaultsOnly, Category = "Menu", meta = (ClampMin = "0"))
	float CloseDelay = 1.f;

	// Name of the widget that gets focus when the menu opens. If it is disabled, the first enabled button does.
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	FName StartFocusWidgetName;

	// Shows the description of the focused button, if the menu has such a text.
	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> DescriptionText;

private:
	UWidgetAnimation* FindOpenAnimation() const;

	// Waits CloseDelay in real time, so closing also works while the game is paused (pause menu).
	FTSTicker::FDelegateHandle CloseTickerHandle;
};
