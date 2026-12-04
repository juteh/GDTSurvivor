#include "Equipment/GDTEquipmentCatalog.h"

#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Equipment/GDTWeaponDefinition.h"
#include "Game/GDTSurvivorSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogEquipmentCatalog, Log, All);

const UGDTEquipmentCatalog* UGDTEquipmentCatalog::Get()
{
	const UGDTEquipmentCatalog* Catalog = GetDefault<UGDTSurvivorSettings>()->EquipmentCatalog.LoadSynchronous();
	if (!Catalog)
	{
		UE_LOG(LogEquipmentCatalog, Error, TEXT("No equipment catalog set in Project Settings > Game > GDTSurvivor."));
	}
	return Catalog;
}

const UGDTItemDefinition* UGDTEquipmentCatalog::FindItem(FName ItemId) const
{
	for (const UGDTItemDefinition* Item : Items)
	{
		if (Item && Item->ItemId == ItemId)
		{
			return Item;
		}
	}
	return nullptr;
}

const UGDTShipDefinition* UGDTEquipmentCatalog::FindShip(FName ShipId) const
{
	for (const UGDTShipDefinition* Ship : Ships)
	{
		if (Ship && Ship->ShipId == ShipId)
		{
			return Ship;
		}
	}
	return nullptr;
}

#if WITH_EDITOR
EDataValidationResult UGDTEquipmentCatalog::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	auto AddError = [&Context, &Result](const FString& Message)
	{
		Context.AddError(FText::FromString(Message));
		Result = EDataValidationResult::Invalid;
	};

	TSet<FName> ItemIds;
	for (const UGDTItemDefinition* Item : Items)
	{
		if (!Item)
		{
			AddError(TEXT("Empty entry in Items."));
			continue;
		}
		if (Item->ItemId.IsNone() || ItemIds.Contains(Item->ItemId))
		{
			AddError(FString::Printf(TEXT("%s needs a unique ItemId."), *Item->GetName()));
		}
		ItemIds.Add(Item->ItemId);
		if (Item->IsA<UGDTWeaponDefinition>() != Item->IsWeapon())
		{
			AddError(FString::Printf(TEXT("%s: weapons belong in weapon slots, other items not."), *Item->GetName()));
		}
	}

	TSet<FName> ShipIds;
	for (const UGDTShipDefinition* Ship : Ships)
	{
		if (!Ship)
		{
			AddError(TEXT("Empty entry in Ships."));
			continue;
		}
		if (Ship->ShipId.IsNone() || ShipIds.Contains(Ship->ShipId))
		{
			AddError(FString::Printf(TEXT("%s needs a unique ShipId."), *Ship->GetName()));
		}
		ShipIds.Add(Ship->ShipId);
	}

	if (!StarterShip || !Ships.Contains(StarterShip))
	{
		AddError(TEXT("StarterShip must be set and listed in Ships."));
	}
	return Result;
}
#endif
