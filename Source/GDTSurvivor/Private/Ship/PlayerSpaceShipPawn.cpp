	// Fill out your copyright notice in the Description page of Project Settings.


#include "Ship/PlayerSpaceShipPawn.h"

#include "Engine/OverlapResult.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Niagara/Public/NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Net/UnrealNetwork.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Combat/ProjectileBase.h"
#include "Components/Image.h"
#include "GameFramework/PlayerController.h"
#include "Components/Widget.h"
#include "EngineUtils.h"
#include "World/MineralAsteroid.h"
#include "Game/ShipPlayerState.h"
#include "Ship/ShipStatsComponent.h"
#include "Upgrades/UpgradeDefinition.h"
#include "Equipment/GDTEquipmentCatalog.h"
#include "Equipment/GDTItemDefinition.h"
#include "Equipment/GDTShipDefinition.h"
#include "Equipment/GDTWeaponDefinition.h"
#include "Ship/GDTWeaponMountComponent.h"
#include "World/GDTCargoWreck.h"
#include "TimerManager.h"

// Sets default values
APlayerSpaceShipPawn::APlayerSpaceShipPawn()
{
	this->bReplicates=true;
	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// set BoxCollider for RootComponent of blueprint
	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollisionComponent"));
	RootComponent = BoxComponent;
	// deal ram damage on physical collision with an enemy ship (in addition to whatever the Blueprint's own OnComponentHit binding does)
	BoxComponent->OnComponentHit.AddDynamic(this, &APlayerSpaceShipPawn::OnShipCollision);

	// Add and attach Mesh of SpaceShip to CapsuleCollision 
	SpaceshipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpaceshipMesh"));
	SpaceshipMesh->SetupAttachment(BoxComponent);
	
	// create camera attached to SpringArm
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(BoxComponent);
	CameraBoom->TargetArmLength = 1500.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom);
	
	// create background-music and activate
	ThrusterAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComponent"));
	ThrusterAudioComponent->SetupAttachment(RootComponent);
	ThrusterAudioComponent->bAutoActivate = true;
	ThrusterAudioComponent->SetIsReplicated(true);

	ShipStats = CreateDefaultSubobject<UShipStatsComponent>(TEXT("ShipStats"));
}

UNiagaraComponent* APlayerSpaceShipPawn::CreateThrusterFX(const FVector& Location, const FRotator& Rotation, const FVector& Scale) const
{
	UNiagaraComponent* NiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
		ThrusterFXNiagaraSystem, 
		RootComponent, 
		NAME_None,
		Location, 
		Rotation,
		Scale, 
		EAttachLocation::Type::KeepRelativeOffset,
		true, 
		ENCPoolMethod::None
	);

	// Null without rendering (dedicated server, -nullrhi automation).
	if (NiagaraComponent)
	{
		NiagaraComponent->InitializeSystem();
		NiagaraComponent->Activate(true);
	}
	
	return NiagaraComponent;
}

void APlayerSpaceShipPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APlayerSpaceShipPawn, ThrusterFXStrengthCentral);
	DOREPLIFETIME(APlayerSpaceShipPawn, ThrusterFXStrengthLeft);
	DOREPLIFETIME(APlayerSpaceShipPawn, ThrusterFXStrengthRight);
	DOREPLIFETIME(APlayerSpaceShipPawn, ThrusterFXStrengthLeftFront);
	DOREPLIFETIME(APlayerSpaceShipPawn, ThrusterFXStrengthRightFront);
	DOREPLIFETIME(APlayerSpaceShipPawn, Force);
	DOREPLIFETIME(APlayerSpaceShipPawn, bBoosting);
	DOREPLIFETIME(APlayerSpaceShipPawn, BoostEnergy);
	DOREPLIFETIME(APlayerSpaceShipPawn, bBoostExhausted);
	DOREPLIFETIME(APlayerSpaceShipPawn, MaxBoostEnergy);
	DOREPLIFETIME(APlayerSpaceShipPawn, ThrustSpeed);
	DOREPLIFETIME(APlayerSpaceShipPawn, MaxTurnSpeed);
}


void APlayerSpaceShipPawn::UpdateThrusterParameters(UNiagaraComponent* ThrusterComponent, float ThrusterStrength)
{
	if (!ThrusterComponent)
	{
		return;
	}
	constexpr float HeatHazeScaleFactor = 10.f;
    
	ThrusterComponent->SetFloatParameter(FName("Emissive_Boost"), ThrusterStrength);
	ThrusterComponent->SetFloatParameter(FName("Smoke_Size"), ThrusterStrength);
	ThrusterComponent->SetFloatParameter(FName("HeatHaze_Size"), ThrusterStrength * HeatHazeScaleFactor);
}

