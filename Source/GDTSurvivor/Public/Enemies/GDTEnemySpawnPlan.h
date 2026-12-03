#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "GDTEnemySpawnPlan.generated.h"

class UGDTEnemyDefinition;

/** One kind of enemy the spawner may pick while the intensity is inside the range. */
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTEnemySpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TObjectPtr<UGDTEnemyDefinition> Enemy;

	// 0 = tier 1.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 Tier = 0;

	// Relative chance against the other entries that are active at the same intensity.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MinIntensity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxIntensity = 100;
};

/**
 * What spawns how often during a match. Enemies appear on a ring around the players, just outside the view,
 * and the spawner keeps the number of living enemies at the count the intensity asks for.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UGDTEnemySpawnPlan : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGDTEnemySpawnPlan();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TArray<FGDTEnemySpawnEntry> Entries;

	// X = intensity, Y = number of living enemies for one player.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Count")
	FRuntimeFloatCurve EnemyCountByIntensity;

	// Each additional player adds this share of the count (0.6 = two players get 1.6 times as many).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Count", meta = (ClampMin = "0"))
	float ExtraPlayerFactor = 0.6f;

	// Never more living enemies than this.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Count", meta = (ClampMin = "1"))
	int32 MaxEnemies = 100;

	// Distance from a player to the spawn ring in cm. Must lie outside the camera view.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ring", meta = (ClampMin = "100"))
	float SpawnRadius = 2300.f;

	// Enemies farther than SpawnRadius × this from every player are moved to the ring ahead of the nearest one.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ring", meta = (ClampMin = "1"))
	float RelocateDistanceFactor = 1.5f;

	// Half angle of the cone ahead of the player's flight direction that relocated enemies are placed in.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ring", meta = (ClampMin = "0", ClampMax = "180"))
	float RelocateConeAngle = 60.f;

	// Seconds between spawn rounds.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0.05"))
	float SpawnInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "1"))
	int32 MaxSpawnsPerInterval = 2;

	// The number of living enemies for the given intensity and number of players, capped at MaxEnemies.
	int32 GetTargetEnemyCount(float Intensity, int32 PlayerCount) const;

	// A random entry active at this intensity, by weight. Null if none.
	const FGDTEnemySpawnEntry* PickEntry(float Intensity) const;
};
