#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GDTEnemyDefinition.generated.h"

class AGDTEnemy;

/** Values of one strength tier of an enemy type. Tier 1 is the first entry. */
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTEnemyTier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
	float MaxHealth = 30.f;

	// Top speed in cm/s.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float MaxSpeed = 600.f;

	// How fast the speed changes, in cm/s².
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float Acceleration = 1500.f;

	// Degrees per second.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float TurnRate = 240.f;

	// Damage to a player ship the enemy flies into. 0 = none.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float ContactDamage = 0.f;

	// Seconds between shots. 0 = does not shoot.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float FireInterval = 1.5f;

	// Multiplies the damage of the enemy's projectile class.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	float ProjectileDamageMultiplier = 1.f;

	// Size of the whole enemy (mesh and collision).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0.1"))
	float Scale = 1.f;

	// Experience pickups dropped on death.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
	int32 ExperienceDrops = 1;
};

/**
 * One enemy type (standard ship, turret, mine …): which actor class it uses and its strength tiers.
 * The spawn plan picks a type and a tier; the enemy reads its values from here.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UGDTEnemyDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TSubclassOf<AGDTEnemy> EnemyClass;

	// Tier 1, 2, 3 …
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TArray<FGDTEnemyTier> Tiers;

	// The tier at TierIndex (0 = tier 1), clamped to the existing tiers.
	const FGDTEnemyTier& GetTier(int32 TierIndex) const;
};
