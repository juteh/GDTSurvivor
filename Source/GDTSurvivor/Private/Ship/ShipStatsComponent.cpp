#include "Ship/ShipStatsComponent.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

const FName UShipStatsComponent::LevelUpSource = TEXT("LevelUp");
const FName UShipStatsComponent::EquipmentSource = TEXT("Equipment");

void UShipStatsComponent::SetBaseValues(const FGDTShipBaseValues& Values)
{
	ShipBaseValues = Values;
	for (int32 Index = 0; Index < static_cast<int32>(EShipStat::Count); ++Index)
	{
		RecalculateStat(static_cast<EShipStat>(Index));
	}
	// A new ship starts full. Later calls (a loadout arriving late) keep the damage taken so far:
	// RecalculateStat already added a raised maximum and clamped a lowered one.
	if (!bBaseValuesApplied)
	{
		bBaseValuesApplied = true;
		SetHealth(MaxHealth);
		SetShield(MaxShield);
	}
}

UShipStatsComponent::UShipStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	StatValues.Init(0.f, static_cast<int32>(EShipStat::Count));
}

void UShipStatsComponent::OnRegister()
{
	Super::OnRegister();

	// Base values (with Blueprint overrides) as soon as the ship is spawned, so actors that read stats
	// before our BeginPlay (e.g. pickups spawned by a tile at level start) don't get 0. Health and
	// shield are filled in BeginPlay, when the maximum is raised from 0.
	for (int32 Index = 0; Index < static_cast<int32>(EShipStat::Count); ++Index)
	{
		const EShipStat Stat = static_cast<EShipStat>(Index);
		StatValues[Index] = FMath::Max(GetMinValue(Stat), GetBaseValue(Stat));
	}
}

void UShipStatsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UShipStatsComponent, Health);
	DOREPLIFETIME(UShipStatsComponent, MaxHealth);
	DOREPLIFETIME(UShipStatsComponent, Shield);
	DOREPLIFETIME(UShipStatsComponent, MaxShield);
	DOREPLIFETIME(UShipStatsComponent, bInvulnerable);
}

void UShipStatsComponent::BeginPlay()
{
	Super::BeginPlay();

	// Raising the maximum from 0 also fills health and shield (see RecalculateStat).
	for (int32 Index = 0; Index < static_cast<int32>(EShipStat::Count); ++Index)
	{
		RecalculateStat(static_cast<EShipStat>(Index));
	}
}

float UShipStatsComponent::GetStat(EShipStat Stat) const
{
	return StatValues[static_cast<int32>(Stat)];
}

void UShipStatsComponent::AddModifier(const FShipStatModifier& Modifier)
{
	Modifiers.Add(Modifier);
	RecalculateStat(Modifier.Stat);
}

int32 UShipStatsComponent::RemoveModifiersFromSource(FName Source)
{
	TSet<EShipStat> ChangedStats;
	const int32 Removed = Modifiers.RemoveAll([&](const FShipStatModifier& Modifier)
	{
		if (Modifier.Source != Source)
		{
			return false;
		}
		ChangedStats.Add(Modifier.Stat);
		return true;
	});

	RecalculateStats(ChangedStats);
	return Removed;
}

void UShipStatsComponent::SetModifiersForSource(FName Source, const TArray<FShipStatModifier>& NewModifiers)
{
	TSet<EShipStat> ChangedStats;
	Modifiers.RemoveAll([&](const FShipStatModifier& Modifier)
	{
		if (Modifier.Source != Source)
		{
			return false;
		}
		ChangedStats.Add(Modifier.Stat);
		return true;
	});

	for (FShipStatModifier Modifier : NewModifiers)
	{
		Modifier.Source = Source;
		ChangedStats.Add(Modifier.Stat);
		Modifiers.Add(Modifier);
	}

	RecalculateStats(ChangedStats);
}

bool UShipStatsComponent::ApplyIncomingDamage(float Damage)
{
	if (Damage <= 0.f || IsDead() || bInvulnerable)
	{
		return false;
	}

	const float Absorbed = FMath::Min(Shield, Damage);
	SetShield(Shield - Absorbed);

	const float Remaining = Damage - Absorbed;
	if (Remaining > 0.f)
	{
		SetHealth(Health - Remaining);
	}

	if (IsDead())
	{
		if (const UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ShieldRechargeTimer);
		}
		OnDeath.Broadcast(this);
		return true;
	}

	StartShieldRecharge();
	return false;
}

void UShipStatsComponent::Heal(float Amount)
{
	if (Amount > 0.f && !IsDead())
	{
		SetHealth(Health + Amount);
	}
}