void APlayerSpaceShipPawn::BeginThrusterFX()
{
	const FString NiagaraPath = "/Game/GDTSurvivor/Effects/RocketThrusterExhaustFX/FX/NS_RocketExhaust_Blue.NS_RocketExhaust_Blue";
	ThrusterFXNiagaraSystem = Cast<UNiagaraSystem>(
		StaticLoadObject(UNiagaraSystem::StaticClass(), nullptr, *NiagaraPath)
	);
	
	ThrusterFXNiagaraComponent = CreateThrusterFX(FVector(-50,0,0),
		FRotator(0,180,0), FVector(0.5, 0.5, 0.5)
	);
	ThrusterFXNiagaraComponentLeft = CreateThrusterFX(FVector(-50,-40,0),
		FRotator(0,170,0),FVector(0.3, 0.3, 0.3)
	);
	ThrusterFXNiagaraComponentRight = CreateThrusterFX(FVector(-50,40,0),
		FRotator(0,190,0),FVector(0.3, 0.3, 0.3)
	);
	ThrusterFXNiagaraComponentLeftFront = CreateThrusterFX(FVector(0,-40,0),
		FRotator(0,-10,0),FVector(0.3, 0.3, 0.3)
	);
	ThrusterFXNiagaraComponentRightFront = CreateThrusterFX(FVector(0,40,0),
		FRotator(0,10,0),FVector(0.3, 0.3, 0.3)
	);
}

void APlayerSpaceShipPawn::OnPlayerStateChanged(APlayerState* NewPlayerState, APlayerState* OldPlayerState)
{
	Super::OnPlayerStateChanged(NewPlayerState, OldPlayerState);

	if (AShipPlayerState* OldShipPlayerState = Cast<AShipPlayerState>(OldPlayerState))
	{
		OldShipPlayerState->OnUpgradesChanged.RemoveDynamic(this, &APlayerSpaceShipPawn::HandleUpgradesChanged);
		OldShipPlayerState->OnLoadoutChanged.RemoveDynamic(this, &APlayerSpaceShipPawn::ApplyLoadout);
	}
	if (AShipPlayerState* NewShipPlayerState = Cast<AShipPlayerState>(NewPlayerState))
	{
		NewShipPlayerState->OnUpgradesChanged.AddUniqueDynamic(this, &APlayerSpaceShipPawn::HandleUpgradesChanged);
		NewShipPlayerState->OnLoadoutChanged.AddUniqueDynamic(this, &APlayerSpaceShipPawn::ApplyLoadout);
	}
	ApplyLoadout();
}

void APlayerSpaceShipPawn::HandleUpgradesChanged()
{
	TArray<FShipStatModifier> LevelUpModifiers;
	// Weapon effects per item family, one entry per stack.
	TMap<FName, TArray<FGDTWeaponEffect>> WeaponEffectsByFamily;
	if (const AShipPlayerState* ShipPlayerState = GetPlayerState<AShipPlayerState>())
	{
		for (const FUpgradeStack& Stack : ShipPlayerState->GetUpgradeStacks())
		{
			if (!Stack.Upgrade)
			{
				continue;
			}
			Stack.Upgrade->AppendModifiers(Stack.Stacks, UShipStatsComponent::LevelUpSource, LevelUpModifiers);
			if (!Stack.Upgrade->RequiredItemFamily.IsNone())
			{
				TArray<FGDTWeaponEffect>& FamilyEffects = WeaponEffectsByFamily.FindOrAdd(Stack.Upgrade->RequiredItemFamily);
				for (int32 Index = 0; Index < Stack.Stacks; ++Index)
				{
					FamilyEffects.Append(Stack.Upgrade->WeaponEffects);
				}
			}
		}
	}
	if (HasAuthority())
	{
		ShipStats->SetModifiersForSource(UShipStatsComponent::LevelUpSource, LevelUpModifiers);
	}
	for (UGDTWeaponMountComponent* Mount : WeaponMounts)
	{
		if (Mount && Mount->GetWeapon())
		{
			const TArray<FGDTWeaponEffect>* FamilyEffects = WeaponEffectsByFamily.Find(Mount->GetWeapon()->ItemFamily);
			Mount->SetWeaponEffects(FamilyEffects ? *FamilyEffects : TArray<FGDTWeaponEffect>());
		}
	}
}

