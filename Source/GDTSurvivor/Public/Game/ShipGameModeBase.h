#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Objectives/Objective.h"
#include "ShipGameModeBase.generated.h"

/**
 * Parent class of BP_GameMode_Base. Listens to every player ship's UShipStatsComponent::OnDeath
 * (the ship only reports its death, the GameMode decides what it means) and forwards objective
 * events to the active objective. Its EnemySpawner decides which enemies spawn (from its spawn plan).
 */
UCLASS()
class GDTSURVIVOR_API AShipGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShipGameModeBase();

	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;

	// Counts the event on the active objective (if that objective tracks it).
	UFUNCTION(BlueprintCallable, Category = "Objective")
	void ReportObjectiveEvent(EObjectiveEvent Event);

	// Server: ends the run (time limit). Only the first call counts: no more respawns, every player gets their
	// payout (delivered value minus the death malus) and the result board.
	UFUNCTION(BlueprintCallable, Category = "Match")
	void FinishRun();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<class UGDTEnemySpawnerComponent> EnemySpawner;

	// Dropped cargo of a destroyed ship (BP_CargoWreck).
	UPROPERTY(EditDefaultsOnly, Category = "Death")
	TSubclassOf<class AGDTCargoWreck> CargoWreckClass;

	// Seconds between a ship's death and its respawn at the base.
	UPROPERTY(EditDefaultsOnly, Category = "Death", meta = (ClampMin = "0", Units = "s"))
	float RespawnDelay = 3.f;

	// Seconds a respawned ship cannot be damaged (it blinks).
	UPROPERTY(EditDefaultsOnly, Category = "Death", meta = (ClampMin = "0", Units = "s"))
	float RespawnInvulnerability = 2.f;

	// Payout lost per death (0.1 = 10 %), stacking, at most 100 %.
	UPROPERTY(EditDefaultsOnly, Category = "Death", meta = (ClampMin = "0", ClampMax = "1"))
	float PayoutMalusPerDeath = 0.1f;

private:
	// Runs inside the killing hit, before the ship destroys itself, so its controller is still known.
	// Counts the death, drops the cargo as a wreck and schedules the respawn.
	UFUNCTION()
	void HandleShipDeath(class UShipStatsComponent* Stats);

	void RespawnPlayer(TWeakObjectPtr<AController> Controller);

	// One respawn timer per waiting player.
	TMap<TWeakObjectPtr<AController>, FTimerHandle> RespawnTimers;

	// Set by FinishRun: no more respawns, results shown once.
	bool bRunEnded = false;
};
