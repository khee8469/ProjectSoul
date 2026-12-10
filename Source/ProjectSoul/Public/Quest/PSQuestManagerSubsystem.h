#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PSQuestManagerSubsystem.generated.h"

class UPSQuestBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuestUpdated);

UCLASS()
class PROJECTSOUL_API UPSQuestManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UPSQuestManagerSubsystem();
	
	UFUNCTION()
	void QuestInit();

	void UpdateQuest();

private:
	void CreateQuest();

	UFUNCTION()
	void OnEnemyDied(AActor* DeadEnemy);

public:
	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FOnQuestUpdated OnQuestUpdated;

	UPROPERTY()
	TArray<UPSQuestBase*> ActiveQuests;

	UPROPERTY()
	TObjectPtr<UPSQuestBase> CheckQuest;

	TArray<UPSQuestBase*> QuestsToRemove;
	TArray<UPSQuestBase*> QuestsToAdd;

	bool bIsQuestInit;
};