void APlayerSpaceShipPawn::ApplyLoadout()
{
	const AShipPlayerState* ShipPlayerState = GetPlayerState<AShipPlayerState>();
	const UGDTShipDefinition* ShipDefinition = ShipPlayerState ? ShipPlayerState->GetShipDefinition() : nullptr;
	if (!ShipDefinition)
	{
		return;
	}

	// Scale relative to the Blueprint's mesh, so a loadout applied twice does not grow the ship.
	const APlayerSpaceShipPawn* Defaults = GetClass()->GetDefaultObject<APlayerSpaceShipPawn>();
	ShipDefinition->ApplyLook(*SpaceshipMesh, Defaults->SpaceshipMesh->GetRelativeScale3D());

	// Weapon mounts: rebuilt on every machine, so every player sees them.
	for (UGDTWeaponMountComponent* Mount : WeaponMounts)
	{
		if (Mount)
		{
			Mount->DestroyComponent();
		}
	}
	WeaponMounts.Reset();

	const UGDTEquipmentCatalog* Catalog = UGDTEquipmentCatalog::Get();
	const FGDTShipLoadout& Loadout = ShipPlayerState->GetLoadout();
	for (int32 SlotIndex = 0; Catalog && SlotIndex < Loadout.SlotItems.Num() && SlotIndex < ShipDefinition->Slots.Num(); ++SlotIndex)
	{
		const UGDTWeaponDefinition* Weapon = Cast<UGDTWeaponDefinition>(Catalog->FindItem(Loadout.SlotItems[SlotIndex]));
		if (!Weapon)
		{
			continue;
		}
		UGDTWeaponMountComponent* Mount = NewObject<UGDTWeaponMountComponent>(this);
		Mount->SetupAttachment(SpaceshipMesh, ShipDefinition->Slots[SlotIndex].SocketName);
		Mount->RegisterComponent();
		Mount->Setup(Weapon);
		WeaponMounts.Add(Mount);
	}

	if (HasAuthority())
	{
		ShipStats->SetBaseValues(ShipDefinition->BaseValues);

		TArray<const UGDTItemDefinition*> Items;
		ShipPlayerState->GetMountedItems(Items);
		TArray<FShipStatModifier> EquipmentModifiers;
		for (const UGDTItemDefinition* Item : Items)
		{
			for (const FUpgradeEffect& Effect : Item->Effects)
			{
				FShipStatModifier& Modifier = EquipmentModifiers.AddDefaulted_GetRef();
				Modifier.Source = UShipStatsComponent::EquipmentSource;
				Modifier.Stat = Effect.Stat;
				Modifier.Additive = Effect.Additive;
				Modifier.Multiplier = Effect.Multiplier;
			}
		}
		ShipStats->SetModifiersForSource(UShipStatsComponent::EquipmentSource, EquipmentModifiers);
	}

	// Level-ups again, so the new mounts get their weapon effects.
	HandleUpgradesChanged();
	OnWeaponsChanged.Broadcast();
}

void APlayerSpaceShipPawn::HandleStatChanged(EShipStat Stat, float NewValue)
{
	switch (Stat)
	{
	case EShipStat::Thrust:
		ThrustSpeed = NewValue;
		break;
	case EShipStat::MaxTurnSpeed:
		MaxTurnSpeed = NewValue;
		break;
	case EShipStat::MaxBoostEnergy:
		BoostEnergy = UShipStatsComponent::GetCurrentForNewMaximum(BoostEnergy, MaxBoostEnergy, NewValue);
		MaxBoostEnergy = NewValue;
		OnBoostEnergyChanged.Broadcast(BoostEnergy, MaxBoostEnergy, bBoostExhausted);
		break;
	default:
		break;
	}
}

void APlayerSpaceShipPawn::GetWeaponMounts(TArray<UGDTWeaponMountComponent*>& OutMounts) const
{
	OutMounts.Reset();
	for (UGDTWeaponMountComponent* Mount : WeaponMounts)
	{
		if (Mount)
		{
			OutMounts.Add(Mount);
		}
	}
}

