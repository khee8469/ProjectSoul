#include "Quest/PSQuestBase.h"

UPSQuestBase::UPSQuestBase()
{
	bIsTracking = false;
	bIsClear = false;
}

void UPSQuestBase::StartTracking(UWorld* World)
{
	bIsTracking = true;
}

void UPSQuestBase::StopTracking()
{
	bIsTracking = false;
}

void UPSQuestBase::NotifyStateChanged()
{
	OnStateChanged.Broadcast(this);
}

bool UPSQuestBase::ClearCondition()
{
	return bIsClear;
}

FText UPSQuestBase::GetQuestText() const
{
	return QuestText;
}

const TArray<TSubclassOf<UPSQuestBase>>& UPSQuestBase::GetNextQuests() const
{
	return NextQuests;
}

bool UPSQuestBase::IsTracking() const
{
	return bIsTracking;
}
