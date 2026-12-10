#pragma once

#include "CoreMinimal.h"
#include "Quest/PSQuestBase.h"
#include "PSBossKillQuest.generated.h"

class UPSEnemyEventSubsystem;

UCLASS()
class PROJECTSOUL_API UPSBossKillQuest : public UPSQuestBase
{
	GENERATED_BODY()
	
public:
	virtual void StartTracking(UWorld* World) override;

	virtual void StopTracking() override;

	virtual FString QuestTextUpdate() override;

private:
	UFUNCTION()
	void HandleEnemyDied(AActor* DeadEnemy);

private:
	TWeakObjectPtr<UPSEnemyEventSubsystem> BoundEnemyEvents;
};
