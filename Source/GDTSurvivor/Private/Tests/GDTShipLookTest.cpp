#include "Misc/AutomationTest.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Equipment/GDTShipDefinition.h"
#include "Materials/Material.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTShipLookTest, "GDTSurvivor.Ship.Look",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTShipLookTest::RunTest(const FString& Parameters)
{
	const FVector BlueprintScale(0.1f);
	const FRotator BlueprintRotation(0.f, 90.f, 0.f);
	UStaticMesh* BlueprintMesh = NewObject<UStaticMesh>(GetTransientPackage());
	UMaterialInterface* Tint = NewObject<UMaterial>(GetTransientPackage());

	auto MakeComponent = [&]()
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(GetTransientPackage());
		Component->SetStaticMesh(BlueprintMesh);
		Component->SetRelativeScale3D(BlueprintScale);
		Component->SetRelativeRotation(BlueprintRotation);
		return Component;
	};

	// No own mesh: the Blueprint's mesh stays, only resized and tinted.
	UGDTShipDefinition* Bigger = NewObject<UGDTShipDefinition>(GetTransientPackage());
	Bigger->MeshScale = 1.25f;
	Bigger->MaterialOverrides.Add(1, Tint);
	Bigger->MaterialOverrides.Add(3, Tint);
	UStaticMeshComponent* Component = MakeComponent();
	Bigger->ApplyLook(*Component, BlueprintScale);
	TestTrue(TEXT("Blueprint mesh kept"), Component->GetStaticMesh() == BlueprintMesh);
	TestTrue(TEXT("Blueprint rotation kept"), Component->GetRelativeRotation().Equals(BlueprintRotation));
	TestTrue(TEXT("Scaled relative to the Blueprint"), Component->GetRelativeScale3D().Equals(BlueprintScale * 1.25f));
	TestTrue(TEXT("Slot 1 tinted"), Component->GetMaterial(1) == Tint);
	TestTrue(TEXT("Slot 3 tinted"), Component->GetMaterial(3) == Tint);
	TestTrue(TEXT("Slot 0 untouched (damage flash)"), Component->GetMaterial(0) != Tint);

	// Applying again (loadout replicated twice) must not grow the ship further.
	Bigger->ApplyLook(*Component, BlueprintScale);
	TestTrue(TEXT("Applying twice keeps the size"), Component->GetRelativeScale3D().Equals(BlueprintScale * 1.25f));

	// Own mesh: shown unrotated at MeshScale.
	UGDTShipDefinition* OwnMesh = NewObject<UGDTShipDefinition>(GetTransientPackage());
	OwnMesh->Mesh = NewObject<UStaticMesh>(GetTransientPackage());
	OwnMesh->MeshScale = 2.f;
	Component = MakeComponent();
	OwnMesh->ApplyLook(*Component, BlueprintScale);
	TestTrue(TEXT("Own mesh set"), Component->GetStaticMesh() == OwnMesh->Mesh);
	TestTrue(TEXT("Own mesh unrotated"), Component->GetRelativeRotation().Equals(FRotator::ZeroRotator));
	TestTrue(TEXT("Own mesh at MeshScale"), Component->GetRelativeScale3D().Equals(FVector(2.f)));
	return true;
}

#endif