void APlayerSpaceShipPawn::BeginPlay()
{
	Super::BeginPlay();
	
	BeginThrusterFX();

	ShipStats->OnInvulnerabilityChanged.AddUniqueDynamic(this, &APlayerSpaceShipPawn::HandleInvulnerabilityChanged);

	if (HasAuthority())
	{
		ShipStats->OnStatChanged.AddUniqueDynamic(this, &APlayerSpaceShipPawn::HandleStatChanged);
		ThrustSpeed = ShipStats->GetStat(EShipStat::Thrust);
		MaxTurnSpeed = ShipStats->GetStat(EShipStat::MaxTurnSpeed);
		MaxBoostEnergy = ShipStats->GetStat(EShipStat::MaxBoostEnergy);
		BoostEnergy = MaxBoostEnergy;
		OnBoostEnergyChanged.Broadcast(BoostEnergy, MaxBoostEnergy, bBoostExhausted);
	}


	// Set up thruster-sound component, but do not play it yet
	if (ThrusterSound)
	{
		ThrusterAudioComponent = UGameplayStatics::SpawnSoundAttached(
			ThrusterSound,
			RootComponent,
			NAME_None,
			FVector::ZeroVector,
			EAttachLocation::KeepRelativeOffset,
			true,
			1.5
		);
		// Null without an audio device (-nosound, dedicated server).
		if (ThrusterAudioComponent)
		{
			ThrusterAudioComponent->SetIsReplicated(true);
		}
	}
}

// Function to play sound
void APlayerSpaceShipPawn::PlaySoundOnNetwork(UAudioComponent* Sound, bool play)
{
	if (HasAuthority()) // Check if this is the server
	{
		// Call the multicast function to play the sound on all clients
		MulticastPlaySound(Sound, play);
	}
	else
	{
		// If not the server, request the server to play the sound
		ServerPlaySound(Sound, play);
	}
}

// Server function to handle sound playback
void APlayerSpaceShipPawn::ServerPlaySound_Implementation(UAudioComponent* Sound, bool play)
{
	MulticastPlaySound(Sound, play);
}

bool APlayerSpaceShipPawn::ServerPlaySound_Validate(UAudioComponent* Sound, bool play)
{
	return true; // Add validation logic if needed
}

// Multicast function to play sound on all clients
void APlayerSpaceShipPawn::MulticastPlaySound_Implementation(UAudioComponent* Sound, bool play)
{
	if (Sound)
	{
		if (play)
			Sound->Play();
		else
			Sound->Stop();
	}
}

void APlayerSpaceShipPawn::TickThrusterFX(const float DeltaTime)
{
	// constexpr set value while compiling not to run time. Just for the efficiency
	// 0..1 for normal thrust, up to BoostFXScale while boosting.
	const float BoostScale = bBoosting ? BoostFXScale : 1.f;
	const float ThrustMultiplier = bBoosting ? BoostThrustMultiplier : 1.f;
	const float ThrusterFXStrength = FMath::Clamp(Force.Length() / (ThrustSpeed * ThrustMultiplier), 0.f, 1.f) * BoostScale;

	const float ThrusterFXRotationStrength = FMath::Clamp(FMath::Abs(BoxComponent->GetPhysicsAngularVelocityInDegrees().Z) / MaxTurnSpeed, 0.f, 1.f);

	ThrusterFXStrengthCentral = 0.f;
	ThrusterFXStrengthLeft = 0.f;
	ThrusterFXStrengthRight = 0.f;
	ThrusterFXStrengthLeftFront = 0.f;
	ThrusterFXStrengthRightFront = 0.f;
	
	if(GetActorForwardVector().Dot(this->Force) > 0.f)		//We are moving forward
	{
		ThrusterFXStrengthCentral = ThrusterFXStrength;	
	} else {												//... and backward
		ThrusterFXStrengthLeftFront = ThrusterFXStrength;
		ThrusterFXStrengthRightFront = ThrusterFXStrength;
	}
	
	if(BoxComponent->GetPhysicsAngularVelocityInDegrees().Z>0.f)		//We are moving left
	{
		ThrusterFXStrengthLeft = ThrusterFXRotationStrength;
	} else {															//We are moving right
		ThrusterFXStrengthRight = ThrusterFXRotationStrength;
	}
	
	// play thruster sound
	bool shouldPlaySound = !FMath::IsNearlyZero(ThrusterFXStrengthCentral) ||
					  !FMath::IsNearlyZero(ThrusterFXStrengthLeft) ||
					  !FMath::IsNearlyZero(ThrusterFXStrengthRight) ||
					  !FMath::IsNearlyZero(ThrusterFXStrengthLeftFront) ||
					  !FMath::IsNearlyZero(ThrusterFXStrengthRightFront);
		
	CurrentThrusterVolume = FMath::Min(ThrusterFXStrength, 1.5f);
		
	ENetMode NetMode = GetNetMode();

	if((NetMode == NM_DedicatedServer || NetMode == NM_ListenServer) && shouldPlaySound && ThrusterAudioComponent) {
		ThrusterAudioComponent->AdjustVolume(2,CurrentThrusterVolume,EAudioFaderCurve::Linear);
	}

	
	UpdateThrusterParameters(ThrusterFXNiagaraComponent, ThrusterFXStrengthCentral);
	UpdateThrusterParameters(ThrusterFXNiagaraComponentLeft, ThrusterFXStrengthLeft);
	UpdateThrusterParameters(ThrusterFXNiagaraComponentRight, ThrusterFXStrengthRight);
	UpdateThrusterParameters(ThrusterFXNiagaraComponentLeftFront, ThrusterFXStrengthLeftFront);
	UpdateThrusterParameters(ThrusterFXNiagaraComponentRightFront, ThrusterFXStrengthRightFront);
}

void APlayerSpaceShipPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HasAuthority())
	{
		TickBoost(DeltaTime);
		TickMovement(DeltaTime);
		TickAutoFire(DeltaTime);
	}
	TickThrusterFX(DeltaTime);
}

void APlayerSpaceShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!EnhancedInputComponent || !PlayerController)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(InputMappingContext, 0);
	}

	if (MoveAction)
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerSpaceShipPawn::HandleMoveInput);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &APlayerSpaceShipPawn::HandleMoveInput);
	}
	if (BoostAction)
	{
		EnhancedInputComponent->BindAction(BoostAction, ETriggerEvent::Started, this, &APlayerSpaceShipPawn::HandleBoostStarted);
		EnhancedInputComponent->BindAction(BoostAction, ETriggerEvent::Completed, this, &APlayerSpaceShipPawn::HandleBoostCompleted);
	}
}

void APlayerSpaceShipPawn::HandleMoveInput(const FInputActionValue& Value)
{
	// Screen directions in the world: the camera does not turn with the ship.
	const FVector2D Input = Value.Get<FVector2D>().GetClampedToMaxSize(1.f);
	const FVector Up = FVector(FollowCamera->GetUpVector().X, FollowCamera->GetUpVector().Y, 0.f).GetSafeNormal();
	const FVector Right = FVector(FollowCamera->GetRightVector().X, FollowCamera->GetRightVector().Y, 0.f).GetSafeNormal();
	const FVector World = Right * Input.X + Up * Input.Y;
	const FVector2D Direction(World.X, World.Y);

	// Only send changes: Triggered fires every frame while a key is held.
	if (!Direction.Equals(MoveDirection, 0.01f))
	{
		MoveDirection = Direction;
		ServerSetMoveDirection(Direction);
	}
}

void APlayerSpaceShipPawn::HandleBoostStarted()
{
	ServerSetBoosting(true);
}

void APlayerSpaceShipPawn::HandleBoostCompleted()
{
	ServerSetBoosting(false);
}

void APlayerSpaceShipPawn::ServerSetBoosting_Implementation(bool bInBoosting)
{
	bBoostHeld = bInBoosting;
}

void APlayerSpaceShipPawn::TickBoost(float DeltaTime)
{
	const float OldEnergy = BoostEnergy;
	const bool bWasExhausted = bBoostExhausted;

	// Energy is only used while the ship is actually flying with boost.
	bBoosting = bBoostHeld && !bBoostExhausted && !MoveDirection.IsNearlyZero();
	if (bBoosting)
	{
		BoostEnergy = FMath::Max(BoostEnergy - BoostDrainPerSecond * DeltaTime, 0.f);
		if (BoostEnergy <= 0.f)
		{
			bBoostExhausted = true;
			bBoosting = false;
		}
	}
	else
	{
		BoostEnergy = FMath::Min(BoostEnergy + BoostRechargePerSecond * DeltaTime, MaxBoostEnergy);
		if (bBoostExhausted && BoostEnergy >= MaxBoostEnergy)
		{
			bBoostExhausted = false;
		}
	}

	if (BoostEnergy != OldEnergy || bBoostExhausted != bWasExhausted)
	{
		OnBoostEnergyChanged.Broadcast(BoostEnergy, MaxBoostEnergy, bBoostExhausted);
	}
}

void APlayerSpaceShipPawn::OnRep_BoostEnergy()
{
	OnBoostEnergyChanged.Broadcast(BoostEnergy, MaxBoostEnergy, bBoostExhausted);
}

