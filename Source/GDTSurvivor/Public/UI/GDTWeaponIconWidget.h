#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GDTWeaponIconWidget.generated.h"

class UGDTWeaponDefinition;
class UImage;
class UTextBlock;

/**
 * Parent class of WBP_WeaponIcon: one mounted weapon in the HUD's weapon row (icon and item level).
 * Created by UPlayerHUDWidget, one per weapon mount of the ship.
 */
UCLASS(Abstract)
class GDTSURVIVOR_API UGDTWeaponIconWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetWeapon(const UGDTWeaponDefinition* Weapon);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Weapon", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	// {0} = the item level.
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FText LevelFormat = NSLOCTEXT("GDTWeaponIcon", "LevelFormat", "L{0}");
};
