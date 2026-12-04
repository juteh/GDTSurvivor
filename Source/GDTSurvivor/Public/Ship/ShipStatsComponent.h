#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Equipment/GDTEquipmentTypes.h"
#include "ShipStatsComponent.generated.h"

// Values of the player ship that upgrades (and later buffs) can change.
UENUM(BlueprintType)
enum class EShipStat : uint8
{
	MaxHealth,
	MaxShield,
	// Seconds after the last hit before the shield starts to recharge.
	ShieldRegenDelay,
	// Seconds per recharged shield point.
	ShieldRegenInterval,
	// Multiplier on every weapon's fire interval (lower = faster).
	FireIntervalMultiplier,
	// Flat damage added to every player projectile.
	DamageBonus,
	// Multiplier on the pickup radius of XP shards and minerals.
	PickupRangeMultiplier,
	// Chance (0..1) that a projectile deals critical damage.
	CritChance,
	// Damage multiplier of a critical hit.
	CritDamageMultiplier,
	// Acceleration along the nose at full input (cm/s²); base from the ship definition.
	Thrust,
	// Fastest turn rate (degrees per second); base from the ship definition.
	MaxTurnSpeed,
	// Base from the ship definition.
	MaxBoostEnergy,

	Count UMETA(Hidden)
};

// One change to a stat. Final value = (base + sum of Additive) * product of Multiplier.
USTRUCT(BlueprintType)
struct GDTSURVIVOR_API FShipStatModifier
{
	GENERATED_BODY()

	// Where the modifier comes from (e.g. "LevelUp", "Permanent"), so it can be removed by source.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FName Source;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	EShipStat Stat = EShipStat::MaxHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Additive = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Multiplier = 1.f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShipResourceChanged, float, Current, float, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShipStatChanged, EShipStat, Stat, float, NewValue);
class UShipStatsComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipDeath, UShipStatsComponent*, Stats);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipInvulnerabilityChanged, bool, bInvulnerable);

/**
 * Single owner of the player ship's combat values: health, shield (incl. recharge), fire rate,
 * damage bonus, crit, pickup range and the engine values. Every stat is a base value plus modifiers
 * from different sources (equipment, level-ups, later buffs). Listeners (HUD, pawn) react to events;
 * nobody else stores a copy of these values. See Docs/Architecture.md.
 *
 * The owning pawn sets the ship's base values and the equipment modifiers when its loadout is applied,
 * and pushes the level-up modifiers whenever the player state's chosen upgrades change.
 */
UCLASS(ClassGroup = (GDTSurvivor), meta = (BlueprintSpawnableComponent))
class GDTSURVIVOR_API UShipStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShipStatsComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static const FName LevelUpSource;
	static const FName EquipmentSource;

	// Server: base values of the ship (from its definition). Recalculates every stat; the first call fills health and shield.
	void SetBaseValues(const FGDTShipBaseValues& Values);

	// Stats

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetStat(EShipStat Stat) const;

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void AddModifier(const FShipStatModifier& Modifier);

	// Returns the number of removed modifiers.
	UFUNCTION(BlueprintCallable, Category = "Stats")
	int32 RemoveModifiersFromSource(FName Source);

	// Replaces all modifiers of Source with NewModifiers. Every affected stat is recalculated once,
	// so a raised maximum only fills health/shield by the net difference.
	void SetModifiersForSource(FName Source, const TArray<FShipStatModifier>& NewModifiers);

	// Health and shield

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetShield() const { return Shield; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetMaxShield() const { return MaxShield; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	bool IsDead() const { return Health <= 0.f; }

	// Server: while invulnerable (spawn protection) incoming damage is ignored.
	void SetInvulnerable(bool bInInvulnerable);

	UFUNCTION(BlueprintPure, Category = "Stats")
	bool IsInvulnerable() const { return bInvulnerable; }

	// The shield absorbs damage first, the rest goes to health. Restarts the shield recharge.
	// Returns true if this hit killed the ship. Ignored while invulnerable.
	UFUNCTION(BlueprintCallable, Category = "Stats")
	bool ApplyIncomingDamage(float Damage);

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void Heal(float Amount);

	// Current / maximum, 0..1. Stored in the run state when a level is completed.
	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetHealthFraction() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Stats")
	float GetShieldFraction() const { return MaxShield > 0.f ? Shield / MaxShield : 0.f; }

	// Events

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnShipResourceChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnShipResourceChanged OnShieldChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnShipStatChanged OnStatChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnShipDeath OnDeath;

	// Spawn protection started or ended (on every machine).
	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnShipInvulnerabilityChanged OnInvulnerabilityChanged;

protected:
	virtual void OnRegister() override;
	virtual void BeginPlay() override;

	// Base values, before any modifier.

	UPROPERTY(EditDefaultsOnly, Category = "Stats|Base", meta = (ClampMin = "0"))
	float BaseShieldRegenDelay = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Stats|Base", meta = (ClampMin = "0.01"))
	float BaseShieldRegenInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Stats|Base", meta = (ClampMin = "0", ClampMax = "1"))
	float BaseCritChance = 0.05f;

	UPROPERTY(EditDefaultsOnly, Category = "Stats|Base", meta = (ClampMin = "1"))
	float BaseCritDamageMultiplier = 1.5f;

	// Health, shield and engine values until SetBaseValues is called with the ship definition's values.
	UPROPERTY(EditDefaultsOnly, Category = "Stats|Base")
	FGDTShipBaseValues ShipBaseValues;

public:
	// Current value of a resource (health, shield, boost) after its maximum changed: a higher maximum fills it by
	// the increase (like a bigger tank), a lower one only clamps it.
	static float GetCurrentForNewMaximum(float Current, float OldMaximum, float NewMaximum);

private:
	float GetBaseValue(EShipStat Stat) const;

	// Lower bound of a stat, so stacked multipliers can't reach zero.
	static float GetMinValue(EShipStat Stat);

	void RecalculateStat(EShipStat Stat);

	void RecalculateStats(const TSet<EShipStat>& Stats);

	void SetHealth(float NewHealth);
	void SetShield(float NewShield);

	void StartShieldRecharge();
	void RechargeShieldTick();

	UFUNCTION()
	void OnRep_Health();

	UFUNCTION()
	void OnRep_Shield();

	UFUNCTION()
	void OnRep_Invulnerable();

	TArray<FShipStatModifier> Modifiers;

	// Current value per EShipStat, recalculated whenever a modifier changes.
	TArray<float> StatValues;

	UPROPERTY(ReplicatedUsing = OnRep_Health)
	float Health = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Health)
	float MaxHealth = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Shield)
	float Shield = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Shield)
	float MaxShield = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Invulnerable)
	bool bInvulnerable = false;

	// Server: SetBaseValues was called once (only the first call fills health and shield).
	bool bBaseValuesApplied = false;

	FTimerHandle ShieldRechargeTimer;
};