void APlayerSpaceShipPawn::ServerSetMoveDirection_Implementation(FVector2D Direction)
{
	MoveDirection = Direction.GetClampedToMaxSize(1.f);
}

void APlayerSpaceShipPawn::TickMovement(float DeltaTime)
{
	const float Amount = MoveDirection.Size();
	const float CurrentTurnRate = BoxComponent->GetPhysicsAngularVelocityInDegrees().Z;

	if (Amount < KINDA_SMALL_NUMBER)
	{
		// No input: the ship keeps its heading and glides out (damping of the box).
		Force = FVector::ZeroVector;
		return;
	}

	// Turn towards the pressed direction; the turn rate changes with TurnAcceleration, so the ship swings round.
	const FVector Wanted(MoveDirection.X / Amount, MoveDirection.Y / Amount, 0.f);
	const float AngleToGo = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Wanted.Rotation().Yaw);
	const float WantedTurnRate = FMath::Clamp(AngleToGo * TurnResponse, -MaxTurnSpeed, MaxTurnSpeed);
	const float TurnRate = FMath::FInterpConstantTo(CurrentTurnRate, WantedTurnRate, DeltaTime, TurnAcceleration);
	BoxComponent->SetPhysicsAngularVelocityInDegrees(FVector(0.f, 0.f, TurnRate));

	// Thrust only along the nose, growing as the nose comes round to the pressed direction.
	const float Alignment = FMath::Clamp(1.f - FMath::Abs(AngleToGo) / ThrustAngle, 0.f, 1.f);
	const float Thrust = ThrustSpeed * (bBoosting ? BoostThrustMultiplier : 1.f);
	Force = GetActorForwardVector() * Thrust * Amount * Alignment;
	BoxComponent->AddForce(Force, NAME_None, true);

	if (!ThrusterSoundPlaying && !Force.IsNearlyZero())
	{
		ThrusterSoundPlaying = true;
		PlaySoundOnNetwork(ThrusterAudioComponent, true);
	}
}

void APlayerSpaceShipPawn::TickAutoFire(float DeltaTime)
{
	for (UGDTWeaponMountComponent* Mount : WeaponMounts)
	{
		if (Mount)
		{
			Mount->TickFire(DeltaTime, *ShipStats);
		}
	}
}

void APlayerSpaceShipPawn::MulticastPlayWeaponSound_Implementation(USoundBase* Sound, FVector_NetQuantize Location)
{
	UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, 0.3f);
}

void APlayerSpaceShipPawn::OnShipCollision(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Only apply damage on the server - clients may also receive this Hit event locally,
	// but TakeDamage/health changes must stay authoritative.
	if (!HasAuthority() || !OtherActor)
	{
		return;
	}

	if (!OtherActor->ActorHasTag(TEXT("enemy")))
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (const float* LastTime = LastRamDamageTimeByActor.Find(OtherActor))
	{
		if (Now - *LastTime < RamDamageCooldown)
		{
			return;
		}
	}
	LastRamDamageTimeByActor.Add(OtherActor, Now);

	UGameplayStatics::ApplyDamage(this, RamDamage, nullptr, OtherActor, RamDamageTypeClass);
	UGameplayStatics::ApplyDamage(OtherActor, RamDamage, GetController(), this, RamDamageTypeClass);
}

void APlayerSpaceShipPawn::HandleProjectileHit_Implementation(AActor* HitActor, AActor* ProjectileActor, UActorComponent* HitComponent)
{
	if (HitActor && ProjectileActor)
	{
		// find blueprints of asteroids by name
		FString ClassName = HitActor->GetClass()->GetName();
		if (ClassName.StartsWith(TEXT("BP_AsteroidsActor")))
		{
			FName EventName = FName("DestroyAsteroid");
			if (HitActor->FindFunction(EventName))
			{
				// trigger external event "DestroyAsteroid" of BP_AsteroidsActor
				// GLog -> standard logger for debugging by errors while event is triggered
				// bForceCallWithNonExec = true -> trigger the event regardless of whether it is private
				// function only works if event don't need parameters! Alternative use function ProcessEvent
				HitActor->CallFunctionByNameWithArguments(*EventName.ToString(), *GLog, nullptr, true);
				ProjectileActor->Destroy();
			}
		}
		else if (HitActor->ActorHasTag("level") || HitActor->ActorHasTag("enemy") || HitActor->ActorHasTag("asteroid")
			|| HitActor->ActorHasTag("breakable"))
		{
			ProjectileActor->Destroy();
		}
	} else
	{
		// Missing HitActor or ProjectileActor
	}
}

