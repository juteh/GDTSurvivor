#include "UI/PlayerHUDWidget.h"

#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Ship/PlayerSpaceShipPawn.h"
#include "Game/ShipPlayerState.h"
#include "Ship/ShipStatsComponent.h"
#include "UI/SegmentedBar.h"
#include "Upgrades/UpgradeDefinition.h"
#include "UI/UpgradeEntryWidget.h"
#include "UI/GDTWeaponIconWidget.h"
#include "Ship/GDTWeaponMountComponent.h"

#define LOCTEXT_NAMESPACE "PlayerHUD"

void UPlayerHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PawnChangedHandle = PlayerController->GetOnNewPawnNotifier().AddUObject(this, &UPlayerHUDWidget::HandlePawnChanged);
		HandlePawnChanged(PlayerController->GetPawn());
	}
}

void UPlayerHUDWidget::NativeDestruct()
{
	UnbindFromStats();
	UnbindFromPlayerState();

	if (APlayerSpaceShipPawn* Ship = BoundShip.Get())
	{
		Ship->OnBoostEnergyChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleBoostEnergyChanged);
		Ship->OnWeaponsChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleWeaponsChanged);
	}

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->GetOnNewPawnNotifier().Remove(PawnChangedHandle);
	}

	Super::NativeDestruct();
}

void UPlayerHUDWidget::HandlePawnChanged(APawn* NewPawn)
{
	BindToStats(NewPawn ? NewPawn->FindComponentByClass<UShipStatsComponent>() : nullptr);

	if (APlayerSpaceShipPawn* OldShip = BoundShip.Get())
	{
		OldShip->OnBoostEnergyChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleBoostEnergyChanged);
		OldShip->OnWeaponsChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleWeaponsChanged);
	}
	BoundShip = Cast<APlayerSpaceShipPawn>(NewPawn);
	if (APlayerSpaceShipPawn* Ship = BoundShip.Get())
	{
		Ship->OnBoostEnergyChanged.AddUniqueDynamic(this, &UPlayerHUDWidget::HandleBoostEnergyChanged);
		Ship->OnWeaponsChanged.AddUniqueDynamic(this, &UPlayerHUDWidget::HandleWeaponsChanged);
		HandleBoostEnergyChanged(Ship->GetBoostEnergy(), Ship->GetMaxBoostEnergy(), Ship->IsBoostExhausted());
	}
	HandleWeaponsChanged();

	// The player state usually exists before the HUD; this also catches the case where it arrives later.
	if (!BoundPlayerState.IsValid())
	{
		BindToPlayerState(GetOwningPlayerState<AShipPlayerState>());
	}
}

void UPlayerHUDWidget::HandleWeaponsChanged()
{
	if (!WeaponRow)
	{
		return;
	}
	WeaponRow->ClearChildren();

	const APlayerSpaceShipPawn* Ship = BoundShip.Get();
	if (!Ship || !WeaponIconClass)
	{
		return;
	}
	TArray<UGDTWeaponMountComponent*> Mounts;
	Ship->GetWeaponMounts(Mounts);
	for (const UGDTWeaponMountComponent* Mount : Mounts)
	{
		UGDTWeaponIconWidget* WeaponIcon = CreateWidget<UGDTWeaponIconWidget>(this, WeaponIconClass);
		WeaponIcon->SetWeapon(Mount->GetWeapon());
		WeaponRow->AddChild(WeaponIcon);
	}
}

// Ship stats

void UPlayerHUDWidget::BindToStats(UShipStatsComponent* Stats)
{
	UnbindFromStats();
	if (!Stats)
	{
		return;
	}

	BoundStats = Stats;
	Stats->OnHealthChanged.AddUniqueDynamic(this, &UPlayerHUDWidget::HandleHealthChanged);
	Stats->OnShieldChanged.AddUniqueDynamic(this, &UPlayerHUDWidget::HandleShieldChanged);

	HandleHealthChanged(Stats->GetHealth(), Stats->GetMaxHealth());
	HandleShieldChanged(Stats->GetShield(), Stats->GetMaxShield());
}

void UPlayerHUDWidget::UnbindFromStats()
{
	if (UShipStatsComponent* Stats = BoundStats.Get())
	{
		Stats->OnHealthChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleHealthChanged);
		Stats->OnShieldChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleShieldChanged);
	}
	BoundStats.Reset();
}

