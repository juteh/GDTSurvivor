#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GDTUICondition.generated.h"

class UUserWidget;

/**
 * Decides whether a menu button is enabled (UGDTButton.EnabledCondition). Checked each time the button is
 * constructed. New conditions are new subclasses.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class GDTSURVIVOR_API UGDTUICondition : public UObject
{
	GENERATED_BODY()

public:
	virtual bool IsMet(const UUserWidget& Context) const PURE_VIRTUAL(UGDTUICondition::IsMet, return true;);
};

/** Met while a run is saved (the main menu's "Continue", the ship menu's "Start"). */
UCLASS(DisplayName = "Has Run")
class GDTSURVIVOR_API UGDTUICondition_HasRun : public UGDTUICondition
{
	GENERATED_BODY()

public:
	virtual bool IsMet(const UUserWidget& Context) const override;
};

/** Met while a run is saved and the active ship has at least one weapon (the ship menu's "Launch"). */
UCLASS(DisplayName = "Can Launch")
class GDTSURVIVOR_API UGDTUICondition_CanLaunch : public UGDTUICondition
{
	GENERATED_BODY()

public:
	virtual bool IsMet(const UUserWidget& Context) const override;
};
