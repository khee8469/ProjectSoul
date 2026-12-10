#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "PSQuestBase.generated.h"

class UPSQuestBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestStateChanged, UPSQuestBase*, Quest);

UCLASS(Blueprintable, Abstract)
class PROJECTSOUL_API UPSQuestBase : public UObject
{
	GENERATED_BODY()

public:
	UPSQuestBase();

	virtual void StartTracking(UWorld* World);

	virtual void StopTracking();

	virtual bool ClearCondition();

	virtual FText GetQuestText() const;

	const TArray<TSubclassOf<UPSQuestBase>>& GetNextQuests() const;

	bool IsTracking() const;

public:
	UPROPERTY()
	FOnQuestStateChanged OnStateChanged;

protected:
	void NotifyStateChanged();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	FText QuestText;

	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	TArray<TSubclassOf<UPSQuestBase>> NextQuests;

	bool bIsTracking;

	bool bIsClear;
};
