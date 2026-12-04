#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "PlayerHUDWidget.generated.h"

class AShipPlayerState;
class APawn;
class APlayerSpaceShipPawn;
class UPanelWidget;
class UWidget;
class UProgressBar;
class UShipStatsComponent;
class UTextBlock;
class UGDTWeaponIconWidget;
class UUpgradeEntryWidget;

/**
 * Parent class of WBP_HUD. Shows the player's values by listening to events, so nobody has to
 * push values into the HUD from outside:
 * - health and shield from the ship's UShipStatsComponent (follows the pawn on possession),
 * - boost energy and the mounted weapons from the ship (OnBoostEnergyChanged, OnWeaponsChanged),
 * - score, level, experience and chosen upgrades from AShipPlayerState.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UPlayerHUDWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// One icon per mounted weapon in WeaponRow, rebuilt on APlayerSpaceShipPawn::OnWeaponsChanged.
	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TSubclassOf<UGDTWeaponIconWidget> WeaponIconClass;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> WeaponRow;

	// Compass arrow to the nearest cargo wreck, placed by the ship every frame.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> WreckArrow;

	// One line per chosen upgrade in VerticalBox_UpgradeEntries.
	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TSubclassOf<UUpgradeEntryWidget> UpgradeEntryClass;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> PROG_Health;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> CommonTextBlock_Health;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> PROG_Shield;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> CommonTextBlock_Shield;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PROG_Boost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CommonTextBlock_Boost;

	// Opacity of the boost bar while it is exhausted (empty until full again).
	UPROPERTY(EditAnywhere, Category = "HUD", meta = (ClampMin = "0", ClampMax = "1"))
	float ExhaustedBoostOpacity = 0.45f;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> CommonTextBlock_EXP;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> ProgressBar_Experience;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UPanelWidget> VerticalBox_UpgradeEntries;

private:
	// Ship stats (health, shield)

	void HandlePawnChanged(APawn* NewPawn);

	UFUNCTION()
	void HandleWeaponsChanged();

	TWeakObjectPtr<APlayerSpaceShipPawn> BoundShip;

	void BindToStats(UShipStatsComponent* Stats);
	void UnbindFromStats();

	UFUNCTION()
	void HandleHealthChanged(float Current, float Max);

	UFUNCTION()
	void HandleShieldChanged(float Current, float Max);
	UFUNCTION()
	void HandleBoostEnergyChanged(float Current, float Max, bool bExhausted);

	static void ShowResource(UProgressBar* Bar, UTextBlock* Text, float Current, float Max);

	// Player state (level, upgrades)

	void BindToPlayerState(AShipPlayerState* PlayerState);
	void UnbindFromPlayerState();

	UFUNCTION()
	void HandleExperienceChanged(int32 Experience, int32 ExperiencePerLevel, int32 Level);

	UFUNCTION()
	void HandleUpgradesChanged();

	TWeakObjectPtr<UShipStatsComponent> BoundStats;

	TWeakObjectPtr<AShipPlayerState> BoundPlayerState;

	FDelegateHandle PawnChangedHandle;
};
