#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "Components/Image.h"
#include "UObject/StrongObjectPtr.h"
#include "EngineUtils.h"
#include "Game/GDTRunPayout.h"
#include "Game/ShipGameModeBase.h"
#include "Game/ShipPlayerController.h"
#include "Game/ShipPlayerState.h"
#include "Progression/MetaProgressionSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Minerals/MineralCatalog.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "Ship/ShipStatsComponent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "World/GDTCargoWreck.h"

namespace GDTDeathFlowTest
{
	struct FState
	{
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> FirstShip;
		FVector WreckLocation = FVector::ZeroVector;
		TStrongObjectPtr<UImage> Arrow;
	};

	UWorld* GetPlayWorld()
	{
		return GEditor ? GEditor->PlayWorld.Get() : nullptr;
	}

	int32 CountWrecks(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AGDTCargoWreck> It(World); It; ++It)
		{
			++Count;
		}
		return Count;
	}

	int32 CountCarried(const AShipPlayerState* PlayerState)
	{
		int32 Count = 0;
		for (const FMineralCount& Entry : PlayerState->GetCarriedMinerals())
		{
			Count += Entry.Count;
		}
		return Count;
	}

	void KillShip(APawn* Ship)
	{
		UGameplayStatics::ApplyDamage(Ship, 1.0e7f, nullptr, nullptr, nullptr);
	}
}

