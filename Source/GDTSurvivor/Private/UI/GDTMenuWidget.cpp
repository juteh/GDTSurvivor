#include "UI/GDTMenuWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "CommonTextBlock.h"
#include "Engine/World.h"
#include "Game/GDTMenuPlayerController.h"
#include "TimerManager.h"
#include "UI/Actions/GDTUIAction.h"
#include "UI/GDTMenuRootWidget.h"

void UGDTMenuWidget::RunAction(const UGDTUIAction& Action)
{
	UWorld* World = GetWorld();
	if (!World || World->GetTimerManager().IsTimerActive(CloseTimer))
	{
		return;
	}

	if (!Action.bPlayCloseAnimation)
	{
		Action.Execute(*this);
		return;
	}

	// No more clicks while the menu closes.
	SetIsEnabled(false);
	if (UWidgetAnimation* Animation = FindOpenAnimation())
	{
		PlayAnimation(Animation, 0.f, 1, EUMGSequencePlayMode::Reverse, CloseAnimationSpeed);
	}

	if (CloseDelay <= 0.f)
	{
		Action.Execute(*this);
		return;
	}

	const TWeakObjectPtr<const UGDTUIAction> WeakAction(&Action);
	World->GetTimerManager().SetTimer(CloseTimer, FTimerDelegate::CreateWeakLambda(this, [this, WeakAction]()
	{
		if (const UGDTUIAction* PendingAction = WeakAction.Get())
		{
			PendingAction->Execute(*this);
		}
	}), CloseDelay, false);
}

UGDTMenuRootWidget* UGDTMenuWidget::GetMenuRoot() const
{
	// A pushed menu is created inside its stack, so the screen is one of its outers.
	if (UGDTMenuRootWidget* Root = GetTypedOuter<UGDTMenuRootWidget>())
	{
		return Root;
	}

	const AGDTMenuPlayerController* PlayerController = Cast<AGDTMenuPlayerController>(GetOwningPlayer());
	return PlayerController ? Cast<UGDTMenuRootWidget>(PlayerController->GetMenuWidget()) : nullptr;
}

void UGDTMenuWidget::ShowDescription(const FText& Text)
{
	if (DescriptionText)
	{
		DescriptionText->SetText(Text);
		// Hidden instead of collapsed, so the layout does not jump.
		DescriptionText->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
}

void UGDTMenuWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	// A closing action disabled the menu; a stack can show the same instance again.
	SetIsEnabled(true);

	if (UWidgetAnimation* Animation = FindOpenAnimation())
	{
		PlayAnimation(Animation);
	}

	if (UWidget* FocusTarget = GetDesiredFocusTarget())
	{
		FocusTarget->SetFocus();
	}
}

void UGDTMenuWidget::NativeDestruct()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CloseTimer);
	}

	Super::NativeDestruct();
}

UWidget* UGDTMenuWidget::NativeGetDesiredFocusTarget() const
{
	UWidget* StartFocus = StartFocusWidgetName.IsNone() ? nullptr : GetWidgetFromName(StartFocusWidgetName);
	if (StartFocus && StartFocus->GetIsEnabled() && StartFocus->IsVisible())
	{
		return StartFocus;
	}

	// E.g. the ship menu's "Start" is disabled without a run: focus the first button that can be clicked.
	UWidget* FirstEnabledButton = nullptr;
	if (WidgetTree)
	{
		WidgetTree->ForEachWidget([&FirstEnabledButton](UWidget* Widget)
		{
			if (!FirstEnabledButton && Widget->IsA<UCommonButtonBase>() && Widget->GetIsEnabled() && Widget->IsVisible())
			{
				FirstEnabledButton = Widget;
			}
		});
	}

	return FirstEnabledButton ? FirstEnabledButton : Super::NativeGetDesiredFocusTarget();
}

UWidgetAnimation* UGDTMenuWidget::FindOpenAnimation() const
{
	if (OpenAnimationName.IsNone())
	{
		return nullptr;
	}

	// Widget animations are generated as object properties of the Blueprint class.
	const FObjectProperty* Property = FindFProperty<FObjectProperty>(GetClass(), OpenAnimationName);
	if (!Property || !Property->PropertyClass->IsChildOf<UWidgetAnimation>())
	{
		return nullptr;
	}

	return Cast<UWidgetAnimation>(Property->GetObjectPropertyValue_InContainer(this));
}
