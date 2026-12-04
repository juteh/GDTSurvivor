#pragma once

#include "CoreMinimal.h"
#include "GDTEquipmentTypes.generated.h"

// Kind of slot on a ship; every item fits exactly one slot type.
UENUM(BlueprintType)
enum class EGDTSlotType : uint8
{
	PrimaryWeapon,
	SecondaryWeapon,
	Shield,
	Armor,
	Engine,
	Module
};

// Where a weapon fires, relative to the ship's nose.
UENUM(BlueprintType)
enum class EGDTFireDirection : uint8
{
	// Along the nose.
	Forward,
	// To the left and to the right (90 degrees), like a broadside.
	Sides
};

// Value of one mounted weapon that level-ups can change.
UENUM(BlueprintType)
enum class EGDTWeaponStat : uint8
{
	ProjectileCount,
	SpreadAngle,
	Damage,
	FireInterval
};

// One change to a weapon value: (base + Additive) * Multiplier, summed/multiplied over all effects.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTWeaponEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EGDTWeaponStat Stat = EGDTWeaponStat::ProjectileCount;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float Additive = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float Multiplier = 1.f;
};

// Final values of one mounted weapon after its effects.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTWeaponValues
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	int32 ProjectileCount = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	float SpreadAngle = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	float Damage = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon")
	float FireInterval = 0.2f;
};

// One slot of a ship. Weapon slots name the mesh socket their mount is attached to.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTShipSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	EGDTSlotType SlotType = EGDTSlotType::PrimaryWeapon;

	// Socket on the ship mesh (e.g. Hardpoint_Primary_0). Only used by weapon slots.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	FName SocketName;
};

// Base values of a ship before equipment and level-ups.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FGDTShipBaseValues
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "0"))
	float MaxShield = 100.f;

	// Acceleration along the nose at full input (cm/s²).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "1"))
	float Thrust = 1700.f;

	// Fastest turn rate (degrees per second).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "1"))
	float MaxTurnSpeed = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship", meta = (ClampMin = "1"))
	float MaxBoostEnergy = 100.f;
};
