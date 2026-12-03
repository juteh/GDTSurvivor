#include "UI/SettingsMenuWidget.h"

#include "UI/GDTOptionRow.h"
#include "UserSettings/UserSettingsSubsystem.h"

namespace
{
	// Index = EWindowMode::Type.
	const TCHAR* const WindowModeOptions[] = { TEXT("Fullscreen"), TEXT("Windowed Fullscreen"), TEXT("Windowed") };

	// Index 0 = on.
	const TCHAR* const VSyncOptions[] = { TEXT("On"), TEXT("Off") };

	// Index = overall scalability level.
	const TCHAR* const QualityOptions[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra") };

	// Index = EAntiAliasingMode.
	const TCHAR* const AntiAliasingOptions[] = { TEXT("Off"), TEXT("FXAA"), TEXT("TAA"), TEXT("TSR") };

	template <int32 N>
	TArray<FText> ToTexts(const TCHAR* const (&Options)[N])
	{
		TArray<FText> Texts;
		for (const TCHAR* Option : Options)
		{
			Texts.Add(FText::FromString(Option));
		}
		return Texts;
	}
}

void USettingsMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Fill first, then listen: setting the current values must not apply them again.
	FillControls();
	BindControls();
}

void USettingsMenuWidget::NativeDestruct()
{
	UnbindControls();
	if (UUserSettingsSubsystem* Settings = GetUserSettings())
	{
		Settings->SaveSettings();
	}

	Super::NativeDestruct();
}

void USettingsMenuWidget::NativeOnDeactivated()
{
	if (UUserSettingsSubsystem* Settings = GetUserSettings())
	{
		Settings->SaveSettings();
	}

	Super::NativeOnDeactivated();
}

UWidget* USettingsMenuWidget::NativeGetDesiredFocusTarget() const
{
	return ResolutionRow;
}

UUserSettingsSubsystem* USettingsMenuWidget::GetUserSettings() const
{
	return UUserSettingsSubsystem::GetUserSettings(this);
}

void USettingsMenuWidget::FillControls()
{
	const UUserSettingsSubsystem* Settings = GetUserSettings();
	if (!Settings)
	{
		return;
	}

	Resolutions = Settings->GetSupportedResolutions();
	TArray<FText> ResolutionTexts;
	for (const FIntPoint& Resolution : Resolutions)
	{
		ResolutionTexts.Add(FText::FromString(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y)));
	}
	ResolutionRow->SetOptions(ResolutionTexts, Resolutions.IndexOfByKey(Settings->GetResolution()));

	WindowModeRow->SetOptions(ToTexts(WindowModeOptions), Settings->GetWindowMode());
	VSyncRow->SetOptions(ToTexts(VSyncOptions), Settings->IsVSyncEnabled() ? 0 : 1);

	// A custom quality (-1) shows the row's "no option" text.
	QualityRow->SetOptions(ToTexts(QualityOptions), Settings->GetQualityLevel());
	AntiAliasingRow->SetOptions(ToTexts(AntiAliasingOptions), static_cast<int32>(Settings->GetAntiAliasing()));

	// Step size and how the number is shown are set on the rows in WBP_Settings.
	GammaRow->SetRange(UUserSettingsSubsystem::MinGamma, UUserSettingsSubsystem::MaxGamma);
	GammaRow->SetValue(Settings->GetGamma());

	MusicVolumeRow->SetRange(0.f, 1.f);
	MusicVolumeRow->SetValue(Settings->GetMusicVolume());

	EffectsVolumeRow->SetRange(0.f, 1.f);
	EffectsVolumeRow->SetValue(Settings->GetSfxVolume());
}

void USettingsMenuWidget::BindControls()
{
	ResolutionRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleResolutionChanged);
	WindowModeRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleWindowModeChanged);
	VSyncRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleVSyncChanged);
	QualityRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleQualityChanged);
	AntiAliasingRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleAntiAliasingChanged);
	GammaRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleGammaChanged);
	MusicVolumeRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleMusicVolumeChanged);
	EffectsVolumeRow->OnValueChanged.AddUniqueDynamic(this, &USettingsMenuWidget::HandleSfxVolumeChanged);
}

void USettingsMenuWidget::UnbindControls()
{
	ResolutionRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleResolutionChanged);
	WindowModeRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleWindowModeChanged);
	VSyncRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleVSyncChanged);
	QualityRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleQualityChanged);
	AntiAliasingRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleAntiAliasingChanged);
	GammaRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleGammaChanged);
	MusicVolumeRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleMusicVolumeChanged);
	EffectsVolumeRow->OnValueChanged.RemoveDynamic(this, &USettingsMenuWidget::HandleSfxVolumeChanged);
}

void USettingsMenuWidget::HandleResolutionChanged(UGDTOptionRow* Row)
{
	const int32 Index = Row->GetSelectedIndex();
	UUserSettingsSubsystem* Settings = GetUserSettings();
	if (Settings && Resolutions.IsValidIndex(Index))
	{
		Settings->SetResolution(Resolutions[Index]);
	}
}

void USettingsMenuWidget::HandleWindowModeChanged(UGDTOptionRow* Row)
{
	const int32 Index = Row->GetSelectedIndex();
	UUserSettingsSubsystem* Settings = GetUserSettings();
	if (Settings && Index >= 0)
	{
		Settings->SetWindowMode(static_cast<EWindowMode::Type>(Index));
	}
}

void USettingsMenuWidget::HandleVSyncChanged(UGDTOptionRow* Row)
{
	const int32 Index = Row->GetSelectedIndex();
	UUserSettingsSubsystem* Settings = GetUserSettings();
	if (Settings && Index >= 0)
	{
		Settings->SetVSyncEnabled(Index == 0);
	}
}

void USettingsMenuWidget::HandleQualityChanged(UGDTOptionRow* Row)
{
	const int32 Index = Row->GetSelectedIndex();
	UUserSettingsSubsystem* Settings = GetUserSettings();
	if (Settings && Index >= 0)
	{
		Settings->SetQualityLevel(Index);
	}
}

void USettingsMenuWidget::HandleAntiAliasingChanged(UGDTOptionRow* Row)
{
	const int32 Index = Row->GetSelectedIndex();
	UUserSettingsSubsystem* Settings = GetUserSettings();
	if (Settings && Index >= 0)
	{
		Settings->SetAntiAliasing(static_cast<EAntiAliasingMode>(Index));
	}
}

void USettingsMenuWidget::HandleGammaChanged(UGDTOptionRow* Row)
{
	if (UUserSettingsSubsystem* Settings = GetUserSettings())
	{
		Settings->SetGamma(Row->GetValue());
	}
}

void USettingsMenuWidget::HandleMusicVolumeChanged(UGDTOptionRow* Row)
{
	if (UUserSettingsSubsystem* Settings = GetUserSettings())
	{
		Settings->SetMusicVolume(Row->GetValue());
	}
}

void USettingsMenuWidget::HandleSfxVolumeChanged(UGDTOptionRow* Row)
{
	if (UUserSettingsSubsystem* Settings = GetUserSettings())
	{
		Settings->SetSfxVolume(Row->GetValue());
	}
}
