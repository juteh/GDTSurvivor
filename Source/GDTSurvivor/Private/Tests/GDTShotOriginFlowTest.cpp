#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "Ship/GDTWeaponMountComponent.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "Ship/ShipStatsComponent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace GDTShotOriginFlowTest
{
	struct FState
	{
		TWeakObjectPtr<APlayerSpaceShipPawn> Ship;
		float Health = 0.f;
	};

	APlayerSpaceShipPawn* GetPlayerShip()
	{
		UWorld* World = GEditor ? GEditor->PlayWorld.Get() : nullptr;
		APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
		return Controller ? Cast<APlayerSpaceShipPawn>(Controller->GetPawn()) : nullptr;
	}
}

// End to end in Level_Endless: the ship's own shots start outside its hull and never hit it. Ships without
// weapon sockets (the Blueprint mesh) fire from the nose.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTShotOriginFlowTest, "GDTSurvivor.Flow.ShotsLeaveTheShip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTShotOriginFlowTest::RunTest(const FString& Parameters)
{
	using namespace GDTShotOriginFlowTest;
	TSharedRef<FState> State = MakeShared<FState>();

	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/GDTSurvivor/Maps/SurvivorMode/Level_Endless")));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(1.f));

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		APlayerSpaceShipPawn* Ship = GetPlayerShip();
		if (!TestNotNull(TEXT("Player ship"), Ship))
		{
			return true;
		}
		State->Ship = Ship;
		const UShipStatsComponent* Stats = Ship->FindComponentByClass<UShipStatsComponent>();
		State->Health = Stats->GetHealth() + Stats->GetShield();

		TArray<UGDTWeaponMountComponent*> Mounts;
		Ship->GetWeaponMounts(Mounts);
		TestTrue(TEXT("Ship has weapons"), Mounts.Num() > 0);
		const float HullFront = CastChecked<UBoxComponent>(Ship->GetRootComponent())->GetScaledBoxExtent().X;
		for (const UGDTWeaponMountComponent* Mount : Mounts)
		{
			const FVector Local = Ship->GetActorTransform().InverseTransformPosition(Mount->GetShotOrigin());
			TestTrue(FString::Printf(TEXT("%s fires from outside the hull (x=%.0f, hull front %.0f)"), *Mount->GetName(), Local.X, HullFront),
				Local.X > HullFront);
		}
		return true;
	}));

	// One second of automatic fire: the ship must not have damaged itself.
	ADD_LATENT_AUTOMATION_COMMAND(FEngineWaitLatentCommand(1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		if (APlayerSpaceShipPawn* Ship = State->Ship.Get())
		{
			const UShipStatsComponent* Stats = Ship->FindComponentByClass<UShipStatsComponent>();
			TestEqual(TEXT("Own shots do no damage (health + shield)"), Stats->GetHealth() + Stats->GetShield(), State->Health);
		}
		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
