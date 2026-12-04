#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "GDTButton.generated.h"

class UCommonTextBlock;
class UCommonTextStyle;
class UGDTUIAction;
class UGDTUICondition;

/**
 * Parent class of WBP_ButtonBase. Each button instance can carry a ClickAction (what happens on click) and an
 * EnabledCondition (when it can be clicked), set in the widget designer. The action runs through the menu that
 * contains the button (UGDTMenuWidget::RunAction). Buttons without an action behave like plain CommonUI buttons,
 * so menus that still wire their clicks in Blueprint keep working.
 *
 * The button style (a variant such as Style_ButtonBase) can also style the text: if it sets text styles (normal,
 * hovered, selected, disabled), they are applied to ButtonBaseText as the button changes state.
 *
 * One highlight for every input: hovering with the mouse moves the focus to the button, so mouse, keyboard and
 * controller always mark the same button. The focused button shows FocusFrame and uses the style's hovered text
 * style, and its Description is shown by the menu (UGDTMenuWidget.DescriptionText).
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	// Re-checks EnabledCondition (menus call it when they become active again).
	void RefreshEnabled();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnClicked() override;
	virtual void NativeOnCurrentTextStyleChanged() override;
	virtual void NativeOnHovered() override;
	virtual void HandleFocusReceived() override;
	virtual void HandleFocusLost() override;

	// The button's label; follows the text styles of the button style, if it has any.
	UPROPERTY(BlueprintReadOnly, Category = "Button", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> ButtonBaseText;

	// Shown while the button has focus (e.g. an Overlay with the focus bracket texture); collapsed otherwise.
	// In an Overlay, it reaches over the button style's padding to the button's edge.
	UPROPERTY(BlueprintReadOnly, Category = "Button", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> FocusFrame;

	// One line about what the button does, shown by the menu while the button has focus. Empty = no line.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button")
	FText Description;

	UPROPERTY(EditAnywhere, Instanced, Category = "Action")
	TObjectPtr<UGDTUIAction> ClickAction;

	// Empty = always enabled.
	UPROPERTY(EditAnywhere, Instanced, Category = "Action")
	TObjectPtr<UGDTUICondition> EnabledCondition;

	// The text style for the label in the current state: the style's hovered text style while focused, else the
	// current one. Null if the button style has no text styles.
	UCommonTextStyle* GetLabelTextStyle() const;

private:
	void UpdateFocusFrame();

	bool bHasFocus = false;
};
