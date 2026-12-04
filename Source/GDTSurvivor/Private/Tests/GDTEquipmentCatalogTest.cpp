#include "Misc/AutomationTest.h"

#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Equipment/GDTWeaponDefinition.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Ship/GDTWeaponMountComponent.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS

namespace GDTEquipmentCatalogTest
{
	UGDTItemDefinition* MakeItem(FName ItemId, EGDTSlotType SlotType)
	{
		UGDTItemDefinition* Item = NewObject<UGDTItemDefinition>(GetTransientPackage());
		Item->ItemId = ItemId;
		Item->SlotType = SlotType;
		return Item;
	}

	UGDTShipDefinition* MakeShip(FName ShipId)
	{
		UGDTShipDefinition* Ship = NewObject<UGDTShipDefinition>(GetTransientPackage());
		Ship->ShipId = ShipId;
		return Ship;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTEquipmentCatalogFindItemTest, "GDTSurvivor.Equipment.Catalog.FindItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTEquipmentCatalogFindItemTest::RunTest(const FString& Parameters)
{
	using namespace GDTEquipmentCatalogTest;
	UGDTEquipmentCatalog* Catalog = NewObject<UGDTEquipmentCatalog>(GetTransientPackage());
	UGDTItemDefinition* Laser = MakeItem(TEXT("Laser1"), EGDTSlotType::PrimaryWeapon);
	UGDTItemDefinition* Shield = MakeItem(TEXT("Shield1"), EGDTSlotType::Shield);
	Catalog->Items = { Laser, Shield };

	TestTrue(TEXT("Laser1 found"), Catalog->FindItem(TEXT("Laser1")) == Laser);
	TestTrue(TEXT("Shield1 found"), Catalog->FindItem(TEXT("Shield1")) == Shield);
	TestNull(TEXT("Unknown id"), Catalog->FindItem(TEXT("Nope")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTEquipmentCatalogFindShipTest, "GDTSurvivor.Equipment.Catalog.FindShip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTEquipmentCatalogFindShipTest::RunTest(const FString& Parameters)
{
	using namespace GDTEquipmentCatalogTest;
	UGDTEquipmentCatalog* Catalog = NewObject<UGDTEquipmentCatalog>(GetTransientPackage());
	UGDTShipDefinition* Allrounder = MakeShip(TEXT("Allrounder"));
	UGDTShipDefinition* Fighter = MakeShip(TEXT("Fighter"));
	Catalog->Ships = { Allrounder, Fighter };

	TestTrue(TEXT("Fighter found"), Catalog->FindShip(TEXT("Fighter")) == Fighter);
	TestNull(TEXT("Unknown id"), Catalog->FindShip(TEXT("Nope")));
	return true;
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTEquipmentCatalogDuplicateIdsTest, "GDTSurvivor.Equipment.Catalog.DuplicateIds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTEquipmentCatalogDuplicateIdsTest::RunTest(const FString& Parameters)
{
	using namespace GDTEquipmentCatalogTest;
	UGDTEquipmentCatalog* Catalog = NewObject<UGDTEquipmentCatalog>(GetTransientPackage());
	UGDTShipDefinition* Starter = MakeShip(TEXT("Allrounder"));
	Catalog->Ships = { Starter };
	Catalog->StarterShip = Starter;
	Catalog->Items = { MakeItem(TEXT("Shield1"), EGDTSlotType::Shield), MakeItem(TEXT("Shield2"), EGDTSlotType::Shield) };

	FDataValidationContext ValidContext;
	TestNotEqual(TEXT("Unique ids are valid"), Catalog->IsDataValid(ValidContext), EDataValidationResult::Invalid);

	Catalog->Items = { MakeItem(TEXT("Shield1"), EGDTSlotType::Shield), MakeItem(TEXT("Shield1"), EGDTSlotType::Shield) };
	FDataValidationContext Context;
	TestEqual(TEXT("Duplicate ids are invalid"), Catalog->IsDataValid(Context), EDataValidationResult::Invalid);
	return true;
}

// Content check: the catalog set in the project settings loads and is valid, every ship has a weapon slot.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTEquipmentCatalogProjectAssetTest, "GDTSurvivor.Equipment.Catalog.ProjectAsset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTEquipmentCatalogProjectAssetTest::RunTest(const FString& Parameters)
{
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	if (!TestNotNull(TEXT("Catalog set in project settings"), Catalog))
	{
		return false;
	}
	FDataValidationContext Context;
	TestNotEqual(TEXT("Catalog is valid"), const_cast<UGDTEquipmentCatalog*>(Catalog)->IsDataValid(Context), EDataValidationResult::Invalid);
	TestEqual(TEXT("Three ships"), Catalog->Ships.Num(), 3);
	TestEqual(TEXT("Starting money"), Catalog->StartingMoney, 300);
	// Placeholder looks until real models exist: the Blueprint ship, one smaller and green, one bigger and red.
	const UGDTShipDefinition* Allrounder = Catalog->FindShip(TEXT("Allrounder"));
	const UGDTShipDefinition* Fighter = Catalog->FindShip(TEXT("Fighter"));
	const UGDTShipDefinition* Cruiser = Catalog->FindShip(TEXT("Cruiser"));
	if (TestTrue(TEXT("All three ships found"), Allrounder && Fighter && Cruiser))
	{
		TestTrue(TEXT("Ships use the Blueprint mesh"), !Allrounder->Mesh && !Fighter->Mesh && !Cruiser->Mesh);
		TestEqual(TEXT("Allrounder at Blueprint size"), Allrounder->MeshScale, 1.f);
		TestTrue(TEXT("Fighter smaller"), Fighter->MeshScale < 1.f);
		TestTrue(TEXT("Cruiser bigger"), Cruiser->MeshScale > 1.f);
		TestTrue(TEXT("Allrounder untinted"), Allrounder->MaterialOverrides.IsEmpty());
		TestTrue(TEXT("Fighter and Cruiser tinted"), !Fighter->MaterialOverrides.IsEmpty() && !Cruiser->MaterialOverrides.IsEmpty());
	}
	for (const UGDTShipDefinition* Ship : Catalog->Ships)
	{
		TestTrue(FString::Printf(TEXT("%s has a primary slot"), *Ship->ShipId.ToString()),
			Ship->Slots.ContainsByPredicate([](const FGDTShipSlot& Slot) { return Slot.SlotType == EGDTSlotType::PrimaryWeapon; }));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTEquipmentCatalogSocketsTest, "GDTSurvivor.Equipment.Catalog.Sockets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// Weapons attach to ship sockets and projectiles start at mount sockets, so a socket with a scale or rotation
// (e.g. from an FBX empty exported without baked axes/units) blows up or flips everything attached to it.
bool FGDTEquipmentCatalogSocketsTest::RunTest(const FString& Parameters)
{
	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	if (!TestNotNull(TEXT("Catalog set in project settings"), Catalog))
	{
		return false;
	}
	TArray<const UStaticMesh*> Meshes;
	for (const UGDTShipDefinition* Ship : Catalog->Ships)
	{
		Meshes.AddUnique(Ship ? Ship->Mesh.Get() : nullptr);
	}
	for (const UGDTItemDefinition* Item : Catalog->Items)
	{
		if (const UGDTWeaponDefinition* Weapon = Cast<UGDTWeaponDefinition>(Item))
		{
			Meshes.AddUnique(Weapon->MountMesh.Get());
		}
	}
	for (const UGDTShipDefinition* Ship : Catalog->Ships)
	{
		if (!Ship->Mesh)
		{
			continue; // Blueprint mesh without sockets: weapons sit at the mesh center.
		}
		for (const FGDTShipSlot& Slot : Ship->Slots)
		{
			if (Slot.SlotType != EGDTSlotType::PrimaryWeapon && Slot.SlotType != EGDTSlotType::SecondaryWeapon)
			{
				continue;
			}
			TestNotNull(FString::Printf(TEXT("%s has socket %s"), *Ship->ShipId.ToString(), *Slot.SocketName.ToString()),
				Ship->Mesh ? Ship->Mesh->FindSocket(Slot.SocketName) : nullptr);
		}
	}
	for (const UGDTItemDefinition* Item : Catalog->Items)
	{
		const UGDTWeaponDefinition* Weapon = Cast<UGDTWeaponDefinition>(Item);
		if (Weapon && Weapon->MountMesh)
		{
			TestNotNull(FString::Printf(TEXT("%s has a muzzle"), *Weapon->MountMesh->GetName()),
				Weapon->MountMesh->FindSocket(UGDTWeaponMountComponent::MuzzleSocket));
		}
	}
	Meshes.Remove(nullptr);
	TestTrue(TEXT("Catalog has meshes"), Meshes.Num() > 0);
	for (const UStaticMesh* Mesh : Meshes)
	{
		for (const UStaticMeshSocket* Socket : Mesh->Sockets)
		{
			const FString Name = FString::Printf(TEXT("%s.%s"), *Mesh->GetName(), *Socket->SocketName.ToString());
			TestTrue(Name + TEXT(" scale is 1"), Socket->RelativeScale.Equals(FVector::OneVector, 0.001));
			TestTrue(Name + TEXT(" is not rotated"), Socket->RelativeRotation.Equals(FRotator::ZeroRotator, 0.1));
		}
	}
	return true;
}
#endif

#endif
