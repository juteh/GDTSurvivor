#include "Enemies/GDTEnemy.h"

#include "Combat/ProjectileBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/GDTEnemyMovementComponent.h"
#include "Enemies/GDTEnemySubsystem.h"
#include "Engine/World.h"
#include "Game/ShipGameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Ship/PlayerSpaceShipPawn.h"

AGDTEnemy::AGDTEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	// Clients play the explosion when the enemy is destroyed; it must not vanish by relevancy.
	bAlwaysRelevant = true;

	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	Tags.Add(TEXT("enemy"));

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(60.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Pawn"));
	// Enemies only push each other softly (movement separation), no hard blocking.
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	CollisionSphere->SetCanEverAffectNavigation(false);
	RootComponent = CollisionSphere;

	EnemyMovement = CreateDefaultSubobject<UGDTEnemyMovementComponent>(TEXT("EnemyMovement"));
}

void AGDTEnemy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGDTEnemy, Definition);
	DOREPLIFETIME(AGDTEnemy, TierIndex);
	DOREPLIFETIME(AGDTEnemy, Health);
	DOREPLIFETIME(AGDTEnemy, MaxHealth);
}

void AGDTEnemy::InitEnemy(const UGDTEnemyDefinition* InDefinition, int32 InTierIndex)
{
	Definition = InDefinition;
	TierIndex = InTierIndex;
}

void AGDTEnemy::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && !Definition)
	{
		Definition = DefaultDefinition;
	}
	ApplyTier();
	if (HasAuthority())
	{
		Health = MaxHealth;
		EnemyMovement->OnBlocked.AddUObject(this, &AGDTEnemy::HandleBlocked);
	}

	TArray<USceneComponent*> SceneComponents;
	GetComponents(SceneComponents);
	for (USceneComponent* Component : SceneComponents)
	{
		if (Component->GetFName() == MuzzleComponentName)
		{
			Muzzle = Component;
			break;
		}
	}

	if (UStaticMeshComponent* Mesh = FindComponentByClass<UStaticMeshComponent>())
	{
		FlashMaterial = DamageFlashMaterial
			? Mesh->CreateDynamicMaterialInstance(0, DamageFlashMaterial)
			: Mesh->CreateDynamicMaterialInstance(0);
	}

	LastLocation = GetActorLocation();
	if (UGDTEnemySubsystem* Enemies = GetWorld()->GetSubsystem<UGDTEnemySubsystem>())
	{
		Enemies->RegisterEnemy(this);
	}
}

void AGDTEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGDTEnemySubsystem* Enemies = GetWorld()->GetSubsystem<UGDTEnemySubsystem>())
	{
		Enemies->UnregisterEnemy(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AGDTEnemy::OnRep_Definition()
{
	ApplyTier();
}

void AGDTEnemy::ApplyTier()
{
	Tier = Definition ? Definition->GetTier(TierIndex) : FGDTEnemyTier();
	SetActorScale3D(FVector(Tier.Scale));
	EnemyMovement->SetLimits(Tier.MaxSpeed, Tier.Acceleration, Tier.TurnRate);
	if (HasAuthority())
	{
		MaxHealth = Tier.MaxHealth;
	}
}

void AGDTEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HasAuthority() && !bDead)
	{
		TargetRefreshTime -= DeltaTime;
		if (TargetRefreshTime <= 0.f || !Target.IsValid())
		{
			RefreshTarget();
			TargetRefreshTime = TargetRefreshInterval;
		}

		FireCooldown -= DeltaTime;
		if (AActor* CurrentTarget = Target.Get())
		{
			TickBehavior(DeltaTime, CurrentTarget);
		}
		else
		{
			EnemyMovement->SetMoveIntent(FVector::ZeroVector, 0.f);
		}
	}

	UpdateLook(DeltaTime);
}

void AGDTEnemy::RefreshTarget()
{
	Target.Reset();
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	float BestDistance = TNumericLimits<float>::Max();
	for (const APlayerState* OtherPlayerState : GameState->PlayerArray)
	{
		APawn* Pawn = OtherPlayerState ? OtherPlayerState->GetPawn() : nullptr;
		if (!Pawn || !Pawn->IsA<APlayerSpaceShipPawn>())
		{
			continue;
		}
		const float Distance = FVector::DistSquared2D(Pawn->GetActorLocation(), GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Target = Pawn;
		}
	}
}