// End to end in Level_Endless: death drops the cargo as a wreck, the ship respawns at the base, the wreck can be
// collected, a death without cargo leaves no wreck.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTDeathFlowTest, "GDTSurvivor.Flow.DeathAndRespawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTDeathFlowTest::RunTest(const FString& Parameters)
{
	using namespace GDTDeathFlowTest;
	TSharedRef<FState> State = MakeShared<FState>();

	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/GDTSurvivor/Maps/SurvivorMode/Level_Endless")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(2.f));

	// Give the ship cargo and kill it.
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = GetPlayWorld();
		APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Ship = Controller ? Controller->GetPawn() : nullptr;
		AShipPlayerState* PlayerState = Controller ? Controller->GetPlayerState<AShipPlayerState>() : nullptr;
		const UMineralCatalog* Catalog = UMineralCatalog::Get();
		if (!TestNotNull(TEXT("Ship"), Ship) || !TestNotNull(TEXT("Player state"), PlayerState)
			|| !TestTrue(TEXT("Mineral catalog has minerals"), Catalog && !Catalog->Minerals.IsEmpty()))
		{
			return true;
		}
		State->Controller = Controller;
		State->FirstShip = Ship;
		FMineralCount Cargo;
		Cargo.Mineral = Catalog->Minerals[0];
		Cargo.Count = 3;
		PlayerState->AddCarriedMinerals({ Cargo });
		// Die away from the base, so the respawned ship does not land in the wreck.
		Ship->SetActorLocation(Ship->GetActorLocation() + FVector(2000.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		State->WreckLocation = Ship->GetActorLocation();
		KillShip(Ship);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(0.5f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = GetPlayWorld();
		const AShipPlayerState* PlayerState = State->Controller.IsValid() ? State->Controller->GetPlayerState<AShipPlayerState>() : nullptr;
		if (!World || !TestNotNull(TEXT("Player state after death"), PlayerState))
		{
			return true;
		}
		TestEqual(TEXT("One death counted"), PlayerState->GetDeaths(), 1);
		TestEqual(TEXT("Cargo left the ship"), CountCarried(PlayerState), 0);
		TestEqual(TEXT("One wreck"), CountWrecks(World), 1);
		for (TActorIterator<AGDTCargoWreck> It(World); It; ++It)
		{
			TestEqual(TEXT("Wreck holds the cargo"), It->GetCargo().Num(), 1);
			TestTrue(TEXT("Wreck at the death position"), It->GetActorLocation().Equals(State->WreckLocation, 1.f));
		}
		TestFalse(TEXT("Old ship gone"), State->FirstShip.IsValid() && !State->FirstShip->IsActorBeingDestroyed());
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(3.f));

	// Respawned at the base with full health; then fly into the wreck.
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		APawn* Ship = State->Controller.IsValid() ? State->Controller->GetPawn() : nullptr;
		if (!TestNotNull(TEXT("Respawned ship"), Ship))
		{
			return true;
		}
		const UShipStatsComponent* Stats = Ship->FindComponentByClass<UShipStatsComponent>();
		TestTrue(TEXT("Full health"), Stats && Stats->GetHealth() == Stats->GetMaxHealth() && Stats->GetHealth() > 0.f);
		TestTrue(TEXT("Spawn protection after a respawn"), Stats && Stats->IsInvulnerable());
		UGameplayStatics::ApplyDamage(Ship, 50.f, nullptr, nullptr, nullptr);
		TestTrue(TEXT("No damage while protected"), Stats && Stats->GetHealth() == Stats->GetMaxHealth());

		const APlayerSpaceShipPawn* SpaceShip = Cast<APlayerSpaceShipPawn>(Ship);
		if (TestNotNull(TEXT("Player ship"), SpaceShip))
		{
			UImage* Arrow = NewObject<UImage>(GetTransientPackage());
			Arrow->SetVisibility(ESlateVisibility::Hidden);
			SpaceShip->UpdateWreckArrow(Arrow);
			TestTrue(TEXT("Wreck arrow shown while a wreck exists"), (Arrow->GetVisibility() != ESlateVisibility::Hidden));
			State->Arrow.Reset(Arrow);
		}
		Ship->SetActorLocation(State->WreckLocation, false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(0.5f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = GetPlayWorld();
		AShipPlayerState* PlayerState = State->Controller.IsValid() ? State->Controller->GetPlayerState<AShipPlayerState>() : nullptr;
		if (!World || !PlayerState)
		{
			return true;
		}
		TestEqual(TEXT("Wreck collected"), CountWrecks(World), 0);
		TestEqual(TEXT("Cargo carried again"), CountCarried(PlayerState), 3);
		if (const APlayerSpaceShipPawn* SpaceShip = Cast<APlayerSpaceShipPawn>(State->Controller->GetPawn()))
		{
			SpaceShip->UpdateWreckArrow(State->Arrow.Get());
			TestFalse(TEXT("Wreck arrow hidden without wrecks"), State->Arrow.IsValid() && State->Arrow->GetVisibility() != ESlateVisibility::Hidden);
		}
		return true;
	}));
	// Spawn protection (2 s) runs out.
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(2.f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		AShipPlayerState* PlayerState = State->Controller.IsValid() ? State->Controller->GetPlayerState<AShipPlayerState>() : nullptr;
		if (!PlayerState)
		{
			return true;
		}

		// A death without cargo leaves no wreck.
		PlayerState->TakeCarriedMinerals();
		if (APawn* Ship = State->Controller->GetPawn())
		{
			const UShipStatsComponent* Stats = Ship->FindComponentByClass<UShipStatsComponent>();
			TestFalse(TEXT("Spawn protection ended"), Stats && Stats->IsInvulnerable());
			KillShip(Ship);
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(0.5f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = GetPlayWorld();
		const AShipPlayerState* PlayerState = State->Controller.IsValid() ? State->Controller->GetPlayerState<AShipPlayerState>() : nullptr;
		if (World && PlayerState)
		{
			TestEqual(TEXT("Second death counted"), PlayerState->GetDeaths(), 2);
			TestEqual(TEXT("No wreck without cargo"), CountWrecks(World), 0);
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

namespace GDTDeathFlowTest
{
	struct FRunEndState
	{
		TWeakObjectPtr<APlayerController> Controller;
		int32 MoneyBefore = 0;
		int32 ExpectedPayout = 0;
	};
}

// End of run in Level_Endless: the payout (delivered value minus 10 % per death) is credited once even if FinishRun
// is reached twice, and a player waiting for the respawn does not get a ship after the end.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTFinishRunTest, "GDTSurvivor.Flow.FinishRun",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTFinishRunTest::RunTest(const FString& Parameters)
{
	using namespace GDTDeathFlowTest;
	TSharedRef<FRunEndState> State = MakeShared<FRunEndState>();

	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/GDTSurvivor/Maps/SurvivorMode/Level_Endless")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(2.f));

	// Deliver cargo, die once, then end the run twice while the player waits for the respawn.
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = GetPlayWorld();
		APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
		AShipPlayerState* PlayerState = Controller ? Controller->GetPlayerState<AShipPlayerState>() : nullptr;
		AShipGameModeBase* GameMode = World ? World->GetAuthGameMode<AShipGameModeBase>() : nullptr;
		const UMineralCatalog* Catalog = UMineralCatalog::Get();
		const UMetaProgressionSubsystem* Meta = World ? World->GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
		if (!TestNotNull(TEXT("Player state"), PlayerState) || !TestNotNull(TEXT("Game mode"), GameMode) || !TestNotNull(TEXT("Meta"), Meta)
			|| !TestTrue(TEXT("Minerals"), Catalog && !Catalog->Minerals.IsEmpty()))
		{
			return true;
		}
		State->Controller = Controller;
		FMineralCount Cargo;
		Cargo.Mineral = Catalog->Minerals[0];
		Cargo.Count = 5;
		PlayerState->AddCarriedMinerals({ Cargo });
		PlayerState->DeliverMinerals();
		const int32 Delivered = PlayerState->GetDeliveredMineralValue();
		TestTrue(TEXT("Something delivered"), Delivered > 0);
		State->ExpectedPayout = GDTComputeRunPayout(Delivered, 1, 0.1f);
		State->MoneyBefore = Meta->GetMoney();

		KillShip(Controller->GetPawn());
		GameMode->FinishRun();
		GameMode->FinishRun();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(4.f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = GetPlayWorld();
		UMetaProgressionSubsystem* Meta = World ? World->GetGameInstance()->GetSubsystem<UMetaProgressionSubsystem>() : nullptr;
		const AShipPlayerController* Controller = Cast<AShipPlayerController>(State->Controller.Get());
		if (!Meta || !TestNotNull(TEXT("Ship player controller"), Controller))
		{
			return true;
		}
		TestEqual(TEXT("Payout credited exactly once"), Meta->GetMoney() - State->MoneyBefore, State->ExpectedPayout);
		TestEqual(TEXT("Payout shown"), Controller->GetRunPayout(), State->ExpectedPayout);
		TestEqual(TEXT("Malus shown"), Controller->GetRunMalusPercent(), 10);
		TestNull(TEXT("No respawn after the run ended"), Controller->GetPawn());
		// Leave the player's real save as it was.
		Meta->AddMoney(State->MoneyBefore - Meta->GetMoney());
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
