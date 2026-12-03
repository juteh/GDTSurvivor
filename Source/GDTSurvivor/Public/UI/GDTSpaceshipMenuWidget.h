#pragma once

#include "CoreMinimal.h"
#include "UI/GDTMenuWidget.h"
#include "GDTSpaceshipMenuWidget.generated.h"

class UTextBlock;

/** Parent class of WBP_SpaceshipMenu (the pilot menu): shows the pilot's name of the current run. */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTSpaceshipMenuWidget : public UGDTMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_PlayerName;
};
