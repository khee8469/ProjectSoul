#pragma once

#include "CoreMinimal.h"
#include "Quest/PSQuestBase.h"
#include "PSMonsterKillQuest.generated.h"

class UPSEnemyEventSubsystem;

UCLASS()
class PROJECTSOUL_API UPSMonsterKillQuest : public UPSQuestBase
{
	GENERATED_BODY()
	
public:
	virtual void StartTracking(UWorld* World) override;

	virtual void StopTracking() override;

	virtual bool ClearCondition() override;

	virtual FText GetQuestText() const override;

private:
	UFUNCTION()
	void HandleEnemyDied(AActor* DeadEnemy);

private:
	TWeakObjectPtr<UPSEnemyEventSubsystem> BoundEnemyEvents;
};
