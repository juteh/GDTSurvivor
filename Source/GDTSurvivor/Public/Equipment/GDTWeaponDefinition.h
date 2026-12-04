#pragma once

#include "CoreMinimal.h"
#include "Equipment/GDTItemDefinition.h"
#include "GDTWeaponDefinition.generated.h"

class AProjectileBase;
class UStaticMesh;
class USoundBase;

/**
 * A weapon: fires automatically from its mount on a weapon slot. The pattern (count, spread,
 * direction) lives here; the slot only gives the position.
 */
UCLASS(BlueprintType)
class GDTSURVIVOR_API UGDTWeaponDefinition : public UGDTItemDefinition
{
	GENERATED_BODY()

public:
	UGDTWeaponDefinition();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<AProjectileBase> ProjectileClass;

	// Seconds between shots, multiplied by the ship's FireIntervalMultiplier.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.05"))
	float FireInterval = 0.2f;

	// Damage of one projectile.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float Damage = 10.f;

	// Projectiles per shot (per side for Sides).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1"))
	int32 ProjectileCount = 1;

	// Fan of all projectiles of one shot (degrees).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float SpreadAngle = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	EGDTFireDirection Direction = EGDTFireDirection::Forward;

	// Projectiles get the closest enemy as homing target.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	bool bHoming = false;

	// Visible part attached to the slot socket. Projectiles start at its "Muzzle" socket if it has one.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> MountMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USoundBase> FireSound;

	// Base values with the effects applied, clamped: count 1..16, spread >= 0, interval >= 0.05 s.
	FGDTWeaponValues GetValues(const TArray<FGDTWeaponEffect>& WeaponEffects) const;

	// Yaw of every projectile of one shot, relative to the nose, sorted ascending. Forward: Count shots spread
	// evenly over [-Spread/2, +Spread/2]. Sides: the same fan around +90 and around -90 degrees.
	static void GetShotYaws(EGDTFireDirection InDirection, int32 Count, float Spread, TArray<float>& OutYaws);

	static constexpr int32 MaxProjectileCount = 16;
	static constexpr float MinFireInterval = 0.05f;
};
