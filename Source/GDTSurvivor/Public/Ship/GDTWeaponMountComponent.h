#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Equipment/GDTEquipmentTypes.h"
#include "GDTWeaponMountComponent.generated.h"

class UGDTWeaponDefinition;
class UShipStatsComponent;

/**
 * One mounted weapon on the player ship: shows the weapon's mount mesh at its slot socket and, on the
 * server, fires the weapon's pattern automatically. Created by APlayerSpaceShipPawn::ApplyLoadout,
 * one per weapon in the loadout. Level-ups bound to the weapon arrive as weapon effects.
 */
UCLASS(ClassGroup = (GDTSurvivor))
class GDTSURVIVOR_API UGDTWeaponMountComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UGDTWeaponMountComponent();

	// Sets the weapon and its mount mesh.
	void Setup(const UGDTWeaponDefinition* InWeapon);

	// Level-up effects for this weapon (replaces the previous ones).
	void SetWeaponEffects(const TArray<FGDTWeaponEffect>& Effects);

	// Server: counts down and fires when ready. Fire interval and damage include the ship's stats.
	void TickFire(float DeltaTime, const UShipStatsComponent& Stats);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	const UGDTWeaponDefinition* GetWeapon() const { return Weapon; }

	// The weapon's values with its level-up effects.
	UFUNCTION(BlueprintPure, Category = "Weapon")
	FGDTWeaponValues GetValues() const;

	// Where this mount's shots start: its Muzzle socket when it sits on a ship socket, otherwise (ship mesh without
	// weapon sockets, the mount is at the mesh center) in front of the ship's nose, so shots never start in the hull.
	FVector GetShotOrigin() const;

	static const FName MuzzleSocket;

private:
	void Fire(const UShipStatsComponent& Stats, const FGDTWeaponValues& Values);

	UPROPERTY()
	TObjectPtr<const UGDTWeaponDefinition> Weapon;

	TArray<FGDTWeaponEffect> WeaponEffects;

	float Cooldown = 0.f;
};
