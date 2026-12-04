

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileBase.generated.h"

UENUM(BlueprintType)
enum class EProjectileOrigin :uint8
{
	AI,
	PLAYER
};

UCLASS()
class GDTSURVIVOR_API AProjectileBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AProjectileBase();

	UPROPERTY(BlueprintReadWrite, Category="Stats")
	APlayerController *OriginPlayerController;
	
	UPROPERTY(BlueprintReadWrite, Category="Stats")
	EProjectileOrigin OriginType = EProjectileOrigin::AI;

	// Damage dealt on hit. Base value is set per Blueprint class default (e.g. BP_Projectile);
	// the spawning pawn may add a flat bonus on top after spawning (DamageBonus stat of UShipStatsComponent).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	float ProjectileDamage = 0.f;

	// Set by the weapon when the crit roll succeeded (ProjectileDamage already includes the crit).
	// A critical projectile is drawn CriticalScale times bigger. Only the server scales it: clients receive the
	// scale with the spawn, so SetCritical must be called right after SpawnActor (in the same frame).
	UPROPERTY(Replicated, BlueprintReadOnly, Category="Stats")
	bool bIsCritical = false;

	// Size of a critical projectile relative to a normal one.
	UPROPERTY(EditDefaultsOnly, Category="Stats", meta = (ClampMin = "1"))
	float CriticalScale = 1.6f;

	// Server: marks the projectile as critical (or not) and updates its look.
	void SetCritical(bool bInCritical);

	// True if this machine must scale a critical projectile now: only the authority, only once.
	static bool ShouldApplyCriticalScale(bool bHasAuthority, bool bCritical, bool bAlreadyApplied);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	void ApplyCriticalLook();

	bool bCriticalLookApplied = false;

protected:

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
