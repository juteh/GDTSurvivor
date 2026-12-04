#include "Game/ShipGameModeBase.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Game/GDTRunPayout.h"
#include "Game/ShipPlayerController.h"
#include "Game/ShipGameState.h"
#include "Game/ShipPlayerState.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "Ship/ShipStatsComponent.h"
#include "World/GDTCargoWreck.h"
#include "Enemies/GDTEnemySpawnerComponent.h"

AShipGameModeBase::AShipGameModeBase()
{
	EnemySpawner = CreateDefaultSubobject<UGDTEnemySpawnerComponent>(TEXT("EnemySpawner"));
}

void AShipGameModeBase::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);

	if (UShipStatsComponent* Stats = PlayerPawn ? PlayerPawn->FindComponentByClass<UShipStatsComponent>() : nullptr)
	{
		Stats->OnDeath.AddUniqueDynamic(this, &AShipGameModeBase::HandleShipDeath);
	}
}

void AShipGameModeBase::HandleShipDeath(UShipStatsComponent* Stats)
{
	const APawn* Ship = Stats ? Cast<APawn>(Stats->GetOwner()) : nullptr;
	AController* Controller = Ship ? Ship->GetController() : nullptr;
	if (!Ship || !Controller || bRunEnded)
	{
		return;
	}

	if (AShipPlayerState* PlayerState = Controller->GetPlayerState<AShipPlayerState>())
	{
		PlayerState->AddDeath();

		// The cargo drops where the ship died; a ship without cargo leaves no wreck.
		const TArray<FMineralCount> Cargo = PlayerState->TakeCarriedMinerals();
		if (!Cargo.IsEmpty() && CargoWreckClass)
		{
			const FTransform Transform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Ship->GetActorLocation());
			if (AGDTCargoWreck* Wreck = GetWorld()->SpawnActorDeferred<AGDTCargoWreck>(CargoWreckClass, Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Wreck->SetCargo(Cargo);
				Wreck->FinishSpawning(Transform);
			}
		}
	}

	// The ship destroys itself (Blueprint death effects); the player gets a new one at the base.
	const TWeakObjectPtr<AController> WeakController = Controller;
	FTimerHandle& Timer = RespawnTimers.FindOrAdd(WeakController);
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &AShipGameModeBase::RespawnPlayer, WeakController),
		FMath::Max(RespawnDelay, KINDA_SMALL_NUMBER), false);
}

void AShipGameModeBase::RespawnPlayer(TWeakObjectPtr<AController> Controller)
{
	RespawnTimers.Remove(Controller);
	// The player left, or the run ended while it waited.
	if (!Controller.IsValid() || bRunEnded)
	{
		return;
	}
	// The old ship may still be possessed if its Blueprint did not destroy it.
	if (APawn* OldPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		OldPawn->Destroy();
	}
	RestartPlayer(Controller.Get());
	if (APlayerSpaceShipPawn* Ship = Cast<APlayerSpaceShipPawn>(Controller->GetPawn()))
	{
		Ship->StartSpawnProtection(RespawnInvulnerability);
	}
}

void AShipGameModeBase::ReportObjectiveEvent(EObjectiveEvent Event)
{
	const AShipGameState* ShipGameState = GetGameState<AShipGameState>();
	if (AObjective* Objective = ShipGameState ? ShipGameState->GetActiveObjective() : nullptr)
	{
		Objective->ReportEvent(Event);
	}
}

void AShipGameModeBase::FinishRun()
{
	if (bRunEnded)
	{
		return;
	}
	bRunEnded = true;

	for (TPair<TWeakObjectPtr<AController>, FTimerHandle>& Respawn : RespawnTimers)
	{
		GetWorldTimerManager().ClearTimer(Respawn.Value);
	}
	RespawnTimers.Reset();

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AShipPlayerController* PlayerController = Cast<AShipPlayerController>(It->Get());
		const AShipPlayerState* PlayerState = PlayerController ? PlayerController->GetPlayerState<AShipPlayerState>() : nullptr;
		if (!PlayerState)
		{
			continue;
		}
		const int32 Deaths = PlayerState->GetDeaths();
		const int32 Payout = GDTComputeRunPayout(PlayerState->GetDeliveredMineralValue(), Deaths, PayoutMalusPerDeath);
		const int32 MalusPercent = FMath::RoundToInt(FMath::Min(1.f, Deaths * PayoutMalusPerDeath) * 100.f);
		PlayerController->ClientShowResults(Payout, MalusPercent);
	}
}
