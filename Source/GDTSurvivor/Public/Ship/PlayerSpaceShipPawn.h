// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PlayerSpaceShipPawn.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UDamageType;
class UPrimitiveComponent;
class UWidget;
struct FInputActionValue;
struct FHitResult;

class UGDTWeaponMountComponent;
enum class EShipStat : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShipWeaponsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnBoostEnergyChanged, float, Current, float, Max, bool, bExhausted);

UCLASS()
class GDTSURVIVOR_API APlayerSpaceShipPawn : public APawn
{
	GENERATED_BODY()

public:
	APlayerSpaceShipPawn();

	// Functions in EventGraph
	
	UFUNCTION(BlueprintCallable, Server, reliable, Category = "Combat")
	void HandleProjectileHit(AActor* HitActor, AActor* ProjectileActor, UActorComponent* HitComponent);

	// Bound to BoxComponent's OnComponentHit in the constructor. Deals ram damage to both
	// ships when the player physically collides (blocks) with an actor tagged "enemy".
	UFUNCTION()
	void OnShipCollision(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// Damage applied to both ships on a ram collision.
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	float RamDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<UDamageType> RamDamageTypeClass;

	// Minimum time between ram-damage applications against the same actor, so sustained
	// contact (sliding along a hull) doesn't reapply damage every physics tick.
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	float RamDamageCooldown = 0.5f;

	UFUNCTION(BlueprintCallable, Category = "Utilities")
	AActor* FindClosestActor(float MaxDistanceForSearching, FName Tag="enemy");

    UFUNCTION(BlueprintCallable, Category = "Utilities")
	float GetRadarRotationAngle(FName Tag="mineral");

	// Rotates the HUD compass arrows towards the closest mineral asteroid and the dropzone.
	// An arrow without a target is hidden. Called every frame by WBP_HUD.
	UFUNCTION(BlueprintCallable, Category = "Utilities")
	void UpdateRadarArrows(UWidget* AsteroidArrow, UWidget* DropzoneArrow);

	// Actor tag of the mineral dropzone (MineralsDropzone Blueprint).
	UPROPERTY(EditDefaultsOnly, Category = "Utilities")
	FName DropzoneTag = TEXT("dropzone");

	// Direction the arrow texture points to when not rotated, in screen degrees
	// (0 = right, 90 = down, -90 = up). T_CompassArrow points up.
	UPROPERTY(EditDefaultsOnly, Category = "Utilities")
	float RadarArrowTextureDirection = -90.0f;

	// Radius (HUD units) of the compass ring the arrows move on, around their designer position.
	// T_CompassRing shown at 80x80 has its ring line at radius 36.
	UPROPERTY(EditDefaultsOnly, Category = "Utilities")
	float RadarRingRadius = 36.0f;

	// Tint of the compass arrows (applied if the arrow widget is an Image).
	UPROPERTY(EditDefaultsOnly, Category = "Utilities")
	FLinearColor AsteroidArrowColor = FLinearColor::Red;

	// Gap between the hull front and where weapons without a ship socket fire from (must clear the projectile's
	// own collision, or it overlaps the ship and hits it).
	UPROPERTY(EditDefaultsOnly, Category = "Weapons", meta = (ClampMin = "0"))
	float MuzzleDistanceFromHull = 40.f;

	UPROPERTY(EditDefaultsOnly, Category = "Utilities")
	FLinearColor DropzoneArrowColor = FLinearColor(0.1f, 0.4f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Utilities")
	FLinearColor WreckArrowColor = FLinearColor(1.f, 0.46f, 0.06f);

	// Points the HUD arrow at the nearest cargo wreck (no distance limit); hidden while there is none.
	UFUNCTION(BlueprintCallable, Category = "Utilities")
	void UpdateWreckArrow(UWidget* WreckArrow) const;

	// Server: the ship ignores damage for Seconds and blinks meanwhile (on every machine). Used after a respawn.
	void StartSpawnProtection(float Seconds);

	// Seconds between two visibility toggles while the ship is protected.
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.02", Units = "s"))
	float BlinkInterval = 0.1f;
	
	UFUNCTION(BlueprintCallable, Category = "Utilities")
	AActor* FindClosestTarget(const FName Tag ="enemy");

	UFUNCTION(BlueprintImplementableEvent , Category = "Combat")
	void SetClosestActorForHomingMissile(AActor* HomingMissileActor);

	// The mounted weapons were rebuilt from the loadout (on every machine), e.g. for the HUD's weapon row.
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnShipWeaponsChanged OnWeaponsChanged;

	// One mount per weapon in the loadout, in slot order.
	void GetWeaponMounts(TArray<UGDTWeaponMountComponent*>& OutMounts) const;

	// Just in front of the hull along the nose: where weapons without a ship socket fire from.
	FVector GetNoseLocation() const;

	// Boost energy changed (on every machine). Exhausted = empty, usable again once full.
	UPROPERTY(BlueprintAssignable, Category = "Movement|Boost")
	FOnBoostEnergyChanged OnBoostEnergyChanged;

	UFUNCTION(BlueprintPure, Category = "Movement|Boost")
	float GetBoostEnergy() const { return BoostEnergy; }

	UFUNCTION(BlueprintPure, Category = "Movement|Boost")
	float GetMaxBoostEnergy() const { return MaxBoostEnergy; }

	UFUNCTION(BlueprintPure, Category = "Movement|Boost")
	bool IsBoostExhausted() const { return bBoostExhausted; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputMappingContext* InputMappingContext;

	// Axis2D: the direction to fly in, relative to the screen (X = right, Y = up). WASD or the left stick.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* MoveAction;

	// Boolean, held: more thrust (Shift or B).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* BoostAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	class UStaticMeshComponent* SpaceshipMesh;

	// Health, shield, fire rate, damage bonus and pickup range incl. all upgrades.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UShipStatsComponent* ShipStats;
	
protected:
	virtual void BeginPlay() override;

	// Follows the player state's loadout (ship, weapons, equipment) and chosen level-ups.
	virtual void OnPlayerStateChanged(APlayerState* NewPlayerState, APlayerState* OldPlayerState) override;

	// Level-up modifiers of ShipStats and the weapon effects of every mount.
	UFUNCTION()
	void HandleUpgradesChanged();

	// Every machine: ship mesh and weapon mounts. Server: base values and equipment modifiers.
	UFUNCTION()
	void ApplyLoadout();

	// Server: copies the engine stats into the movement values.
	UFUNCTION()
	void HandleStatChanged(EShipStat Stat, float NewValue);

	void BeginThrusterFX();
	
	void TickThrusterFX(float DeltaTime);

	UNiagaraSystem* ThrusterFXNiagaraSystem;

	UNiagaraComponent* CreateThrusterFX(const FVector& Location, const FRotator& Rotation, const FVector& Scale) const;
	
	UNiagaraComponent* ThrusterFXNiagaraComponent;
	UNiagaraComponent* ThrusterFXNiagaraComponentLeft;
	UNiagaraComponent* ThrusterFXNiagaraComponentRight;
	UNiagaraComponent* ThrusterFXNiagaraComponentLeftFront;
	UNiagaraComponent* ThrusterFXNiagaraComponentRightFront;

	//UFUNCTION(Server, reliable)
	static void UpdateThrusterParameters(UNiagaraComponent* Component, float Strength);


	UPROPERTY( replicated )
	float CurrentThrusterVolume = 0.0f;
	UPROPERTY( replicated )
	float ThrusterFXStrengthCentral = 0.0f;
	UPROPERTY( replicated )
	float ThrusterFXStrengthLeft = 0.0f;
	UPROPERTY( replicated )
	float ThrusterFXStrengthRight = 0.0f;
	UPROPERTY( replicated )
	float ThrusterFXStrengthLeftFront = 0.0f;
	UPROPERTY( replicated )
	float ThrusterFXStrengthRightFront = 0.0f;
	UPROPERTY( replicated )
	FVector Force;
	
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_CurrentThrusterVolume() {}
	UFUNCTION()
	void OnRep_ThrusterFXStrengthCentral() {}
	UFUNCTION()
	void OnRep_ThrusterFXStrengthLeft() {}
	UFUNCTION()
	void OnRep_ThrusterFXStrengthRight() {}
	UFUNCTION()
	void OnRep_ThrusterFXStrengthLeftFront() {}
	UFUNCTION()
	void OnRep_ThrusterFXStrengthRightFront() {}
	UFUNCTION()
	void OnRep_Force() {}


	UFUNCTION(Server, Reliable, WithValidation)
	void ServerPlaySound(UAudioComponent* Sound, bool play);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlaySound(UAudioComponent* Sound, bool play);
	void PlaySoundOnNetwork(UAudioComponent* Sound, bool play);

	
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// Plays a weapon's fire sound on every machine (called by the weapon mounts on the server).
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayWeaponSound(USoundBase* Sound, FVector_NetQuantize Location);

private:
	void HandleMoveInput(const FInputActionValue& Value);
	void HandleBoostStarted();
	void HandleBoostCompleted();

	UFUNCTION(Server, Reliable)
	void ServerSetBoosting(bool bInBoosting);

	// The wanted flight direction in world space (XY, length 0..1), sent by the owning client.
	UFUNCTION(Server, Reliable)
	void ServerSetMoveDirection(FVector2D Direction);

	// Server: turns the ship towards MoveDirection and gives thrust along its nose.
	void TickMovement(float DeltaTime);

	// Server: every mounted weapon fires automatically.
	void TickAutoFire(float DeltaTime);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGDTWeaponMountComponent>> WeaponMounts;

	// Server: drains boost energy while boosting, refills it otherwise.
	void TickBoost(float DeltaTime);

	UFUNCTION()
	void OnRep_BoostEnergy();

	// The boost button is held (server).
	bool bBoostHeld = false;

	UPROPERTY(ReplicatedUsing = OnRep_BoostEnergy)
	float BoostEnergy = 0.f;

	// Set when the energy runs out; boosting is possible again once it is full.
	UPROPERTY(ReplicatedUsing = OnRep_BoostEnergy)
	bool bBoostExhausted = false;

	FVector2D MoveDirection = FVector2D::ZeroVector;

	// Replicated so every machine draws the bigger thruster flames.
	UPROPERTY(Replicated)
	bool bBoosting = false;


private:
	// Timestamp (GetWorld()->GetTimeSeconds()) of the last ram-damage application per other actor, for RamDamageCooldown.
	TMap<AActor*, float> LastRamDamageTimeByActor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	class USceneComponent* RootSceneComponent;


	UPROPERTY(VisibleAnywhere, Category = "Components")
	class UBoxComponent* BoxComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	class USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	class UCameraComponent* FollowCamera;

	// Movement: the ship only thrusts along its nose; it first turns towards the pressed direction.

	// Acceleration along the nose at full input (cm/s²). Top speed = ThrustSpeed / linear damping of the box.
	// Copied from ShipStats (Thrust: ship definition + engine); replicated for the thruster effects.
	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Movement")
	float ThrustSpeed = 1700.0f;

	// Fastest turn rate (degrees per second). Copied from ShipStats (MaxTurnSpeed).
	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Movement")
	float MaxTurnSpeed = 300.0f;

	// How fast the turn rate builds up and slows down (degrees per second²). Lower = heavier ship.
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "1"))
	float TurnAcceleration = 1200.0f;

	// Turn rate per degree of angle still to turn (1/s); slows the turn down before the target direction.
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0.1"))
	float TurnResponse = 6.0f;

	// Thrust is multiplied by this while boosting (top speed too).
	UPROPERTY(EditAnywhere, Category = "Movement|Boost", meta = (ClampMin = "1"))
	float BoostThrustMultiplier = 2.0f;

	// Thruster flames are scaled by this while boosting.
	UPROPERTY(EditAnywhere, Category = "Movement|Boost", meta = (ClampMin = "1"))
	float BoostFXScale = 2.5f;

	// Copied from ShipStats (MaxBoostEnergy).
	UPROPERTY(ReplicatedUsing = OnRep_BoostEnergy, VisibleInstanceOnly, Category = "Movement|Boost")
	float MaxBoostEnergy = 100.f;

	// Energy used per second of boosting.
	UPROPERTY(EditAnywhere, Category = "Movement|Boost", meta = (ClampMin = "0"))
	float BoostDrainPerSecond = 35.f;

	// Energy regained per second while not boosting.
	UPROPERTY(EditAnywhere, Category = "Movement|Boost", meta = (ClampMin = "0"))
	float BoostRechargePerSecond = 20.f;

	// Thrust starts when the nose is closer than this to the pressed direction (degrees) and is full when aligned.
	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "1", ClampMax = "180"))
	float ThrustAngle = 60.0f;
	
	// Sound-Parameters
	
	UPROPERTY(VisibleAnywhere, Category = "Components")
	UAudioComponent* ThrusterAudioComponent;
	bool ThrusterSoundPlaying = false;

	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	USoundBase* ThrusterSound;

	// utilities

	UPROPERTY(EditAnywhere, Category = "Utilities", meta = (AllowPrivateAccess = "true"))
	float MaxDistanceForSearchingActors = 1500;

	UPROPERTY(EditAnywhere, Category = "Utilities", meta = (AllowPrivateAccess = "true"))
	float MaxDistanceForSearchingActorsForRadar = 3000;

	// Arrow rotation (for SetRenderTransformAngle) from the ship to a world location (world space).
	float GetRadarAngleToLocation(const FVector& TargetLocation) const;

	// Direction from ship to target in screen degrees (0 = right, 90 = down), world-space based.
	float GetRadarWorldDirection(const FVector& TargetLocation) const;

	// Same, but measured on screen (ship and target projected); falls back to the world direction.
	float GetRadarScreenDirection(const FVector& TargetLocation) const;

	// Moves the arrow onto the compass ring towards ScreenDirection and points it outwards.
	void PlaceRadarArrow(UWidget* Arrow, float ScreenDirection) const;

	AActor* FindClosestMineralAsteroid() const;

	// The dropzone lives in the start tile and is destroyed while that tile is recycled,
	// so this may return null; then the compass points to the start tile center instead.
	AActor* FindDropzone();

	TWeakObjectPtr<AActor> CachedDropzone;

	// Avoids searching all actors every frame while no dropzone exists.
	double NextDropzoneSearchTime = 0.0;

private:
	UFUNCTION()
	void HandleInvulnerabilityChanged(bool bInvulnerable);

	void EndSpawnProtection();
	void ToggleBlink();

	FTimerHandle SpawnProtectionTimer;
	FTimerHandle BlinkTimer;
	bool bBlinkVisible = true;
};