bool AGDTEnemy::TryFire()
{
	if (FireCooldown > 0.f || Tier.FireInterval <= 0.f || !ProjectileClass)
	{
		return false;
	}
	FireCooldown = Tier.FireInterval;

	const FTransform SpawnTransform = Muzzle
		? Muzzle->GetComponentTransform()
		: FTransform(GetActorRotation(), GetActorLocation() + GetActorForwardVector() * CollisionSphere->GetScaledSphereRadius());

	AProjectileBase* Projectile = GetWorld()->SpawnActorDeferred<AProjectileBase>(ProjectileClass,
		FTransform(SpawnTransform.GetRotation(), SpawnTransform.GetLocation()), this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Projectile)
	{
		return false;
	}
	Projectile->OriginType = EProjectileOrigin::AI;
	Projectile->ProjectileDamage *= Tier.ProjectileDamageMultiplier;
	UGameplayStatics::FinishSpawningActor(Projectile, FTransform(SpawnTransform.GetRotation(), SpawnTransform.GetLocation()));

	// No friendly fire: enemy shots fly through enemies (the player ship is a PhysicsBody, not a Pawn).
	if (UPrimitiveComponent* ProjectileRoot = Cast<UPrimitiveComponent>(Projectile->GetRootComponent()))
	{
		ProjectileRoot->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}

	MulticastPlayFireSound();
	return true;
}

void AGDTEnemy::MulticastPlayFireSound_Implementation()
{
	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}
}

float AGDTEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}
	// No friendly fire between enemies.
	if (DamageCauser && DamageCauser != this && (DamageCauser->IsA<AGDTEnemy>() || Cast<AGDTEnemy>(DamageCauser->GetInstigator())))
	{
		return 0.f;
	}

	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	const float OldHealth = Health;
	Health = FMath::Max(Health - Applied, 0.f);
	OnRep_Health(OldHealth);

	if (Health <= 0.f)
	{
		Die();
	}
	return Applied;
}

void AGDTEnemy::OnRep_Health(float OldHealth)
{
	if (Health < OldHealth)
	{
		FlashTimeLeft = DamageFlashDuration;
	}
}

void AGDTEnemy::HandleBlocked(const FHitResult& Hit, float ImpactSpeed)
{
	AActor* Other = Hit.GetActor();
	if (!Other || bDead)
	{
		return;
	}

	if (Other->IsA<APlayerSpaceShipPawn>())
	{
		if (Tier.ContactDamage <= 0.f)
		{
			return;
		}
		const float Now = GetWorld()->GetTimeSeconds();
		const float* LastTime = LastContactTimes.Find(Other);
		if (!LastTime || Now - *LastTime >= ContactDamageCooldown)
		{
			LastContactTimes.Add(Other, Now);
			UGameplayStatics::ApplyDamage(Other, Tier.ContactDamage, nullptr, this, nullptr);
		}
		return;
	}

	if (ImpactSpeed > CrashMinSpeed)
	{
		UGameplayStatics::ApplyDamage(this, (ImpactSpeed - CrashMinSpeed) * CrashDamagePerSpeed, nullptr, Other, nullptr);
	}
}

void AGDTEnemy::Die()
{
	bDead = true;

	if (ExperiencePickupClass)
	{
		for (int32 Index = 0; Index < Tier.ExperienceDrops; ++Index)
		{
			const FVector Offset = Index == 0 ? FVector::ZeroVector : FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 60.f;
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<AActor>(ExperiencePickupClass, GetActorLocation() + Offset, FRotator::ZeroRotator, Params);
		}
	}

	if (AShipGameModeBase* GameMode = GetWorld()->GetAuthGameMode<AShipGameModeBase>())
	{
		GameMode->ReportObjectiveEvent(EObjectiveEvent::EnemyDestroyed);
	}
	Destroy();
}

void AGDTEnemy::Destroyed()
{
	// Runs on the server and on every client when the enemy dies (not when the level is unloaded).
	if (UWorld* World = GetWorld(); World && !World->bIsTearingDown)
	{
		if (DeathSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
		}
		if (DeathEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, DeathEffect, GetActorLocation());
		}
	}
	Super::Destroyed();
}

FVector AGDTEnemy::GetVelocity() const
{
	return HasAuthority() ? EnemyMovement->GetVelocity() : EstimatedVelocity;
}

void AGDTEnemy::UpdateLook(float DeltaTime)
{
	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		const FVector Location = GetActorLocation();
		EstimatedVelocity = FMath::VInterpTo(EstimatedVelocity, (Location - LastLocation) / DeltaTime, DeltaTime, 10.f);
		LastLocation = Location;
	}

	const float ThrustShare = Tier.MaxSpeed > 0.f ? FMath::Clamp(GetVelocity().Size() / Tier.MaxSpeed, 0.f, 1.f) : 0.f;
	TArray<UNiagaraComponent*> Thrusters;
	GetComponents(Thrusters);
	for (UNiagaraComponent* Thruster : Thrusters)
	{
		Thruster->SetFloatParameter(ThrusterParameter, ThrustShare);
	}

	if (FlashMaterial && FlashTimeLeft > 0.f)
	{
		FlashTimeLeft = FMath::Max(FlashTimeLeft - DeltaTime, 0.f);
		FlashMaterial->SetScalarParameterValue(DamageFlashParameter, FlashTimeLeft / DamageFlashDuration);
	}
}