void UPlayerHUDWidget::HandleHealthChanged(float Current, float Max)
{
	ShowResource(PROG_Health, CommonTextBlock_Health, Current, Max);
}

void UPlayerHUDWidget::HandleShieldChanged(float Current, float Max)
{
	ShowResource(PROG_Shield, CommonTextBlock_Shield, Current, Max);
}

void UPlayerHUDWidget::HandleBoostEnergyChanged(float Current, float Max, bool bExhausted)
{
	if (PROG_Boost && CommonTextBlock_Boost)
	{
		ShowResource(PROG_Boost, CommonTextBlock_Boost, Current, Max);
	}
	else if (PROG_Boost)
	{
		PROG_Boost->SetPercent(Max > 0.f ? Current / Max : 0.f);
	}
	if (PROG_Boost)
	{
		PROG_Boost->SetRenderOpacity(bExhausted ? ExhaustedBoostOpacity : 1.f);
	}
}

void UPlayerHUDWidget::ShowResource(UProgressBar* Bar, UTextBlock* Text, float Current, float Max)
{
	Bar->SetPercent(Max > 0.f ? Current / Max : 0.f);
	Text->SetText(FText::Format(LOCTEXT("Resource", "{0}/{1}"),
		FText::AsNumber(FMath::RoundToInt(Current)), FText::AsNumber(FMath::RoundToInt(Max))));
}

// Player state

void UPlayerHUDWidget::BindToPlayerState(AShipPlayerState* PlayerState)
{
	UnbindFromPlayerState();
	if (!PlayerState)
	{
		return;
	}

	BoundPlayerState = PlayerState;
	PlayerState->OnExperienceChanged.AddUniqueDynamic(this, &UPlayerHUDWidget::HandleExperienceChanged);
	PlayerState->OnUpgradesChanged.AddUniqueDynamic(this, &UPlayerHUDWidget::HandleUpgradesChanged);
	
	HandleExperienceChanged(PlayerState->GetExperience(), PlayerState->GetExperiencePerLevel(), PlayerState->GetPlayerLevel());
	HandleUpgradesChanged();
}

void UPlayerHUDWidget::UnbindFromPlayerState()
{
	if (AShipPlayerState* PlayerState = BoundPlayerState.Get())
	{
		PlayerState->OnExperienceChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleExperienceChanged);
		PlayerState->OnUpgradesChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleUpgradesChanged);
	}
	BoundPlayerState.Reset();
}

void UPlayerHUDWidget::HandleExperienceChanged(int32 Experience, int32 ExperiencePerLevel, int32 Level)
{
	if (USegmentedBar* SegmentedBar = Cast<USegmentedBar>(ProgressBar_Experience))
	{
		SegmentedBar->SetLabel(FText::Format(LOCTEXT("LevelLabel", "LEVEL {0}"), Level));
	}
	CommonTextBlock_EXP->SetText(FText::Format(LOCTEXT("Experience", "{0}/{1}"), Experience, ExperiencePerLevel));
	ProgressBar_Experience->SetPercent(ExperiencePerLevel > 0 ? static_cast<float>(Experience) / ExperiencePerLevel : 0.f);
}

void UPlayerHUDWidget::HandleUpgradesChanged()
{
	const AShipPlayerState* PlayerState = BoundPlayerState.Get();
	if (!PlayerState || !UpgradeEntryClass)
	{
		return;
	}

	VerticalBox_UpgradeEntries->ClearChildren();

	// In the order the upgrades were first chosen.
	for (const FUpgradeStack& Stack : PlayerState->GetUpgradeStacks())
	{
		if (!Stack.Upgrade || Stack.Stacks <= 0)
		{
			continue;
		}

		UUpgradeEntryWidget* Entry = CreateWidget<UUpgradeEntryWidget>(GetOwningPlayer(), UpgradeEntryClass);
		Entry->SetEntry(Stack.Upgrade->DisplayName, Stack.Stacks);
		VerticalBox_UpgradeEntries->AddChild(Entry);
	}
}

#undef LOCTEXT_NAMESPACE

void UPlayerHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!WreckArrow)
	{
		return;
	}
	if (const APlayerSpaceShipPawn* Ship = BoundShip.Get())
	{
		Ship->UpdateWreckArrow(WreckArrow);
	}
	else
	{
		// No ship while waiting for the respawn.
		WreckArrow->SetVisibility(ESlateVisibility::Hidden);
	}
}
