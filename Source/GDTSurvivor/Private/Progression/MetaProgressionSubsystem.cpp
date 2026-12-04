#include "Progression/MetaProgressionSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Game/GDTSurvivorSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Progression/MetaProgressionSaveGame.h"

DEFINE_LOG_CATEGORY_STATIC(LogMetaProgression, Log, All);

const FString UMetaProgressionSubsystem::SaveSlotName = TEXT("metaprogression");

void UMetaProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	SaveGame = Cast<UMetaProgressionSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));
	// New game, a save from before the hangar (version 1 stored permanent upgrades), or a save written
	// while no catalog was set: start over.
	if (!SaveGame || SaveGame->Version != CurrentSaveVersion || SaveGame->Hangar.Ships.IsEmpty())
	{
		SaveGame = Cast<UMetaProgressionSaveGame>(UGameplayStatics::CreateSaveGameObject(UMetaProgressionSaveGame::StaticClass()));
		SaveGame->Version = CurrentSaveVersion;
		if (Catalog)
		{
			SaveGame->Hangar = FGDTHangarState::MakeNew(*Catalog);
			Save();
		}
	}
	else if (Catalog)
	{
		SaveGame->Hangar.RemoveUnknownIds(*Catalog);
	}
}

int32 UMetaProgressionSubsystem::GetMoney() const
{
	return SaveGame->Hangar.Money;
}

void UMetaProgressionSubsystem::AddMoney(int32 Amount)
{
	SaveGame->Hangar.Money = FMath::Max(0, SaveGame->Hangar.Money + Amount);
	HandleChanged();
}

int32 UMetaProgressionSubsystem::GetOwnedCount(const UGDTItemDefinition* Item) const
{
	return Item ? SaveGame->Hangar.GetOwnedCount(Item->ItemId) : 0;
}

int32 UMetaProgressionSubsystem::GetFreeCount(const UGDTItemDefinition* Item) const
{
	return Item ? SaveGame->Hangar.GetFreeCount(Item->ItemId) : 0;
}

int32 UMetaProgressionSubsystem::GetSellableCount(const UGDTItemDefinition* Item) const
{
	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	return Item && Catalog ? SaveGame->Hangar.GetSellableCount(*Item, *Catalog) : 0;
}

int32 UMetaProgressionSubsystem::GetTotalOwnedItems() const
{
	int32 Count = 0;
	for (const TPair<FName, int32>& Entry : SaveGame->Hangar.OwnedItems)
	{
		Count += Entry.Value;
	}
	return Count;
}

bool UMetaProgressionSubsystem::CanBuyItem(const UGDTItemDefinition* Item) const
{
	return Item && GetMoney() >= Item->Price;
}

bool UMetaProgressionSubsystem::BuyItem(const UGDTItemDefinition* Item)
{
	return Item && HandleChanged(SaveGame->Hangar.BuyItem(*Item));
}

bool UMetaProgressionSubsystem::SellItem(const UGDTItemDefinition* Item)
{
	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	return Item && Catalog && HandleChanged(SaveGame->Hangar.SellItem(*Item, GetRefundFraction(), *Catalog));
}

bool UMetaProgressionSubsystem::OwnsShip(const UGDTShipDefinition* Ship) const
{
	return Ship && SaveGame->Hangar.OwnsShip(Ship->ShipId);
}

bool UMetaProgressionSubsystem::CanBuyShip(const UGDTShipDefinition* Ship) const
{
	return Ship && !OwnsShip(Ship) && GetMoney() >= Ship->Price;
}

bool UMetaProgressionSubsystem::BuyShip(const UGDTShipDefinition* Ship)
{
	return Ship && HandleChanged(SaveGame->Hangar.BuyShip(*Ship));
}

bool UMetaProgressionSubsystem::SellShip(const UGDTShipDefinition* Ship)
{
	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	return Ship && Catalog && HandleChanged(SaveGame->Hangar.SellShip(*Ship, GetRefundFraction(), *Catalog));
}

bool UMetaProgressionSubsystem::SetActiveShip(const UGDTShipDefinition* Ship)
{
	return Ship && HandleChanged(SaveGame->Hangar.SetActiveShip(Ship->ShipId));
}

const UGDTShipDefinition* UMetaProgressionSubsystem::GetActiveShip() const
{
	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	return Catalog ? Catalog->FindShip(SaveGame->Hangar.ActiveShipId) : nullptr;
}

bool UMetaProgressionSubsystem::MountItem(FName ShipId, int32 SlotIndex, const UGDTItemDefinition* Item)
{
	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	return Item && Catalog && HandleChanged(SaveGame->Hangar.MountItem(ShipId, SlotIndex, *Item, *Catalog));
}

bool UMetaProgressionSubsystem::UnmountItem(FName ShipId, int32 SlotIndex)
{
	return HandleChanged(SaveGame->Hangar.UnmountItem(ShipId, SlotIndex));
}

FGDTShipLoadout UMetaProgressionSubsystem::GetLoadout(FName ShipId) const
{
	const FGDTShipLoadout* Loadout = SaveGame->Hangar.FindLoadout(ShipId);
	return Loadout ? *Loadout : FGDTShipLoadout();
}

