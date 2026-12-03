#pragma once

#include "CoreMinimal.h"
#include "Enemies/GDTEnemy.h"
#include "GDTEnemyShip.generated.h"

/**
 * Standard enemy ship: flies to its preferred distance from the target, circles it there and fires
 * straight ahead whenever its nose points at the target.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API AGDTEnemyShip : public AGDTEnemy
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void TickBehavior(float DeltaTime, AActor* CurrentTarget) override;

	// Distance to the target the ship tries to keep, in cm.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Behavior", meta = (ClampMin = "0"))
	float PreferredDistance = 900.f;

	// Inside PreferredDistance ± this the ship circles instead of coming closer or backing off.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Behavior", meta = (ClampMin = "0"))
	float DistanceTolerance = 150.f;

	// Speed while circling, as a share of the top speed.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Behavior", meta = (ClampMin = "0", ClampMax = "1"))
	float OrbitSpeedFactor = 0.5f;

	// Fires only at targets closer than this.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Behavior", meta = (ClampMin = "0"))
	float FireRange = 1400.f;

	// Fires only while the nose points at the target within this angle (degrees).
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Behavior", meta = (ClampMin = "0", ClampMax = "180"))
	float FireAngle = 15.f;

	// Beyond FireRange × this the ship looks where it flies instead of at the target.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Behavior", meta = (ClampMin = "1"))
	float AimRangeFactor = 1.5f;

private:
	// +1 or -1: the direction this ship circles in.
	float OrbitDirection = 1.f;
};
