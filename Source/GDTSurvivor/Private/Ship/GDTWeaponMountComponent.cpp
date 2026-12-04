#include "Ship/GDTWeaponMountComponent.h"

#include "Combat/GDTDamageRoll.h"
#include "Combat/ProjectileBase.h"
#include "Engine/World.h"
#include "Equipment/GDTWeaponDefinition.h"
#include "GameFramework/PlayerController.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "Ship/ShipStatsComponent.h"

const FName UGDTWeaponMountComponent::MuzzleSocket = TEXT("Muzzle");

UGDTWeaponMountComponent::UGDTWeaponMountComponent()
{
	// Only visual: the ship's box is the collision.
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
}

void UGDTWeaponMountComponent::Setup(const UGDTWeaponDefinition* InWeapon)
{
	Weapon = InWeapon;
	SetStaticMesh(Weapon ? Weapon->MountMesh.Get() : nullptr);
	Cooldown = 0.f;
}

void UGDTWeaponMountComponent::SetWeaponEffects(const TArray<FGDTWeaponEffect>& Effects)
{
	WeaponEffects = Effects;
}

FGDTWeaponValues UGDTWeaponMountComponent::GetValues() const
{
	return Weapon ? Weapon->GetValues(WeaponEffects) : FGDTWeaponValues();
}

void UGDTWeaponMountComponent::TickFire(float DeltaTime, const UShipStatsComponent& Stats)
{
	if (!Weapon || !Weapon->ProjectileClass)
	{
		return;
	}
	Cooldown -= DeltaTime;
	if (Cooldown > 0.f)
	{
		return;
	}
	// Read on every shot, so fire-rate level-ups apply right away.
	const FGDTWeaponValues Values = GetValues();
	Cooldown = Values.FireInterval * Stats.GetStat(EShipStat::FireIntervalMultiplier);
	Fire(Stats, Values);
}

void UGDTWeaponMountComponent::Fire(const UShipStatsComponent& Stats, const FGDTWeaponValues& Values)
{
	APlayerSpaceShipPawn* Ship = Cast<APlayerSpaceShipPawn>(GetOwner());
	if (!Ship)
	{
		return;
	}

	const FVector MuzzleLocation = GetShotOrigin();
	// Yaw around the ship's up axis, relative to the ship's nose (the mount may be tilted).
	const FRotator ShipRotation = Ship->GetActorRotation();

	TArray<float> Yaws;
	UGDTWeaponDefinition::GetShotYaws(Weapon->Direction, Values.ProjectileCount, Values.SpreadAngle, Yaws);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = Ship;
	SpawnParameters.Instigator = Ship;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const float BaseDamage = Values.Damage + Stats.GetStat(EShipStat::DamageBonus);
	for (const float Yaw : Yaws)
	{
		const FRotator Rotation = ShipRotation + FRotator(0.f, Yaw, 0.f);
		AProjectileBase* Projectile = GetWorld()->SpawnActor<AProjectileBase>(Weapon->ProjectileClass, MuzzleLocation, Rotation, SpawnParameters);
		if (!Projectile)
		{
			continue;
		}
		const FGDTDamageRoll Roll = GDTRollDamage(BaseDamage, Stats.GetStat(EShipStat::CritChance), Stats.GetStat(EShipStat::CritDamageMultiplier), FMath::FRand());
		Projectile->ProjectileDamage = Roll.Damage;
		Projectile->SetCritical(Roll.bCritical);
		Projectile->OriginType = EProjectileOrigin::PLAYER;
		Projectile->OriginPlayerController = Ship->GetController<APlayerController>();
		if (Weapon->bHoming)
		{
			Ship->SetClosestActorForHomingMissile(Projectile);
		}
	}

	if (Weapon->FireSound)
	{
		Ship->MulticastPlayWeaponSound(Weapon->FireSound, MuzzleLocation);
	}
}

FVector UGDTWeaponMountComponent::GetShotOrigin() const
{
	const USceneComponent* Parent = GetAttachParent();
	const bool bOnShipSocket = Parent && !GetAttachSocketName().IsNone() && Parent->DoesSocketExist(GetAttachSocketName());
	if (!bOnShipSocket)
	{
		if (const APlayerSpaceShipPawn* Ship = Cast<APlayerSpaceShipPawn>(GetOwner()))
		{
			return Ship->GetNoseLocation();
		}
	}
	return DoesSocketExist(MuzzleSocket) ? GetSocketLocation(MuzzleSocket) : GetComponentLocation();
}
