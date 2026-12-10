#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PSQuestManagerSubsystem.generated.h"

class UPSQuestBase;
struct FActorsInitializedParams;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuestUpdated);

UCLASS()
class PROJECTSOUL_API UPSQuestManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

	void StartQuests(const TArray<TSubclassOf<UPSQuestBase>>& QuestClasses);

	void ResetQuests();

	const TArray<UPSQuestBase*>& GetActiveQuests() const;

private:
	void GiveQuest(TSubclassOf<UPSQuestBase> QuestClass);

	bool HasQuest(TSubclassOf<UPSQuestBase> QuestClass) const;

	void StartTrackingQuest(UPSQuestBase* Quest, UWorld* World);

	void StopTrackingQuest(UPSQuestBase* Quest);

	void UpdateQuest();

	UFUNCTION()
	void OnQuestStateChanged(UPSQuestBase* Quest);

	void HandleWorldInitializedActors(const FActorsInitializedParams& Params);

	void HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	bool IsMyGameWorld(const UWorld* World) const;

public:
	UPROPERTY()
	FOnQuestUpdated OnQuestUpdated;

private:
	UPROPERTY()
	TArray<TObjectPtr<UPSQuestBase>> ActiveQuests;

	UPROPERTY()
	TArray<TSubclassOf<UPSQuestBase>> CompletedQuests;

	FDelegateHandle WorldInitHandle;
	FDelegateHandle WorldCleanupHandle;
};
