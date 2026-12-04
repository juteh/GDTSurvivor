#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Minerals/MineralDefinition.h"
#include "GDTCargoWreck.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * The cargo a destroyed player ship carried. Spawned by the GameMode at the death position and kept until the
 * run ends; the first player ship that touches it takes the whole cargo (server).
 * BP_CargoWreck only sets the mesh and materials.
 */
UCLASS()
class GDTSURVIVOR_API AGDTCargoWreck : public AActor
{
	GENERATED_BODY()

public:
	AGDTCargoWreck();

	// Tag used by the HUD arrow to find wrecks.
	static const FName WreckTag;

	// Server: set before the wreck finishes spawning.
	void SetCargo(const TArray<FMineralCount>& InCargo);

	const TArray<FMineralCount>& GetCargo() const { return Cargo; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wreck")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wreck")
	TObjectPtr<UStaticMeshComponent> Mesh;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
	UPROPERTY(Replicated)
	TArray<FMineralCount> Cargo;

	// Server: gives the cargo to this ship if it is a living, possessed player ship.
	bool TryCollect(AActor* OtherActor);

	void RetryOverlappingShips();

	FTimerHandle RetryTimer;

	// Two ships touching it in the same frame: only the first one gets the cargo.
	bool bCollected = false;
};
