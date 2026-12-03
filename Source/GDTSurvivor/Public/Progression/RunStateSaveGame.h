#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RunStateSaveGame.generated.h"

/**
 * The current run: the pilot's name. Read and written only through URunStateSubsystem.
 */
UCLASS()
class GDTSURVIVOR_API URunStateSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	FString PlayerName;
};
