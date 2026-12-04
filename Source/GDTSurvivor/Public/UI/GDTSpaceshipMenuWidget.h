#pragma once

#include "CoreMinimal.h"
#include "UI/GDTMenuWidget.h"
#include "GDTSpaceshipMenuWidget.generated.h"

class UTextBlock;

/**
 * Parent class of WBP_SpaceshipMenu (the hangar): shows the pilot's name of the current run, the credits and the
 * number of owned items (UpgradesText).
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTSpaceshipMenuWidget : public UGDTMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_PlayerName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CreditsText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> UpgradesText;

	UPROPERTY(EditAnywhere, Category = "Hangar")
	FText CreditsFormat = NSLOCTEXT("GDTSpaceshipMenu", "Credits", "{0} CR");
};
