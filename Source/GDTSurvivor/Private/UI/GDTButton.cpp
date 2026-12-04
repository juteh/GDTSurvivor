#include "UI/GDTButton.h"

#include "CommonButtonBase.h"
#include "CommonTextBlock.h"
#include "Components/OverlaySlot.h"
#include "UI/Actions/GDTUIAction.h"
#include "UI/Actions/GDTUICondition.h"
#include "UI/GDTMenuWidget.h"

void UGDTButton::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshEnabled();
	UpdateFocusFrame();
	NativeOnCurrentTextStyleChanged();
}

void UGDTButton::NativeOnHovered()
{
	Super::NativeOnHovered();

	// The mouse moves the focus, so there is never a hovered and a different focused button.
	if (!bHasFocus && GetIsEnabled())
	{
		SetFocus();
	}
}

void UGDTButton::HandleFocusReceived()
{
	Super::HandleFocusReceived();

	bHasFocus = true;
	UpdateFocusFrame();
	NativeOnCurrentTextStyleChanged();

	if (UGDTMenuWidget* Menu = GetTypedOuter<UGDTMenuWidget>())
	{
		Menu->ShowDescription(Description);
	}
}

void UGDTButton::HandleFocusLost()
{
	Super::HandleFocusLost();

	bHasFocus = false;
	UpdateFocusFrame();
	NativeOnCurrentTextStyleChanged();
}

void UGDTButton::UpdateFocusFrame()
{
	if (!FocusFrame)
	{
		return;
	}

	FocusFrame->SetVisibility(bHasFocus ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	// The style's padding lies between the button's edge and its content: the frame reaches over it to the edge.
	if (UOverlaySlot* FrameSlot = Cast<UOverlaySlot>(FocusFrame->Slot))
	{
		const UCommonButtonStyle* ButtonStyle = GetStyleCDO();
		FMargin StylePadding;
		if (ButtonStyle)
		{
			ButtonStyle->GetButtonPadding(StylePadding);
		}
		FrameSlot->SetPadding(FMargin(-StylePadding.Left, -StylePadding.Top, -StylePadding.Right, -StylePadding.Bottom));
	}
}

void UGDTButton::NativeOnCurrentTextStyleChanged()
{
	Super::NativeOnCurrentTextStyleChanged();

	// A style without text styles leaves the text as designed.
	UCommonTextStyle* TextStyle = GetLabelTextStyle();
	if (ButtonBaseText && TextStyle)
	{
		ButtonBaseText->SetStyle(TextStyle->GetClass());
	}
}

UCommonTextStyle* UGDTButton::GetLabelTextStyle() const
{
	// Keyboard and controller focus look like mouse hover.
	const UCommonButtonStyle* ButtonStyle = GetStyleCDO();
	if (bHasFocus && GetIsEnabled() && !GetSelected() && ButtonStyle && ButtonStyle->GetNormalHoveredTextStyle())
	{
		return ButtonStyle->GetNormalHoveredTextStyle();
	}
	return GetCurrentTextStyle();
}

void UGDTButton::NativeOnClicked()
{
	Super::NativeOnClicked();

	if (!ClickAction)
	{
		return;
	}

	// The button lives in the widget tree of its menu, so the menu is one of its outers.
	if (UGDTMenuWidget* Menu = GetTypedOuter<UGDTMenuWidget>())
	{
		Menu->RunAction(*ClickAction);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s has a click action but is not inside a UGDTMenuWidget."), *GetPathName());
	}
}

void UGDTButton::RefreshEnabled()
{
	if (EnabledCondition)
	{
		SetIsEnabled(EnabledCondition->IsMet(*this));
	}
}