AActor* APlayerSpaceShipPawn::FindClosestActor(const float MaxDistanceForSearching, const FName Tag)
{
	AActor* ClosestActor = nullptr;

	// Use squared distance to avoid expensive sqrt calculations
	float ClosestDistanceSquared = MaxDistanceForSearching * MaxDistanceForSearching;
	const FVector MyLocation = GetActorLocation();

	// Use Sphere Overlap instead of iterating all actors - O(log n) vs O(n)
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = GetWorld()->OverlapMultiByChannel(
		Overlaps,
		MyLocation,
		FQuat::Identity,
		ECC_Pawn,  // Collision channel for pawns
		FCollisionShape::MakeSphere(MaxDistanceForSearching),
		QueryParams
	);

	if (bHit)
	{
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Actor = Overlap.GetActor();
			if (Actor && Actor->ActorHasTag(Tag))
			{
				const float DistanceSquared = FVector::DistSquared(MyLocation, Actor->GetActorLocation());
				if (DistanceSquared < ClosestDistanceSquared)
				{
					ClosestDistanceSquared = DistanceSquared;
					ClosestActor = Actor;
				}
			}
		}
	}
	return ClosestActor;
}

float APlayerSpaceShipPawn::GetRadarRotationAngle(const FName Tag)
{
      const AActor* CurrentClosestActor = FindClosestActor(MaxDistanceForSearchingActorsForRadar, Tag);
      if (!CurrentClosestActor || !IsValid(CurrentClosestActor))
      {
          return 0.0f;
      }

      return GetRadarAngleToLocation(CurrentClosestActor->GetActorLocation());
}

float APlayerSpaceShipPawn::GetRadarAngleToLocation(const FVector& TargetLocation) const
{
      // Arrow rotation for a target, based on the world-space direction (see GetRadarScreenDirection).
      return GetRadarWorldDirection(TargetLocation) - RadarArrowTextureDirection;
}

float APlayerSpaceShipPawn::GetRadarWorldDirection(const FVector& TargetLocation) const
{
      // The camera looks along +X without inheriting the ship's yaw:
      // world +X is screen-up, world +Y is screen-right.
      // (Earlier versions started at an offset that was rotated with the ship, which made
      // the compass swing whenever the ship turned.)
      const FVector Direction = (TargetLocation - GetActorLocation()).GetSafeNormal2D();
      return FMath::RadiansToDegrees(FMath::Atan2(-Direction.X, Direction.Y));
}

float APlayerSpaceShipPawn::GetRadarScreenDirection(const FVector& TargetLocation) const
{
	// From where the ship is drawn to where the target is drawn, so the arrow shows the player's
	// direction to the target as seen on screen, regardless of camera angle or ship rotation.
	const APlayerController* PC = GetController<APlayerController>();
	FVector2D TargetScreen;
	FVector2D PlayerScreen;
	if (PC
		&& PC->ProjectWorldLocationToScreen(TargetLocation, TargetScreen, true)
		&& PC->ProjectWorldLocationToScreen(GetActorLocation(), PlayerScreen, true)
		&& !(TargetScreen - PlayerScreen).IsNearlyZero())
	{
		const FVector2D Direction = TargetScreen - PlayerScreen;
		return FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
	}
	return GetRadarWorldDirection(TargetLocation);
}

void APlayerSpaceShipPawn::PlaceRadarArrow(UWidget* Arrow, float ScreenDirection) const
{
	// Like a compass needle on a ring: the arrow sits on a circle around its designer position,
	// on the side of the target, and points outwards.
	const float Radians = FMath::DegreesToRadians(ScreenDirection);
	Arrow->SetRenderTranslation(FVector2D(FMath::Cos(Radians), FMath::Sin(Radians)) * RadarRingRadius);
	Arrow->SetRenderTransformAngle(ScreenDirection - RadarArrowTextureDirection);
}

