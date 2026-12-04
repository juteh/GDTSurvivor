#include "World/GDTCargoWreck.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Game/ShipPlayerState.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "Ship/ShipStatsComponent.h"

const FName AGDTCargoWreck::WreckTag = TEXT("wreck");

AGDTCargoWreck::AGDTCargoWreck()
{
	bReplicates = true;
	SetReplicatingMovement(false);
	// The HUD arrow points at the nearest wreck however far away, so every client must know every wreck.
	bAlwaysRelevant = true;
	Tags.Add(WreckTag);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(150.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	// The player ship's box uses the PhysicsBody object type.
	Collision->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
}

void AGDTCargoWreck::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGDTCargoWreck, Cargo);
}

void AGDTCargoWreck::SetCargo(const TArray<FMineralCount>& InCargo)
{
	Cargo = InCargo;
}

void AGDTCargoWreck::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (HasAuthority() && !TryCollect(OtherActor) && Cast<APlayerSpaceShipPawn>(OtherActor))
	{
		// A ship that cannot take it yet (just respawned inside the wreck, not possessed yet): check again
		// while it stays inside, there will be no second begin-overlap.
		GetWorldTimerManager().SetTimer(RetryTimer, this, &AGDTCargoWreck::RetryOverlappingShips, 0.25f, true);
	}
}

bool AGDTCargoWreck::TryCollect(AActor* OtherActor)
{
	if (bCollected || !Cast<APlayerSpaceShipPawn>(OtherActor))
	{
		return false;
	}
	// The wreck spawns inside the ship that just died; that ship must not take the cargo back.
	const UShipStatsComponent* Stats = OtherActor->FindComponentByClass<UShipStatsComponent>();
	AShipPlayerState* PlayerState = AShipPlayerState::GetShipPlayerState(OtherActor);
	if (!Stats || Stats->IsDead() || !PlayerState)
	{
		return false;
	}
	bCollected = true;
	GetWorldTimerManager().ClearTimer(RetryTimer);
	PlayerState->AddCarriedMinerals(Cargo);
	Destroy();
	return true;
}

void AGDTCargoWreck::RetryOverlappingShips()
{
	TArray<AActor*> Overlapping;
	GetOverlappingActors(Overlapping, APlayerSpaceShipPawn::StaticClass());
	if (Overlapping.IsEmpty())
	{
		GetWorldTimerManager().ClearTimer(RetryTimer);
		return;
	}
	for (AActor* Ship : Overlapping)
	{
		if (TryCollect(Ship))
		{
			return;
		}
	}
}
