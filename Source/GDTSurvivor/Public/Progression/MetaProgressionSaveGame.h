#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Progression/GDTHangarState.h"
#include "MetaProgressionSaveGame.generated.h"

/**
 * Persistent meta progression: money, owned items and ships, their loadouts and the active ship.
 * Read and written only through UMetaProgressionSubsystem.
 */
UCLASS()
class GDTSURVIVOR_API UMetaProgressionSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	// Saves with another version are discarded (UMetaProgressionSubsystem::CurrentSaveVersion).
	UPROPERTY(SaveGame)
	int32 Version = 0;

	UPROPERTY(SaveGame)
	FGDTHangarState Hangar;
};
