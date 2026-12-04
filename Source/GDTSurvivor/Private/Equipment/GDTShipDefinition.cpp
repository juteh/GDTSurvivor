#include "Equipment/GDTShipDefinition.h"

#include "Components/StaticMeshComponent.h"

void UGDTShipDefinition::ApplyLook(UStaticMeshComponent& MeshComponent, const FVector& DefaultScale) const
{
	if (Mesh)
	{
		MeshComponent.SetStaticMesh(Mesh);
		MeshComponent.SetRelativeRotation(FRotator::ZeroRotator);
		MeshComponent.SetRelativeScale3D(FVector(MeshScale));
	}
	else
	{
		MeshComponent.SetRelativeScale3D(DefaultScale * MeshScale);
	}

	for (const TPair<int32, TObjectPtr<UMaterialInterface>>& Override : MaterialOverrides)
	{
		if (Override.Value)
		{
			MeshComponent.SetMaterial(Override.Key, Override.Value);
		}
	}
}
