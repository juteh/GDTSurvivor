#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GDTEnemyMovementComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnEnemyMovementBlocked, const FHitResult& /*Hit*/, float /*ImpactSpeed*/);

/**
 * Moves an enemy without physics simulation (server only): steers towards the wanted direction, looks ahead and
 * steers around obstacles, keeps a soft distance to other enemies and sweeps every step against the world.
 * The owner says where it wants to go (SetMoveIntent) and where to look (SetFacingDirection).
 */
UCLASS(ClassGroup = (GDTSurvivor), meta = (BlueprintSpawnableComponent))
class GDTSURVIVOR_API UGDTEnemyMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGDTEnemyMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Direction in the XY plane (normalized or zero) and share of the top speed (0..1).
	void SetMoveIntent(const FVector& Direction, float SpeedFactor = 1.f);

	// The enemy turns to this direction. Without one it turns to its flight direction.
	void SetFacingDirection(const FVector& Direction);
	void ClearFacingDirection();

	void SetLimits(float InMaxSpeed, float InAcceleration, float InTurnRate);

	FVector GetVelocity() const { return Velocity; }
	float GetMaxSpeed() const { return MaxSpeed; }

	// Hit something it could not pass (asteroid, player ship …). Impact speed in cm/s along the hit normal.
	FOnEnemyMovementBlocked OnBlocked;

	// Seconds of flight the enemy looks ahead for obstacles. Fast enemies therefore see them from farther away.
	UPROPERTY(EditAnywhere, Category = "Avoidance", meta = (ClampMin = "0"))
	float LookAheadTime = 0.5f;

	// How strongly the enemy steers around an obstacle ahead. 0 = flies straight into it.
	UPROPERTY(EditAnywhere, Category = "Avoidance", meta = (ClampMin = "0"))
	float AvoidanceStrength = 1.5f;

	// Other enemies closer than collision radius × this push the enemy away.
	UPROPERTY(EditAnywhere, Category = "Separation", meta = (ClampMin = "0"))
	float SeparationRadiusFactor = 3.f;

	// Push from other enemies as a share of the top speed.
	UPROPERTY(EditAnywhere, Category = "Separation", meta = (ClampMin = "0"))
	float SeparationStrength = 0.8f;

protected:
	virtual void BeginPlay() override;

private:
	FVector SteerAroundObstacles(const FVector& DesiredVelocity) const;
	FVector GetSeparation() const;
	void Move(float DeltaTime);
	void Turn(float DeltaTime);
	float GetCollisionRadius() const;

	FVector MoveDirection = FVector::ZeroVector;
	float MoveSpeedFactor = 0.f;
	FVector FacingDirection = FVector::ZeroVector;
	bool bHasFacingDirection = false;

	FVector Velocity = FVector::ZeroVector;
	float MaxSpeed = 600.f;
	float Acceleration = 1500.f;
	float TurnRate = 240.f;

	FCollisionQueryParams QueryParams;
};
