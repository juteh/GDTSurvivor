#include "UI/GDTHangarWidget.h"

#include "CommonListView.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Input/CommonUIInputTypes.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "UI/GDTButton.h"
#include "UI/GDTHangarEntryWidget.h"

namespace
{
	TArray<UObject*> ToObjects(const TArray<TObjectPtr<UGDTHangarEntry>>& Entries)
	{
		TArray<UObject*> Objects;
		for (UGDTHangarEntry* Entry : Entries)
		{
			Objects.Add(Entry);
		}
		return Objects;
	}
}

void UGDTHangarWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (PreviousShipButton)
	{
		PreviousShipButton->OnClicked().AddUObject(this, &UGDTHangarWidget::ShowPreviousShip);
	}
	if (NextShipButton)
	{
		NextShipButton->OnClicked().AddUObject(this, &UGDTHangarWidget::ShowNextShip);
	}
	if (BuyShipButton)
	{
		BuyShipButton->OnClicked().AddUObject(this, &UGDTHangarWidget::BuyShownShip);
	}

	// CommonUI only routes these while the widget is activated.
	if (!SellInputAction.IsNull())
	{
		RegisterUIActionBinding(FBindUIActionArgs(SellInputAction, true, FSimpleDelegate::CreateUObject(this, &UGDTHangarWidget::SellFocusedEntry)));
	}
	if (!PreviousShipInputAction.IsNull())
	{
		RegisterUIActionBinding(FBindUIActionArgs(PreviousShipInputAction, true, FSimpleDelegate::CreateUObject(this, &UGDTHangarWidget::ShowPreviousShip)));
	}
	if (!NextShipInputAction.IsNull())
	{
		RegisterUIActionBinding(FBindUIActionArgs(NextShipInputAction, true, FSimpleDelegate::CreateUObject(this, &UGDTHangarWidget::ShowNextShip)));
	}
}

void UGDTHangarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMetaProgressionSubsystem* Meta = GetMeta())
	{
		Meta->OnMetaProgressionChanged.AddUniqueDynamic(this, &UGDTHangarWidget::HandleMetaProgressionChanged);
	}
	Refresh();
}

void UGDTHangarWidget::NativeDestruct()
{
	if (UMetaProgressionSubsystem* Meta = GetMeta())
	{
		Meta->OnMetaProgressionChanged.RemoveDynamic(this, &UGDTHangarWidget::HandleMetaProgressionChanged);
	}
	Super::NativeDestruct();
}

void UGDTHangarWidget::NativeOnActivated()
{
	// After Super: RestoreFocus only acts while activated, and replaces the menu's start focus.
	Super::NativeOnActivated();

	// The menu stack pools widgets: a reopened hangar starts on the active ship, focus on the first Shop entry.
	ShownShipIndex = INDEX_NONE;
	FocusedKind = EGDTHangarEntryKind::ShopItem;
	FocusedIndex = 0;
	bFocusRequested = true;
	Refresh();
}

UMetaProgressionSubsystem* UGDTHangarWidget::GetMeta() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
}

const UGDTShipDefinition* UGDTHangarWidget::GetShownShip() const
{
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	return Catalog && Catalog->Ships.IsValidIndex(ShownShipIndex) ? Catalog->Ships[ShownShipIndex].Get() : nullptr;
}