float UShipStatsComponent::GetBaseValue(EShipStat Stat) const
{
	switch (Stat)
	{
	case EShipStat::MaxHealth:              return ShipBaseValues.MaxHealth;
	case EShipStat::MaxShield:              return ShipBaseValues.MaxShield;
	case EShipStat::CritChance:             return BaseCritChance;
	case EShipStat::CritDamageMultiplier:   return BaseCritDamageMultiplier;
	case EShipStat::Thrust:                 return ShipBaseValues.Thrust;
	case EShipStat::MaxTurnSpeed:           return ShipBaseValues.MaxTurnSpeed;
	case EShipStat::MaxBoostEnergy:         return ShipBaseValues.MaxBoostEnergy;
	case EShipStat::ShieldRegenDelay:       return BaseShieldRegenDelay;
	case EShipStat::ShieldRegenInterval:    return BaseShieldRegenInterval;
	case EShipStat::FireIntervalMultiplier: return 1.f;
	case EShipStat::DamageBonus:            return 0.f;
	case EShipStat::PickupRangeMultiplier:  return 1.f;
	default:                                return 0.f;
	}
}

float UShipStatsComponent::GetCurrentForNewMaximum(float Current, float OldMaximum, float NewMaximum)
{
	return FMath::Clamp(Current + FMath::Max(0.f, NewMaximum - OldMaximum), 0.f, NewMaximum);
}

float UShipStatsComponent::GetMinValue(EShipStat Stat)
{
	switch (Stat)
	{
	case EShipStat::MaxHealth:              return 1.f;
	case EShipStat::ShieldRegenInterval:    return 0.05f;
	case EShipStat::FireIntervalMultiplier: return 0.05f;
	case EShipStat::CritDamageMultiplier:   return 1.f;
	case EShipStat::Thrust:                 return 1.f;
	case EShipStat::MaxTurnSpeed:           return 1.f;
	case EShipStat::MaxBoostEnergy:         return 1.f;
	default:                                return 0.f;
	}
}

void UShipStatsComponent::RecalculateStat(EShipStat Stat)
{
	float Additive = 0.f;
	float Multiplier = 1.f;
	for (const FShipStatModifier& Modifier : Modifiers)
	{
		if (Modifier.Stat == Stat)
		{
			Additive += Modifier.Additive;
			Multiplier *= Modifier.Multiplier;
		}
	}

	const float NewValue = FMath::Max(GetMinValue(Stat), (GetBaseValue(Stat) + Additive) * Multiplier);
	StatValues[static_cast<int32>(Stat)] = NewValue;

	// A higher maximum also fills the resource by the same amount (like picking up a bigger tank).
	if (Stat == EShipStat::MaxHealth)
	{
		Health = GetCurrentForNewMaximum(Health, MaxHealth, NewValue);
		MaxHealth = NewValue;
		OnHealthChanged.Broadcast(Health, MaxHealth);
	}
	else if (Stat == EShipStat::MaxShield)
	{
		Shield = GetCurrentForNewMaximum(Shield, MaxShield, NewValue);
		MaxShield = NewValue;
		OnShieldChanged.Broadcast(Shield, MaxShield);
	}

	OnStatChanged.Broadcast(Stat, NewValue);
}

void UShipStatsComponent::RecalculateStats(const TSet<EShipStat>& Stats)
{
	for (const EShipStat Stat : Stats)
	{
		RecalculateStat(Stat);
	}
}

void UShipStatsComponent::SetHealth(float NewHealth)
{
	const float Clamped = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	if (Clamped != Health)
	{
		Health = Clamped;
		OnHealthChanged.Broadcast(Health, MaxHealth);
	}
}

void UShipStatsComponent::SetShield(float NewShield)
{
	const float Clamped = FMath::Clamp(NewShield, 0.f, MaxShield);
	if (Clamped != Shield)
	{
		Shield = Clamped;
		OnShieldChanged.Broadcast(Shield, MaxShield);
	}
}

void UShipStatsComponent::StartShieldRecharge()
{
	if (Shield >= MaxShield || !GetWorld())
	{
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(ShieldRechargeTimer, this, &UShipStatsComponent::RechargeShieldTick,
		GetStat(EShipStat::ShieldRegenInterval), true, GetStat(EShipStat::ShieldRegenDelay));
}

void UShipStatsComponent::RechargeShieldTick()
{
	if (IsDead() || Shield >= MaxShield)
	{
		GetWorld()->GetTimerManager().ClearTimer(ShieldRechargeTimer);
		return;
	}
	SetShield(Shield + 1.f);
}

void UShipStatsComponent::OnRep_Health()
{
	OnHealthChanged.Broadcast(Health, MaxHealth);
}

void UShipStatsComponent::OnRep_Shield()
{
	OnShieldChanged.Broadcast(Shield, MaxShield);
}

void UShipStatsComponent::SetInvulnerable(bool bInInvulnerable)
{
	if (bInvulnerable != bInInvulnerable)
	{
		bInvulnerable = bInInvulnerable;
		OnInvulnerabilityChanged.Broadcast(bInvulnerable);
	}
}

void UShipStatsComponent::OnRep_Invulnerable()
{
	OnInvulnerabilityChanged.Broadcast(bInvulnerable);
}
