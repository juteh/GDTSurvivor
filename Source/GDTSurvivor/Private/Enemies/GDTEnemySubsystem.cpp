#include "Enemies/GDTEnemySubsystem.h"

#include "Enemies/GDTEnemy.h"

void UGDTEnemySubsystem::RegisterEnemy(AGDTEnemy* Enemy)
{
	Enemies.AddUnique(Enemy);
}

void UGDTEnemySubsystem::UnregisterEnemy(AGDTEnemy* Enemy)
{
	Enemies.RemoveSingleSwap(Enemy);
}
