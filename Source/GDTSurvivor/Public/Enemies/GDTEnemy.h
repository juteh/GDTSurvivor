#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Enemies/GDTEnemyDefinition.h"
#include "GDTEnemy.generated.h"

class AProjectileBase;
class UGDTEnemyMovementComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class USceneComponent;
class USoundBase;
class USphereComponent;

/**
 * Base of every enemy. Gets its values from a UGDTEnemyDefinition tier, moves with UGDTEnemyMovementComponent
 * (no AI controller, no navigation), takes damage, flashes, explodes and drops experience. Subclasses decide
 * how the enemy behaves towards its target (TickBehavior). Runs its logic on the server; clients only show it.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API AGDTEnemy : public APawn
{
	GENERATED_BODY()

public:
	AGDTEnemy();

	// Sets type and tier. Call on the server before FinishSpawning.
	void InitEnemy(const UGDTEnemyDefinition* InDefinition, int32 InTierIndex);

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual FVector GetVelocity() const override;

	// The player ship this enemy is after (server). Null if there is none.
	AActor* GetTarget() const { return Target.Get(); }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	float GetMaxHealth() const { return MaxHealth; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Destroyed() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Server, every frame while a target exists: set the movement intent and fire.
	virtual void TickBehavior(float DeltaTime, AActor* CurrentTarget) {}

	// Fires ProjectileClass from the muzzle if the fire interval has passed. True if it fired.
	bool TryFire();

	const FGDTEnemyTier& GetTier() const { return Tier; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UGDTEnemyMovementComponent> EnemyMovement;

	// Used when the enemy is not spawned by the spawner (placed in a level).
	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	TObjectPtr<const UGDTEnemyDefinition> DefaultDefinition;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Weapon")
	TSubclassOf<AProjectileBase> ProjectileClass;

	// Name of the scene component the projectiles start from. Without one they start at the nose.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Weapon")
	FName MuzzleComponentName = TEXT("projectile_spawn_point");

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Weapon")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Death")
	TObjectPtr<USoundBase> DeathSound;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Death")
	TObjectPtr<UNiagaraSystem> DeathEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Death")
	TSubclassOf<AActor> ExperiencePickupClass;

	// Material of the first mesh, made dynamic so DamageFlashParameter can light up on hits.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Look")
	TObjectPtr<UMaterialInterface> DamageFlashMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Look")
	FName DamageFlashParameter = TEXT("Damage_Intensity");

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Look", meta = (ClampMin = "0.01"))
	float DamageFlashDuration = 0.3f;

	// Niagara float parameter of the thrusters, set to speed / top speed.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Look")
	FName ThrusterParameter = TEXT("Emissive_Boost");

	// Hitting an obstacle faster than this (cm/s) damages the enemy.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Crash", meta = (ClampMin = "0"))
	float CrashMinSpeed = 250.f;

	// Crash damage per cm/s above CrashMinSpeed.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Crash", meta = (ClampMin = "0"))
	float CrashDamagePerSpeed = 0.1f;

	// Seconds between two contact hits on the same player ship.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Crash", meta = (ClampMin = "0"))
	float ContactDamageCooldown = 1.f;

	// Seconds between looking for the nearest player.
	UPROPERTY(EditDefaultsOnly, Category = "Enemy", meta = (ClampMin = "0.05"))
	float TargetRefreshInterval = 0.5f;

private:
	void ApplyTier();
	void RefreshTarget();
	void HandleBlocked(const FHitResult& Hit, float ImpactSpeed);
	void Die();
	void UpdateLook(float DeltaTime);

	UFUNCTION()
	void OnRep_Health(float OldHealth);

	UFUNCTION()
	void OnRep_Definition();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayFireSound();

	UPROPERTY(ReplicatedUsing = OnRep_Definition)
	TObjectPtr<const UGDTEnemyDefinition> Definition;

	UPROPERTY(ReplicatedUsing = OnRep_Definition)
	int32 TierIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Health)
	float Health = 1.f;

	UPROPERTY(Replicated)
	float MaxHealth = 1.f;

	FGDTEnemyTier Tier;
	bool bDead = false;

	TWeakObjectPtr<AActor> Target;
	float TargetRefreshTime = 0.f;
	float FireCooldown = 0.f;
	TMap<TWeakObjectPtr<AActor>, float> LastContactTimes;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Muzzle;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FlashMaterial;
	float FlashTimeLeft = 0.f;

	// Velocity estimated from the position (clients have no movement simulation).
	FVector LastLocation = FVector::ZeroVector;
	FVector EstimatedVelocity = FVector::ZeroVector;
};