void APlayerSpaceShipPawn::UpdateRadarArrows(UWidget* AsteroidArrow, UWidget* DropzoneArrow)
{
	auto ApplyColor = [](UWidget* Arrow, const FLinearColor& Color)
	{
		UImage* Image = Cast<UImage>(Arrow);
		if (Image && !Image->GetColorAndOpacity().Equals(Color))
		{
			Image->SetColorAndOpacity(Color);
		}
	};
	ApplyColor(AsteroidArrow, AsteroidArrowColor);
	ApplyColor(DropzoneArrow, DropzoneArrowColor);

	if (AsteroidArrow)
	{
		const AActor* Asteroid = FindClosestMineralAsteroid();
		AsteroidArrow->SetVisibility(Asteroid ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (Asteroid)
		{
			PlaceRadarArrow(AsteroidArrow, GetRadarScreenDirection(Asteroid->GetActorLocation()));
		}
	}

	if (DropzoneArrow)
	{
		// Without a dropzone (start tile currently recycled) point to the start tile center,
		// which is always the world origin.
		const AActor* Dropzone = FindDropzone();
		const FVector Target = Dropzone ? Dropzone->GetActorLocation() : FVector::ZeroVector;
		PlaceRadarArrow(DropzoneArrow, GetRadarScreenDirection(Target));
	}
}

AActor* APlayerSpaceShipPawn::FindClosestMineralAsteroid() const
{
	// Only a few dozen asteroids exist (spawned by the endless tiles), so iterating them is cheap.
	AActor* Closest = nullptr;
	double ClosestDistSq = TNumericLimits<double>::Max();
	const FVector MyLocation = GetActorLocation();
	for (TActorIterator<AMineralAsteroid> It(GetWorld()); It; ++It)
	{
		const double DistSq = FVector::DistSquared(MyLocation, It->GetActorLocation());
		if (DistSq < ClosestDistSq)
		{
			ClosestDistSq = DistSq;
			Closest = *It;
		}
	}
	return Closest;
}

AActor* APlayerSpaceShipPawn::FindDropzone()
{
	if (CachedDropzone.IsValid())
	{
		return CachedDropzone.Get();
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextDropzoneSearchTime)
	{
		return nullptr;
	}
	NextDropzoneSearchTime = Now + 1.0;

	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsWithTag(this, DropzoneTag, Found);
	CachedDropzone = Found.Num() > 0 ? Found[0] : nullptr;
	return CachedDropzone.Get();
}

AActor* APlayerSpaceShipPawn::FindClosestTarget(const FName Tag)
{
	return FindClosestActor(MaxDistanceForSearchingActors, Tag);
}


void APlayerSpaceShipPawn::UpdateWreckArrow(UWidget* WreckArrow) const
{
	if (!WreckArrow)
	{
		return;
	}
	// Few wrecks exist at a time (one per death with cargo), so iterating them is cheap.
	const AGDTCargoWreck* Nearest = nullptr;
	double NearestDistSq = TNumericLimits<double>::Max();
	for (TActorIterator<AGDTCargoWreck> It(GetWorld()); It; ++It)
	{
		const double DistSq = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = *It;
		}
	}

	WreckArrow->SetVisibility(Nearest ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (!Nearest)
	{
		return;
	}
	if (UImage* Image = Cast<UImage>(WreckArrow); Image && !Image->GetColorAndOpacity().Equals(WreckArrowColor))
	{
		Image->SetColorAndOpacity(WreckArrowColor);
	}
	PlaceRadarArrow(WreckArrow, GetRadarScreenDirection(Nearest->GetActorLocation()));
}

void APlayerSpaceShipPawn::StartSpawnProtection(float Seconds)
{
	if (!HasAuthority() || Seconds <= 0.f)
	{
		return;
	}
	ShipStats->SetInvulnerable(true);
	GetWorldTimerManager().SetTimer(SpawnProtectionTimer, this, &APlayerSpaceShipPawn::EndSpawnProtection, Seconds);
}

void APlayerSpaceShipPawn::EndSpawnProtection()
{
	ShipStats->SetInvulnerable(false);
}

void APlayerSpaceShipPawn::HandleInvulnerabilityChanged(bool bInvulnerable)
{
	if (bInvulnerable)
	{
		GetWorldTimerManager().SetTimer(BlinkTimer, this, &APlayerSpaceShipPawn::ToggleBlink, BlinkInterval, true);
		return;
	}
	GetWorldTimerManager().ClearTimer(BlinkTimer);
	bBlinkVisible = false;
	ToggleBlink();
}

void APlayerSpaceShipPawn::ToggleBlink()
{
	bBlinkVisible = !bBlinkVisible;
	// The weapon mounts hang on the ship mesh's sockets, so they blink with it.
	SpaceshipMesh->SetVisibility(bBlinkVisible, true);
}

FVector APlayerSpaceShipPawn::GetNoseLocation() const
{
	const float HullFront = BoxComponent ? BoxComponent->GetScaledBoxExtent().X : 0.f;
	return GetActorLocation() + GetActorForwardVector() * (HullFront + MuzzleDistanceFromHull);
}
