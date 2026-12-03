#pragma once

#include "CoreMinimal.h"
#include "UI/GDTMenuWidget.h"
#include "SettingsMenuWidget.generated.h"

class UGDTOptionRow;
class UUserSettingsSubsystem;

/**
 * Parent class of WBP_Settings. Fills the controls from UUserSettingsSubsystem and passes every change
 * back to it; the subsystem applies the values. Saves when the menu is closed (deactivated).
 * The option lists are created here, so an option's index always matches the value it stands for.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API USettingsMenuWidget : public UGDTMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> ResolutionRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> WindowModeRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> VSyncRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> QualityRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> AntiAliasingRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> GammaRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> MusicVolumeRow;

	// Sound effects volume.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGDTOptionRow> EffectsVolumeRow;

private:
	UUserSettingsSubsystem* GetUserSettings() const;

	void FillControls();
	void BindControls();
	void UnbindControls();

	UFUNCTION()
	void HandleResolutionChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleWindowModeChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleVSyncChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleQualityChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleAntiAliasingChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleGammaChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleMusicVolumeChanged(UGDTOptionRow* Row);

	UFUNCTION()
	void HandleSfxVolumeChanged(UGDTOptionRow* Row);

	// Same order as the options of ResolutionRow.
	TArray<FIntPoint> Resolutions;
};
