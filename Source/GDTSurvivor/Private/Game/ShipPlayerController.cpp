#include "Game/ShipPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Game/ShipPlayerState.h"

void AShipPlayerController::ShowResultsForAllPlayers(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (AShipPlayerController* PlayerController = Cast<AShipPlayerController>(It->Get()))
		{
			PlayerController->ClientShowResults();
		}
	}
}

void AShipPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (InterfaceMappingContext)
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			InputSubsystem->AddMappingContext(InterfaceMappingContext, InterfaceMappingPriority);
		}
	}

	if (HUDClass)
	{
		HUDWidget = CreateWidget<UUserWidget>(this, HUDClass);
		HUDWidget->AddToViewport(OverlayZOrder);
	}

	BindToPlayerState();
}

void AShipPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	// Started = once per key press, no matter which triggers the action has.
	if (PauseAction)
	{
		EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &AShipPlayerController::ShowPauseMenu);
	}
	
	if (TogglePlayerListAction)
	{
		EnhancedInput->BindAction(TogglePlayerListAction, ETriggerEvent::Started, this, &AShipPlayerController::HandleTogglePlayerList);
	}
}

void AShipPlayerController::HandleTogglePlayerList()
{
	OnTogglePlayerList();
}

void AShipPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BindToPlayerState();
}

void AShipPlayerController::BindToPlayerState()
{
	AShipPlayerState* ShipPlayerState = GetPlayerState<AShipPlayerState>();
	if (bBoundToPlayerState || !ShipPlayerState || !IsLocalController())
	{
		return;
	}

	ShipPlayerState->OnLevelUp.AddUniqueDynamic(this, &AShipPlayerController::HandleLevelUp);
	bBoundToPlayerState = true;
}

void AShipPlayerController::HandleLevelUp(int32 NewLevel)
{
	++PendingLevelUps;
	if (!LevelUpWidget)
	{
		ShowNextLevelUpSelection();
	}
}

void AShipPlayerController::ShowNextLevelUpSelection()
{
	if (!LevelUpSelectionClass)
	{
		PendingLevelUps = 0;
		return;
	}

	LevelUpWidget = CreateWidget<UUserWidget>(this, LevelUpSelectionClass);
	ShowPausingScreen(LevelUpWidget);
}

void AShipPlayerController::CloseLevelUpSelection()
{
	if (LevelUpWidget)
	{
		LevelUpWidget->RemoveFromParent();
		LevelUpWidget = nullptr;
	}

	PendingLevelUps = FMath::Max(0, PendingLevelUps - 1);
	if (PendingLevelUps > 0)
	{
		ShowNextLevelUpSelection();
		return;
	}

	SetPause(false);
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void AShipPlayerController::ShowPauseMenu()
{
	if (!PauseMenuClass || PauseMenuWidget)
	{
		return;
	}

	// The menu keeps the focus; Back (Esc / B) closes it.
	PauseMenuWidget = CreateWidget<UUserWidget>(this, PauseMenuClass);
	ShowPausingScreen(PauseMenuWidget);
}

void AShipPlayerController::ClosePauseMenu()
{
	if (!PauseMenuWidget)
	{
		return;
	}

	PauseMenuWidget->RemoveFromParent();
	PauseMenuWidget = nullptr;

	SetPause(false);
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void AShipPlayerController::ClientShowResults_Implementation()
{
	if (!ResultBoardClass)
	{
		return;
	}

	// The result board replaces everything on screen.
	UWidgetLayoutLibrary::RemoveAllWidgets(this);
	HUDWidget = nullptr;
	LevelUpWidget = nullptr;
	PauseMenuWidget = nullptr;
	PendingLevelUps = 0;

	ShowPausingScreen(CreateWidget<UUserWidget>(this, ResultBoardClass));
}

void AShipPlayerController::ShowPausingScreen(UUserWidget* Screen)
{
	SetPause(true);
	SetShowMouseCursor(true);

	// Input mode first: the screen's menus set the focus to their start button when they are shown.
	SetInputMode(FInputModeUIOnly());
	Screen->AddToViewport();
}
