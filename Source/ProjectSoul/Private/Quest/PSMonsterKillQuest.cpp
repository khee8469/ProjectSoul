#include "Quest/PSMonsterKillQuest.h"
#include "Gameplay/PSGameStateBase.h"
#include "Gameplay/PSEnemyEventSubsystem.h"

void UPSMonsterKillQuest::StartTracking(UWorld* World)
{
	Super::StartTracking(World);

	if (UPSEnemyEventSubsystem* EnemyEvents = World ? World->GetSubsystem<UPSEnemyEventSubsystem>() : nullptr)
	{
		BoundEnemyEvents = EnemyEvents;
		EnemyEvents->OnEnemyDied.AddUniqueDynamic(this, &UPSMonsterKillQuest::HandleEnemyDied);
	}
}

void UPSMonsterKillQuest::StopTracking()
{
	if (UPSEnemyEventSubsystem* EnemyEvents = BoundEnemyEvents.Get())
	{
		EnemyEvents->OnEnemyDied.RemoveDynamic(this, &UPSMonsterKillQuest::HandleEnemyDied);
	}
	BoundEnemyEvents.Reset();

	Super::StopTracking();
}

void UPSMonsterKillQuest::HandleEnemyDied(AActor* DeadEnemy)
{
	NotifyStateChanged();
}

bool UPSMonsterKillQuest::ClearCondition()
{
	APSGameStateBase* GameStateBase = Cast<APSGameStateBase>(GetWorld()->GetGameState());
	if (GameStateBase)
	{
		if (GameStateBase->RemainingEnemies <= 0)
		{
			bIsClear = true;

			return true;
		}
	}
	return false;
}

FText UPSMonsterKillQuest::GetQuestText() const
{
	int32 Remaining = 0;
	if (const APSGameStateBase* GameStateBase = Cast<APSGameStateBase>(GetWorld()->GetGameState()))
	{
		Remaining = GameStateBase->RemainingEnemies;
	}

	FFormatNamedArguments Args;
	Args.Add(TEXT("Remaining"), Remaining);
	return FText::Format(QuestText, Args);
}
