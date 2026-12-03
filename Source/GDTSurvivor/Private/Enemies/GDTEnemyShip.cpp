#include "Enemies/GDTEnemyShip.h"

#include "Enemies/GDTEnemyMovementComponent.h"

void AGDTEnemyShip::BeginPlay()
{
	Super::BeginPlay();
	OrbitDirection = FMath::RandBool() ? 1.f : -1.f;
}

void AGDTEnemyShip::TickBehavior(float DeltaTime, AActor* CurrentTarget)
{
	FVector ToTarget = CurrentTarget->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	const float Distance = ToTarget.Size();
	const FVector Direction = ToTarget.GetSafeNormal();
	const FVector Tangent = FVector(-Direction.Y, Direction.X, 0.f) * OrbitDirection;

	if (Distance > PreferredDistance + DistanceTolerance)
	{
		EnemyMovement->SetMoveIntent(Direction + Tangent * 0.25f, 1.f);
	}
	else if (Distance < PreferredDistance - DistanceTolerance)
	{
		EnemyMovement->SetMoveIntent(-Direction + Tangent, OrbitSpeedFactor);
	}
	else
	{
		EnemyMovement->SetMoveIntent(Tangent, OrbitSpeedFactor);
	}

	if (Distance <= FireRange * AimRangeFactor)
	{
		EnemyMovement->SetFacingDirection(Direction);
	}
	else
	{
		EnemyMovement->ClearFacingDirection();
	}

	const float CosFireAngle = FMath::Cos(FMath::DegreesToRadians(FireAngle));
	if (Distance <= FireRange && FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), Direction) >= CosFireAngle)
	{
		TryFire();
	}
}
