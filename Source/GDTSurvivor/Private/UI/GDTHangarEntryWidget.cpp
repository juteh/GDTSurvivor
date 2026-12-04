#include "UI/GDTHangarEntryWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Equipment/GDTItemDefinition.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/GDTHangarEntry.h"
#include "UI/GDTHangarWidget.h"

void UGDTHangarEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	SetFocusFrameVisible(false);
}

void UGDTHangarEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	Entry = Cast<UGDTHangarEntry>(ListItemObject);
	// The hangar creates its entries with itself as outer; known before the row can take focus.
	Hangar = Entry ? Entry->GetTypedOuter<UGDTHangarWidget>() : nullptr;
	UpdateDisplay();
}

void UGDTHangarEntryWidget::UpdateDisplay()
{
	if (!Entry)
	{
		return;
	}
	const UGDTItemDefinition* Item = Entry->Item;

	if (Icon)
	{
		Icon->SetVisibility(Item && Item->Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (Item && Item->Icon)
		{
			Icon->SetBrushFromTexture(Item->Icon);
		}
	}
	if (NameText)
	{
		NameText->SetText(Item ? Item->DisplayName : EmptySlotText);
	}
	if (LevelText)
	{
		FFormatNamedArguments Arguments;
		Arguments.Add(TEXT("Level"), FText::AsNumber(Item ? Item->Level : 0));
		LevelText->SetText(Item ? FText::Format(LevelFormat, Arguments) : FText::GetEmpty());
	}
	if (InfoText)
	{
		FFormatNamedArguments Arguments;
		switch (Entry->Kind)
		{
		case EGDTHangarEntryKind::ShopItem:
			Arguments.Add(TEXT("Price"), FText::AsNumber(Entry->Price));
			InfoText->SetText(FText::Format(PriceFormat, Arguments));
			break;
		case EGDTHangarEntryKind::StorageItem:
			Arguments.Add(TEXT("Count"), FText::AsNumber(Entry->Count));
			InfoText->SetText(FText::Format(CountFormat, Arguments));
			break;
		case EGDTHangarEntryKind::Slot:
			InfoText->SetText(Entry->Label);
			break;
		}
	}
	if (DimOverlay)
	{
		DimOverlay->SetVisibility(Entry->bSelectable ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	SetFocusFrameVisible(HasAnyUserFocus());
}

FReply UGDTHangarEntryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (Hangar.IsValid() && Entry
		&& FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept)
	{
		Hangar->SelectEntry(Entry);
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UGDTHangarEntryWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Hangar.IsValid() && Entry)
	{
		if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			Hangar->SelectEntry(Entry);
			return FReply::Handled();
		}
		if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
		{
			Hangar->SellEntry(Entry);
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UGDTHangarEntryWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Quick repeated clicks (e.g. buying several copies) arrive as double clicks: handle them as clicks.
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UGDTHangarEntryWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	// One highlight for every input: the mouse moves the focus, like UGDTButton.
	SetFocus();
}

void UGDTHangarEntryWidget::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	SetFocusFrameVisible(true);
	if (Hangar.IsValid())
	{
		Hangar->SetFocusedEntry(Entry);
	}
}

void UGDTHangarEntryWidget::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	SetFocusFrameVisible(false);
	if (Hangar.IsValid())
	{
		Hangar->HandleEntryFocusLost(Entry);
	}
}

void UGDTHangarEntryWidget::SetFocusFrameVisible(bool bVisible)
{
	if (FocusFrame)
	{
		FocusFrame->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
