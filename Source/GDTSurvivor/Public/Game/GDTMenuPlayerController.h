#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GDTMenuPlayerController.generated.h"

class UUserWidget;

/**
 * Player controller of the menu maps (main menu, ship menu). Opens the menu of its map when it begins play:
 * the map's GameMode picks the controller, the controller's Blueprint subclass picks the widget
 * (PC_Player → WBP_MainMenuStack, PC_ShipMenu → WBP_SpaceshipMenuStack).
 * Shows one menu screen at a time; buttons switch it with the "Switch Screen" action (SwitchMenuWidget).
 * See Docs/Architecture.md, section 2.
 */
UCLASS()
class GDTSURVIVOR_API AGDTMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	// Replaces the current menu screen with a new one of WidgetClass.
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void SwitchMenuWidget(TSubclassOf<UUserWidget> WidgetClass);

	UFUNCTION(BlueprintPure, Category = "Menu")
	UUserWidget* GetMenuWidget() const { return MenuWidget; }

protected:
	virtual void BeginPlay() override;

	// Root widget of this map's menu, usually a CommonUI menu stack.
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSubclassOf<UUserWidget> MenuWidgetClass;

private:
	void ShowMenuWidget(TSubclassOf<UUserWidget> WidgetClass);

	UPROPERTY()
	TObjectPtr<UUserWidget> MenuWidget;
};
