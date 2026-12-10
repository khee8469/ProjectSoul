#include "Quest/PSBossKillQuest.h"
#include "Enemy/PSBossEnemy.h"
#include "Gameplay/PSEnemyEventSubsystem.h"

void UPSBossKillQuest::StartTracking(UWorld* World)
{
	Super::StartTracking(World);

	if (UPSEnemyEventSubsystem* EnemyEvents = World ? World->GetSubsystem<UPSEnemyEventSubsystem>() : nullptr)
	{
		BoundEnemyEvents = EnemyEvents;
		EnemyEvents->OnEnemyDied.AddUniqueDynamic(this, &UPSBossKillQuest::HandleEnemyDied);
	}
}

void UPSBossKillQuest::StopTracking()
{
	if (UPSEnemyEventSubsystem* EnemyEvents = BoundEnemyEvents.Get())
	{
		EnemyEvents->OnEnemyDied.RemoveDynamic(this, &UPSBossKillQuest::HandleEnemyDied);
	}
	BoundEnemyEvents.Reset();

	Super::StopTracking();
}

void UPSBossKillQuest::HandleEnemyDied(AActor* DeadEnemy)
{
	if (Cast<APSBossEnemy>(DeadEnemy))
	{
		bIsClear = true;
		NotifyStateChanged();
	}
}

FString UPSBossKillQuest::QuestTextUpdate()
{
	return TEXT("Boss Kill");
}
