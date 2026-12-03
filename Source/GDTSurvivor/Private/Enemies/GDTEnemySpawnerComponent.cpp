#include "Enemies/GDTEnemySpawnerComponent.h"

#include "Enemies/GDTEnemy.h"
#include "Enemies/GDTEnemyDefinition.h"
#include "Enemies/GDTEnemySpawnPlan.h"
#include "Enemies/GDTEnemySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "TimerManager.h"

void UGDTEnemySpawnerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!SpawnPlan || !GetOwner()->HasAuthority())
	{
		return;
	}
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(SpawnTimer, this, &UGDTEnemySpawnerComponent::SpawnTick, SpawnPlan->SpawnInterval, true);
	Timers.SetTimer(RelocateTimer, this, &UGDTEnemySpawnerComponent::RelocateTick, RelocateInterval, true);
}

TArray<APawn*> UGDTEnemySpawnerComponent::GetPlayerShips() const
{
	TArray<APawn*> Players;
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (const APlayerState* PlayerState : GameState->PlayerArray)
		{
			APawn* Pawn = PlayerState ? PlayerState->GetPawn() : nullptr;
			if (Pawn && Pawn->IsA<APlayerSpaceShipPawn>())
			{
				Players.Add(Pawn);
			}
		}
	}
	return Players;
}

float UGDTEnemySpawnerComponent::GetIntensity() const
{
	// The intensity still lives in the Blueprint game state; read it by name.
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return 0.f;
	}
	const FNumericProperty* Property = FindFProperty<FNumericProperty>(GameState->GetClass(), IntensityPropertyName);
	if (!Property)
	{
		return 0.f;
	}
	const void* Value = Property->ContainerPtrToValuePtr<void>(GameState);
	return Property->IsInteger()
		? static_cast<float>(Property->GetSignedIntPropertyValue(Value))
		: static_cast<float>(Property->GetFloatingPointPropertyValue(Value));
}

APawn* UGDTEnemySpawnerComponent::GetPlayerWithFewestEnemies(const TArray<APawn*>& Players) const
{
	TMap<const AActor*, int32> Counts;
	for (const AGDTEnemy* Enemy : GetWorld()->GetSubsystem<UGDTEnemySubsystem>()->GetEnemies())
	{
		if (Enemy && Enemy->GetTarget())
		{
			++Counts.FindOrAdd(Enemy->GetTarget());
		}
	}

	APawn* Best = nullptr;
	int32 BestCount = MAX_int32;
	for (APawn* Player : Players)
	{
		const int32 Count = Counts.FindRef(Player);
		if (Count < BestCount || (Count == BestCount && FMath::RandBool()))
		{
			Best = Player;
			BestCount = Count;
		}
	}
	return Best;
}

bool UGDTEnemySpawnerComponent::FindRingPoint(const APawn* Player, const TArray<APawn*>& Players,
	const FVector& PreferredDirection, float ConeAngle, FVector& OutLocation) const
{
	const float Radius = SpawnPlan->SpawnRadius;
	const FVector Center = Player->GetActorLocation();
	const bool bUseCone = !PreferredDirection.IsNearlyZero();
	const float BaseYaw = bUseCone ? PreferredDirection.Rotation().Yaw : 0.f;

	TArray<AActor*> GroundPlanes;
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("groundplane"), GroundPlanes);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GDTEnemySpawn), false);
	Params.AddIgnoredActors(GroundPlanes);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);

	for (int32 Attempt = 0; Attempt < SpawnAttempts; ++Attempt)
	{
		const float Yaw = bUseCone ? BaseYaw + FMath::FRandRange(-ConeAngle, ConeAngle) : FMath::FRandRange(0.f, 360.f);
		const FVector Candidate = Center + FRotator(0.f, Yaw, 0.f).Vector() * Radius;

		// Where the rings of two players overlap nothing spawns, so nothing appears between them.
		bool bInsideOtherRing = false;
		for (const APawn* Other : Players)
		{
			if (Other != Player && FVector::Dist2D(Candidate, Other->GetActorLocation()) < Radius)
			{
				bInsideOtherRing = true;
				break;
			}
		}
		if (bInsideOtherRing)
		{
			continue;
		}

		if (GetWorld()->OverlapAnyTestByObjectType(Candidate, FQuat::Identity, ObjectParams,
			FCollisionShape::MakeSphere(SpawnClearance), Params))
		{
			continue;
		}

		OutLocation = Candidate;
		return true;
	}
	return false;
}

void UGDTEnemySpawnerComponent::SpawnTick()
{
	const TArray<APawn*> Players = GetPlayerShips();
	if (Players.IsEmpty())
	{
		return;
	}

	const float Intensity = GetIntensity();
	const int32 Living = GetWorld()->GetSubsystem<UGDTEnemySubsystem>()->GetEnemies().Num();
	const int32 Missing = SpawnPlan->GetTargetEnemyCount(Intensity, Players.Num()) - Living;

	for (int32 Index = 0; Index < FMath::Min(Missing, SpawnPlan->MaxSpawnsPerInterval); ++Index)
	{
		const FGDTEnemySpawnEntry* Entry = SpawnPlan->PickEntry(Intensity);
		const APawn* Player = GetPlayerWithFewestEnemies(Players);
		if (!Entry || !Entry->Enemy->EnemyClass || !Player)
		{
			return;
		}

		FVector Location;
		if (!FindRingPoint(Player, Players, FVector::ZeroVector, 0.f, Location))
		{
			continue;
		}

		const FRotator Facing = (Player->GetActorLocation() - Location).GetSafeNormal2D().Rotation();
		const FTransform Transform(Facing, Location);
		AGDTEnemy* Enemy = GetWorld()->SpawnActorDeferred<AGDTEnemy>(Entry->Enemy->EnemyClass, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Enemy)
		{
			Enemy->InitEnemy(Entry->Enemy, Entry->Tier);
			UGameplayStatics::FinishSpawningActor(Enemy, Transform);
		}
	}
}

void UGDTEnemySpawnerComponent::RelocateTick()
{
	const TArray<APawn*> Players = GetPlayerShips();
	if (Players.IsEmpty())
	{
		return;
	}

	const float MaxDistance = SpawnPlan->SpawnRadius * SpawnPlan->RelocateDistanceFactor;
	const TArray<TObjectPtr<AGDTEnemy>> Enemies = GetWorld()->GetSubsystem<UGDTEnemySubsystem>()->GetEnemies();
	for (AGDTEnemy* Enemy : Enemies)
	{
		if (!Enemy)
		{
			continue;
		}

		APawn* Nearest = nullptr;
		float NearestDistance = TNumericLimits<float>::Max();
		for (APawn* Player : Players)
		{
			const float Distance = FVector::Dist2D(Enemy->GetActorLocation(), Player->GetActorLocation());
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				Nearest = Player;
			}
		}
		if (NearestDistance <= MaxDistance)
		{
			continue;
		}

		// Ahead of the player's flight direction, so the enemy comes back into play.
		const FVector Ahead = Nearest->GetVelocity().Size2D() > 100.f ? Nearest->GetVelocity().GetSafeNormal2D() : FVector::ZeroVector;
		FVector Location;
		if (FindRingPoint(Nearest, Players, Ahead, SpawnPlan->RelocateConeAngle, Location))
		{
			const FRotator Facing = (Nearest->GetActorLocation() - Location).GetSafeNormal2D().Rotation();
			Enemy->TeleportTo(Location, Facing);
		}
	}
}
