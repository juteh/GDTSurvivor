


#include "Combat/ProjectileBase.h"

#include "Components/PrimitiveComponent.h"
#include "Net/UnrealNetwork.h"

void AProjectileBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AProjectileBase, bIsCritical);
}

// Sets default values
AProjectileBase::AProjectileBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AProjectileBase::BeginPlay()
{
	Super::BeginPlay();
	// Weapons sit inside the ship's collision box: never hit the actor that fired the projectile.
	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(GetRootComponent()); Root && GetOwner())
	{
		Root->IgnoreActorWhenMoving(GetOwner(), true);
	}
	
}

// Called every frame
void AProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}


void AProjectileBase::SetCritical(bool bInCritical)
{
	bIsCritical = bInCritical;
	ApplyCriticalLook();
}

bool AProjectileBase::ShouldApplyCriticalScale(bool bHasAuthority, bool bCritical, bool bAlreadyApplied)
{
	return bHasAuthority && bCritical && !bAlreadyApplied;
}

void AProjectileBase::ApplyCriticalLook()
{
	if (ShouldApplyCriticalScale(HasAuthority(), bIsCritical, bCriticalLookApplied))
	{
		bCriticalLookApplied = true;
		SetActorScale3D(GetActorScale3D() * CriticalScale);
	}
}
