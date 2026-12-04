#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Equipment/GDTEquipmentTypes.h"
#include "GDTShipDefinition.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

/**
 * A ship that can be bought in the hangar. All ships use the same pawn class; mesh, base values
 * and slots come from here. Adding a ship: see Docs/Guides/AddingAShip.md.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UGDTShipDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Stable id used in save games. Never change it once players have saves.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	FName ShipId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "0"))
	int32 Price = 0;

	// Own ship mesh (nose +X, shown at MeshScale, needs a socket for every weapon slot). Leave empty to keep the
	// pawn Blueprint's mesh with its rotation and materials; weapons then sit at the mesh center.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMesh> Mesh;

	// Size factor: relative to the Blueprint's mesh size, or the scale of the own Mesh.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "0.1"))
	float MeshScale = 1.f;

	// Material slot index -> material, e.g. a tinted hull. Slot 0 of the default mesh carries the damage flash.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	TMap<int32, TObjectPtr<UMaterialInterface>> MaterialOverrides;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	FGDTShipBaseValues BaseValues;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship")
	TArray<FGDTShipSlot> Slots;

	// Shows this ship on the pawn's mesh component. DefaultScale is the Blueprint's mesh scale, so applying twice
	// does not grow the ship.
	void ApplyLook(UStaticMeshComponent& MeshComponent, const FVector& DefaultScale) const;
};
