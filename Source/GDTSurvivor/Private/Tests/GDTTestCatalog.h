#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

// Small equipment catalog shared by the hangar and loadout tests.
namespace GDTTestCatalog
{
	inline UGDTItemDefinition* MakeItem(FName ItemId, FName Family, EGDTSlotType SlotType, int32 Price)
	{
		UGDTItemDefinition* Item = NewObject<UGDTItemDefinition>(GetTransientPackage());
		Item->ItemId = ItemId;
		Item->ItemFamily = Family;
		Item->SlotType = SlotType;
		Item->Price = Price;
		return Item;
	}

	inline UGDTShipDefinition* MakeShip(FName ShipId, int32 Price, const TArray<EGDTSlotType>& SlotTypes)
	{
		UGDTShipDefinition* Ship = NewObject<UGDTShipDefinition>(GetTransientPackage());
		Ship->ShipId = ShipId;
		Ship->Price = Price;
		for (const EGDTSlotType SlotType : SlotTypes)
		{
			FGDTShipSlot& Slot = Ship->Slots.AddDefaulted_GetRef();
			Slot.SlotType = SlotType;
		}
		return Ship;
	}

	// Starter ship Allrounder (Primary, Primary, Shield), ship Fighter (Primary, Engine; 1500),
	// items Laser1 (Primary, 100), Shield1 (Shield, 100), Engine1 (Engine, 400).
	// Starter items Laser1 + Shield1, starting money 300.
	struct FTestCatalog
	{
		FTestCatalog()
		{
			Laser = MakeItem(TEXT("Laser1"), TEXT("Laser"), EGDTSlotType::PrimaryWeapon, 100);
			Shield = MakeItem(TEXT("Shield1"), TEXT("Shield"), EGDTSlotType::Shield, 100);
			Engine = MakeItem(TEXT("Engine1"), TEXT("Engine"), EGDTSlotType::Engine, 400);
			Allrounder = MakeShip(TEXT("Allrounder"), 0, { EGDTSlotType::PrimaryWeapon, EGDTSlotType::PrimaryWeapon, EGDTSlotType::Shield });
			Fighter = MakeShip(TEXT("Fighter"), 1500, { EGDTSlotType::PrimaryWeapon, EGDTSlotType::Engine });

			Catalog = NewObject<UGDTEquipmentCatalog>(GetTransientPackage());
			Catalog->Items = { Laser, Shield, Engine };
			Catalog->Ships = { Allrounder, Fighter };
			Catalog->StarterShip = Allrounder;
			Catalog->StarterItems = { Laser, Shield };
			Catalog->StartingMoney = 300;
			Root.Reset(Catalog);
		}

		UGDTEquipmentCatalog* Catalog = nullptr;
		UGDTItemDefinition* Laser = nullptr;
		UGDTItemDefinition* Shield = nullptr;
		UGDTItemDefinition* Engine = nullptr;
		UGDTShipDefinition* Allrounder = nullptr;
		UGDTShipDefinition* Fighter = nullptr;

	private:
		// Keeps the catalog (and through it every definition) alive during the test.
		TStrongObjectPtr<UGDTEquipmentCatalog> Root;
	};
}

#endif