void UGDTHangarWidget::Refresh()
{
	UMetaProgressionSubsystem* Meta = GetMeta();
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	if (!Meta || !Catalog || Catalog->Ships.IsEmpty())
	{
		return;
	}

	if (!Catalog->Ships.IsValidIndex(ShownShipIndex))
	{
		ShownShipIndex = FMath::Max(0, Catalog->Ships.IndexOfByKey(Meta->GetActiveShip()));
	}
	const UGDTShipDefinition* Ship = Catalog->Ships[ShownShipIndex];
	if (!Ship)
	{
		return;
	}

	GDTBuildHangarLists(Meta->GetHangar(), *Catalog, *Ship, this, Lists);

	// Move the focus only when the hangar opens or the focused row is gone; a focused button keeps its focus.
	const UGDTHangarEntry* Focused = FocusedEntry.Get();
	const bool bMoveFocus = bFocusRequested || (bFocusInList && (!Focused || !GetEntries(Focused->Kind).Contains(Focused)));

	// The entries are reused, so unchanged lists keep their rows and scroll position; the rows only show new values.
	UpdateList(ShopList, Lists.Shop);
	UpdateList(StorageList, Lists.Storage);
	UpdateList(EquippedList, Lists.Equipped);

	if (MoneyText)
	{
		FFormatNamedArguments Arguments;
		Arguments.Add(TEXT("Money"), FText::AsNumber(Meta->GetMoney()));
		MoneyText->SetText(FText::Format(MoneyFormat, Arguments));
	}
	if (ShipNameText)
	{
		ShipNameText->SetText(Ship->DisplayName);
	}
	const bool bOwned = Meta->OwnsShip(Ship);
	if (BuyShipButton)
	{
		BuyShipButton->SetVisibility(bOwned ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
		BuyShipButton->SetIsEnabled(Meta->CanBuyShip(Ship));
	}
	if (BuyShipText)
	{
		FFormatNamedArguments Arguments;
		Arguments.Add(TEXT("Ship"), Ship->DisplayName);
		Arguments.Add(TEXT("Price"), FText::AsNumber(Ship->Price));
		BuyShipText->SetText(FText::Format(BuyShipFormat, Arguments));
	}

	if (bMoveFocus)
	{
		RestoreFocus();
	}
	else if (Focused && bFocusInList)
	{
		ShowDescription(DescribeEntry(*Focused));
	}
}

void UGDTHangarWidget::UpdateList(UCommonListView* List, const TArray<TObjectPtr<UGDTHangarEntry>>& Entries)
{
	if (!List)
	{
		return;
	}
	const TArray<UObject*> Items = ToObjects(Entries);
	if (List->GetListItems() != Items)
	{
		List->SetListItems(Items);
	}
	for (UUserWidget* Row : List->GetDisplayedEntryWidgets())
	{
		if (UGDTHangarEntryWidget* HangarRow = Cast<UGDTHangarEntryWidget>(Row))
		{
			HangarRow->UpdateDisplay();
		}
	}
}

void UGDTHangarWidget::ShowShip(int32 CatalogShipIndex)
{
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	UMetaProgressionSubsystem* Meta = GetMeta();
	if (!Catalog || !Meta || !Catalog->Ships.IsValidIndex(CatalogShipIndex))
	{
		return;
	}
	ShownShipIndex = CatalogShipIndex;
	const UGDTShipDefinition* Ship = Catalog->Ships[CatalogShipIndex];
	if (Meta->OwnsShip(Ship) && Meta->GetActiveShip() != Ship)
	{
		Meta->SetActiveShip(Ship);
	}
	Refresh();
}

void UGDTHangarWidget::ShowPreviousShip()
{
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	const int32 Count = Catalog ? Catalog->Ships.Num() : 0;
	if (Count > 0)
	{
		ShowShip((FMath::Max(ShownShipIndex, 0) + Count - 1) % Count);
	}
}

void UGDTHangarWidget::ShowNextShip()
{
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	const int32 Count = Catalog ? Catalog->Ships.Num() : 0;
	if (Count > 0)
	{
		ShowShip((FMath::Max(ShownShipIndex, 0) + 1) % Count);
	}
}

void UGDTHangarWidget::SelectEntry(const UGDTHangarEntry* Entry)
{
	UMetaProgressionSubsystem* Meta = GetMeta();
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	const UGDTShipDefinition* Ship = GetShownShip();
	if (!Entry || !Meta || !Catalog || !Ship || !Entry->Item)
	{
		return;
	}

	switch (Entry->Kind)
	{
	case EGDTHangarEntryKind::ShopItem:
		if (Entry->bAffordable)
		{
			Meta->BuyItem(Entry->Item);
		}
		break;
	case EGDTHangarEntryKind::StorageItem:
		if (Meta->OwnsShip(Ship))
		{
			const int32 SlotIndex = Meta->GetHangar().FindSlotForItem(Ship->ShipId, *Entry->Item, *Catalog);
			if (SlotIndex != INDEX_NONE)
			{
				Meta->MountItem(Ship->ShipId, SlotIndex, Entry->Item);
			}
		}
		break;
	case EGDTHangarEntryKind::Slot:
		if (Meta->OwnsShip(Ship))
		{
			Meta->UnmountItem(Ship->ShipId, Entry->SlotIndex);
		}
		break;
	}
	Refresh();
}

void UGDTHangarWidget::SellEntry(const UGDTHangarEntry* Entry)
{
	UMetaProgressionSubsystem* Meta = GetMeta();
	if (Meta && Entry && Entry->Kind == EGDTHangarEntryKind::StorageItem && Entry->bSellable && Entry->Item)
	{
		Meta->SellItem(Entry->Item);
		Refresh();
	}
}

void UGDTHangarWidget::BuyShownShip()
{
	UMetaProgressionSubsystem* Meta = GetMeta();
	const UGDTShipDefinition* Ship = GetShownShip();
	if (Meta && Ship && !Meta->OwnsShip(Ship) && Meta->CanBuyShip(Ship) && Meta->BuyShip(Ship))
	{
		Meta->SetActiveShip(Ship);
		Refresh();
	}
}

void UGDTHangarWidget::SellFocusedEntry()
{
	SellEntry(FocusedEntry.Get());
}

FText UGDTHangarWidget::DescribeEntry(const UGDTHangarEntry& Entry) const
{
	const UMetaProgressionSubsystem* Meta = GetMeta();
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	const UGDTShipDefinition* Ship = GetShownShip();
	const FText ItemText = Entry.Item ? Entry.Item->Description : FText::GetEmpty();
	auto Join = [](const FText& First, const FText& Second)
	{
		return First.IsEmpty() ? Second : FText::Format(NSLOCTEXT("GDTHangar", "Join", "{0} {1}"), First, Second);
	};

	switch (Entry.Kind)
	{
	case EGDTHangarEntryKind::ShopItem:
		return Entry.bAffordable ? ItemText : Join(ItemText, NotEnoughCreditsText);
	case EGDTHangarEntryKind::StorageItem:
	{
		FText Text = ItemText;
		if (Meta && Ship && !Meta->OwnsShip(Ship))
		{
			Text = Join(Text, ShipNotOwnedText);
		}
		else if (Meta && Ship && Catalog && Entry.Item && Meta->GetHangar().FindSlotForItem(Ship->ShipId, *Entry.Item, *Catalog) == INDEX_NONE)
		{
			Text = Join(Text, NoFittingSlotText);
		}
		return Entry.bSellable ? Text : Join(Text, StarterItemText);
	}
	case EGDTHangarEntryKind::Slot:
	{
		if (Entry.Item)
		{
			return ItemText;
		}
		FFormatNamedArguments Arguments;
		Arguments.Add(TEXT("SlotType"), GDTGetSlotTypeName(Entry.SlotType));
		const FText Fits = FText::Format(FitsFormat, Arguments);
		return Meta && Ship && !Meta->OwnsShip(Ship) ? Join(Fits, ShipNotOwnedText) : Fits;
	}
	}
	return ItemText;
}

void UGDTHangarWidget::SetFocusedEntry(const UGDTHangarEntry* Entry)
{
	FocusedEntry = Entry;
	bFocusInList = Entry != nullptr;
	if (Entry)
	{
		FocusedKind = Entry->Kind;
		FocusedIndex = GetEntries(Entry->Kind).IndexOfByKey(Entry);
		ShowDescription(DescribeEntry(*Entry));
	}
}

void UGDTHangarWidget::HandleMetaProgressionChanged()
{
	Refresh();
}

UCommonListView* UGDTHangarWidget::GetList(EGDTHangarEntryKind Kind) const
{
	switch (Kind)
	{
	case EGDTHangarEntryKind::StorageItem: return StorageList;
	case EGDTHangarEntryKind::Slot: return EquippedList;
	default: return ShopList;
	}
}

const TArray<TObjectPtr<UGDTHangarEntry>>& UGDTHangarWidget::GetEntries(EGDTHangarEntryKind Kind) const
{
	switch (Kind)
	{
	case EGDTHangarEntryKind::StorageItem: return Lists.Storage;
	case EGDTHangarEntryKind::Slot: return Lists.Equipped;
	default: return Lists.Shop;
	}
}

void UGDTHangarWidget::RestoreFocus()
{
	if (!IsActivated())
	{
		return;
	}
	EGDTHangarEntryKind Kind = FocusedKind;
	if (GetEntries(Kind).IsEmpty())
	{
		Kind = EGDTHangarEntryKind::ShopItem;
	}
	UCommonListView* List = GetList(Kind);
	const TArray<TObjectPtr<UGDTHangarEntry>>& Entries = GetEntries(Kind);
	if (!List || Entries.IsEmpty())
	{
		return;
	}
	// Focuses the row as soon as the list has generated it; the row then reports itself (SetFocusedEntry).
	List->NavigateToIndex(FMath::Clamp(Kind == FocusedKind ? FocusedIndex : 0, 0, Entries.Num() - 1));
	bFocusRequested = false;
}

void UGDTHangarWidget::HandleEntryFocusLost(const UGDTHangarEntry* Entry)
{
	if (Entry && FocusedEntry.Get() == Entry)
	{
		FocusedEntry = nullptr;
		bFocusInList = false;
	}
}
