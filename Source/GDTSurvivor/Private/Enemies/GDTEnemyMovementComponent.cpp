#include "Enemies/GDTEnemyMovementComponent.h"

#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Enemies/GDTEnemy.h"
#include "Enemies/GDTEnemySubsystem.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	FVector Flat(const FVector& Vector)
	{
		return FVector(Vector.X, Vector.Y, 0.f);
	}
}

UGDTEnemyMovementComponent::UGDTEnemyMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UGDTEnemyMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner->HasAuthority())
	{
		// Clients get the position replicated.
		SetComponentTickEnabled(false);
		return;
	}

	QueryParams = FCollisionQueryParams(SCENE_QUERY_STAT(GDTEnemyAvoidance), false, Owner);

	// The level's ground planes lie in the flight plane's reach; enemies fly over them.
	TArray<AActor*> GroundPlanes;
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("groundplane"), GroundPlanes);
	QueryParams.AddIgnoredActors(GroundPlanes);
	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Owner->GetRootComponent()))
	{
		for (AActor* GroundPlane : GroundPlanes)
		{
			Root->IgnoreActorWhenMoving(GroundPlane, true);
		}
	}
}

void UGDTEnemyMovementComponent::SetMoveIntent(const FVector& Direction, float SpeedFactor)
{
	MoveDirection = Flat(Direction).GetSafeNormal();
	MoveSpeedFactor = FMath::Clamp(SpeedFactor, 0.f, 1.f);
}

void UGDTEnemyMovementComponent::SetFacingDirection(const FVector& Direction)
{
	FacingDirection = Flat(Direction).GetSafeNormal();
	bHasFacingDirection = !FacingDirection.IsNearlyZero();
}

void UGDTEnemyMovementComponent::ClearFacingDirection()
{
	bHasFacingDirection = false;
}

void UGDTEnemyMovementComponent::SetLimits(float InMaxSpeed, float InAcceleration, float InTurnRate)
{
	MaxSpeed = InMaxSpeed;
	Acceleration = InAcceleration;
	TurnRate = InTurnRate;
}

float UGDTEnemyMovementComponent::GetCollisionRadius() const
{
	if (const USphereComponent* Sphere = Cast<USphereComponent>(GetOwner()->GetRootComponent()))
	{
		return Sphere->GetScaledSphereRadius();
	}
	return 50.f;
}

void UGDTEnemyMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FVector DesiredVelocity = MoveDirection * MaxSpeed * MoveSpeedFactor;
	DesiredVelocity = SteerAroundObstacles(DesiredVelocity);
	DesiredVelocity += GetSeparation() * MaxSpeed * SeparationStrength;
	DesiredVelocity = DesiredVelocity.GetClampedToMaxSize(MaxSpeed);

	Velocity = Flat(FMath::VInterpConstantTo(Velocity, DesiredVelocity, DeltaTime, Acceleration));

	Move(DeltaTime);
	Turn(DeltaTime);
}

FVector UGDTEnemyMovementComponent::SteerAroundObstacles(const FVector& DesiredVelocity) const
{
	const float DesiredSpeed = DesiredVelocity.Size();
	if (DesiredSpeed < 1.f || AvoidanceStrength <= 0.f)
	{
		return DesiredVelocity;
	}

	const FVector Direction = DesiredVelocity / DesiredSpeed;
	const FVector Start = GetOwner()->GetActorLocation();
	const float LookAhead = FMath::Max(Velocity.Size(), MaxSpeed * 0.5f) * LookAheadTime;
	const FVector End = Start + Direction * LookAhead;

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	FHitResult Hit;
	if (!GetWorld()->SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(GetCollisionRadius()), QueryParams) || Hit.bStartPenetrating)
	{
		return DesiredVelocity;
	}

	// Turn along the obstacle's edge, to the side the enemy already leans to; the closer, the harder.
	const FVector Normal = Flat(Hit.ImpactNormal).GetSafeNormal();
	FVector Tangent(-Normal.Y, Normal.X, 0.f);
	if (FVector::DotProduct(Tangent, Direction) < 0.f)
	{
		Tangent = -Tangent;
	}
	const float Urgency = 1.f - Hit.Time;
	const FVector Steered = (Direction + (Tangent + Normal) * AvoidanceStrength * Urgency).GetSafeNormal();
	return Steered * DesiredSpeed;
}

FVector UGDTEnemyMovementComponent::GetSeparation() const
{
	const UGDTEnemySubsystem* Enemies = GetWorld()->GetSubsystem<UGDTEnemySubsystem>();
	if (!Enemies || SeparationStrength <= 0.f)
	{
		return FVector::ZeroVector;
	}

	const AActor* Owner = GetOwner();
	const FVector Location = Owner->GetActorLocation();
	const float Radius = GetCollisionRadius() * SeparationRadiusFactor;

	FVector Push = FVector::ZeroVector;
	for (const AGDTEnemy* Other : Enemies->GetEnemies())
	{
		if (!Other || Other == Owner)
		{
			continue;
		}
		const FVector Offset = Flat(Location - Other->GetActorLocation());
		const float Distance = Offset.Size();
		if (Distance < Radius && Distance > KINDA_SMALL_NUMBER)
		{
			Push += Offset / Distance * (1.f - Distance / Radius);
		}
	}
	return Push.GetClampedToMaxSize(1.f);
}

void UGDTEnemyMovementComponent::Move(float DeltaTime)
{
	AActor* Owner = GetOwner();
	const FVector Delta = Velocity * DeltaTime;
	if (Delta.IsNearlyZero())
	{
		return;
	}

	FHitResult Hit;
	Owner->AddActorWorldOffset(Delta, true, &Hit);
	if (!Hit.bBlockingHit)
	{
		return;
	}

	const FVector Normal = Flat(Hit.Normal).GetSafeNormal();
	if (Hit.bStartPenetrating)
	{
		// Stuck inside something (spawned into it, pushed by the player): step out.
		Owner->AddActorWorldOffset(Normal * (Hit.PenetrationDepth + 1.f), false);
		return;
	}

	const float ImpactSpeed = -FVector::DotProduct(Velocity, Normal);
	if (ImpactSpeed > 0.f)
	{
		// Slide along the surface with the rest of this step.
		Velocity += Normal * ImpactSpeed;
		Owner->AddActorWorldOffset(FVector::VectorPlaneProject(Delta * (1.f - Hit.Time), Normal), true);
	}
	OnBlocked.Broadcast(Hit, FMath::Max(ImpactSpeed, 0.f));
}

void UGDTEnemyMovementComponent::Turn(float DeltaTime)
{
	AActor* Owner = GetOwner();
	const FVector Facing = bHasFacingDirection ? FacingDirection : Velocity.GetSafeNormal();
	if (Facing.IsNearlyZero())
	{
		return;
	}

	const float CurrentYaw = Owner->GetActorRotation().Yaw;
	const float TargetYaw = Facing.Rotation().Yaw;
	const float Step = TurnRate * DeltaTime;
	const float NewYaw = CurrentYaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw), -Step, Step);
	Owner->SetActorRotation(FRotator(0.f, NewYaw, 0.f));
}
