#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GDTEnemySubsystem.generated.h"

class AGDTEnemy;

/** List of the living enemies of a world (for separation between enemies and the spawner's count). */
UCLASS()
class GDTSURVIVOR_API UGDTEnemySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterEnemy(AGDTEnemy* Enemy);
	void UnregisterEnemy(AGDTEnemy* Enemy);

	const TArray<TObjectPtr<AGDTEnemy>>& GetEnemies() const { return Enemies; }

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<AGDTEnemy>> Enemies;
};
