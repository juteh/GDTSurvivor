#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GDTEnemySpawnerComponent.generated.h"

class AGDTEnemy;
class UGDTEnemySpawnPlan;

/**
 * Part of the GameMode (server only). Keeps the number of living enemies at what the spawn plan asks for at the
 * current intensity: spawns them on a ring around the players just outside the view, never inside another
 * player's ring, and moves enemies left far behind to the ring ahead of the player.
 */
UCLASS(ClassGroup = (GDTSurvivor), meta = (BlueprintSpawnableComponent))
class GDTSURVIVOR_API UGDTEnemySpawnerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Nothing spawns without a plan.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<UGDTEnemySpawnPlan> SpawnPlan;

	// Name of the integer or float variable on the game state that holds the intensity.
	UPROPERTY(EditAnywhere, Category = "Enemies")
	FName IntensityPropertyName = TEXT("Intensity");

	// Seconds between checks for enemies left far behind.
	UPROPERTY(EditAnywhere, Category = "Enemies", meta = (ClampMin = "0.1"))
	float RelocateInterval = 1.f;

	// Tries per spawn to find a free place on the ring.
	UPROPERTY(EditAnywhere, Category = "Enemies", meta = (ClampMin = "1"))
	int32 SpawnAttempts = 6;

	// Radius kept free of obstacles and ships around a spawn point, in cm.
	UPROPERTY(EditAnywhere, Category = "Enemies", meta = (ClampMin = "0"))
	float SpawnClearance = 150.f;

protected:
	virtual void BeginPlay() override;

private:
	void SpawnTick();
	void RelocateTick();

	TArray<APawn*> GetPlayerShips() const;
	float GetIntensity() const;
	APawn* GetPlayerWithFewestEnemies(const TArray<APawn*>& Players) const;

	// A free point on Player's ring that lies outside every other player's ring. Within ConeAngle degrees of
	// PreferredDirection if that is set.
	bool FindRingPoint(const APawn* Player, const TArray<APawn*>& Players, const FVector& PreferredDirection,
		float ConeAngle, FVector& OutLocation) const;

	FTimerHandle SpawnTimer;
	FTimerHandle RelocateTimer;
};