FGDTShipLoadout UMetaProgressionSubsystem::GetActiveLoadout() const
{
	return GetLoadout(SaveGame->Hangar.ActiveShipId);
}

bool UMetaProgressionSubsystem::CanStartRun() const
{
	const UGDTEquipmentCatalog* Catalog = GetCatalog();
	return Catalog && SaveGame->Hangar.CanStartRun(*Catalog);
}

const FGDTHangarState& UMetaProgressionSubsystem::GetHangar() const
{
	return SaveGame->Hangar;
}

void UMetaProgressionSubsystem::Save()
{
	UGameplayStatics::SaveGameToSlot(SaveGame, SaveSlotName, 0);
}

bool UMetaProgressionSubsystem::HandleChanged(bool bChanged)
{
	if (bChanged)
	{
		Save();
		OnMetaProgressionChanged.Broadcast();
	}
	return bChanged;
}

const UGDTEquipmentCatalog* UMetaProgressionSubsystem::GetCatalog()
{
	return UGDTEquipmentCatalog::Get();
}

float UMetaProgressionSubsystem::GetRefundFraction()
{
	return GetDefault<UGDTSurvivorSettings>()->SellRefundFraction;
}

// Console commands to test the hangar before its menu exists.

namespace
{
	UMetaProgressionSubsystem* FindMetaProgression(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs AddMoneyCommand(
		TEXT("gdt.Hangar.AddMoney"), TEXT("gdt.Hangar.AddMoney <Amount>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UMetaProgressionSubsystem* Meta = FindMetaProgression(World); Meta && Args.Num() == 1)
			{
				Meta->AddMoney(FCString::Atoi(*Args[0]));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs BuyCommand(
		TEXT("gdt.Hangar.Buy"), TEXT("gdt.Hangar.Buy <ItemId|ShipId>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UMetaProgressionSubsystem* Meta = FindMetaProgression(World);
			const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
			if (!Meta || !Catalog || Args.Num() != 1)
			{
				return;
			}
			const FName Id(*Args[0]);
			const bool bBought = Catalog->FindShip(Id) ? Meta->BuyShip(Catalog->FindShip(Id)) : Meta->BuyItem(Catalog->FindItem(Id));
			UE_LOG(LogMetaProgression, Display, TEXT("Buy %s: %s"), *Id.ToString(), bBought ? TEXT("ok") : TEXT("failed"));
		}));

	FAutoConsoleCommandWithWorldAndArgs MountCommand(
		TEXT("gdt.Hangar.Mount"), TEXT("gdt.Hangar.Mount <SlotIndex> <ItemId> (active ship; ItemId None unmounts)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UMetaProgressionSubsystem* Meta = FindMetaProgression(World);
			const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
			if (!Meta || !Catalog || Args.Num() != 2)
			{
				return;
			}
			const FName ShipId = Meta->GetActiveLoadout().ShipId;
			const int32 SlotIndex = FCString::Atoi(*Args[0]);
			const FName ItemId(*Args[1]);
			const bool bDone = ItemId.IsNone() ? Meta->UnmountItem(ShipId, SlotIndex) : Meta->MountItem(ShipId, SlotIndex, Catalog->FindItem(ItemId));
			UE_LOG(LogMetaProgression, Display, TEXT("Mount %s in slot %d: %s"), *ItemId.ToString(), SlotIndex, bDone ? TEXT("ok") : TEXT("failed"));
		}));

	FAutoConsoleCommandWithWorldAndArgs ActivateCommand(
		TEXT("gdt.Hangar.Activate"), TEXT("gdt.Hangar.Activate <ShipId>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UMetaProgressionSubsystem* Meta = FindMetaProgression(World);
			const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
			if (Meta && Catalog && Args.Num() == 1)
			{
				Meta->SetActiveShip(Catalog->FindShip(FName(*Args[0])));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs DumpCommand(
		TEXT("gdt.Hangar.Dump"), TEXT("Logs money, owned items and loadouts."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const UMetaProgressionSubsystem* Meta = FindMetaProgression(World);
			if (!Meta)
			{
				return;
			}
			const FGDTHangarState& Hangar = Meta->GetHangar();
			UE_LOG(LogMetaProgression, Display, TEXT("Money %d, active ship %s"), Hangar.Money, *Hangar.ActiveShipId.ToString());
			for (const TPair<FName, int32>& Entry : Hangar.OwnedItems)
			{
				UE_LOG(LogMetaProgression, Display, TEXT("  Item %s x%d (free %d)"), *Entry.Key.ToString(), Entry.Value, Hangar.GetFreeCount(Entry.Key));
			}
			for (const FGDTShipLoadout& Loadout : Hangar.Ships)
			{
				TArray<FString> Slots;
				for (const FName SlotItem : Loadout.SlotItems)
				{
					Slots.Add(SlotItem.ToString());
				}
				UE_LOG(LogMetaProgression, Display, TEXT("  Ship %s: %s"), *Loadout.ShipId.ToString(), *FString::Join(Slots, TEXT(", ")));
			}
		}));
}
