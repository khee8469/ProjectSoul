#include "Quest/PSQuestManagerSubsystem.h"
#include "Quest/PSQuestBase.h"
#include "Engine/World.h"

void UPSQuestManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 레벨이 전환될 때 진행중인 퀘스트 목록을 EnemyManager에게 알려주기 위해
    WorldInitHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UPSQuestManagerSubsystem::HandleWorldInitializedActors);
    WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &UPSQuestManagerSubsystem::HandleWorldCleanup);
}

void UPSQuestManagerSubsystem::Deinitialize()
{
    FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitHandle);
    FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);

    for (UPSQuestBase* Quest : ActiveQuests)
    {
        StopTrackingQuest(Quest);
    }
    ActiveQuests.Empty();

    Super::Deinitialize();
}

void UPSQuestManagerSubsystem::StartQuests(const TArray<TSubclassOf<UPSQuestBase>>& QuestClasses)
{
    for (const TSubclassOf<UPSQuestBase>& QuestClass : QuestClasses)
    {
        GiveQuest(QuestClass);
    }

    OnQuestUpdated.Broadcast();
}

void UPSQuestManagerSubsystem::ResetQuests()
{
    for (UPSQuestBase* Quest : ActiveQuests)
    {
        StopTrackingQuest(Quest);
    }
    ActiveQuests.Empty();
    CompletedQuests.Empty();

    OnQuestUpdated.Broadcast();
}

const TArray<UPSQuestBase*>& UPSQuestManagerSubsystem::GetActiveQuests() const
{
    return ObjectPtrDecay(ActiveQuests);
}

void UPSQuestManagerSubsystem::GiveQuest(TSubclassOf<UPSQuestBase> QuestClass)
{
    if (!QuestClass || HasQuest(QuestClass))
    {
        return;
    }

    UPSQuestBase* Quest = NewObject<UPSQuestBase>(GetGameInstance(), QuestClass);
    ActiveQuests.Add(Quest);
    StartTrackingQuest(Quest, GetGameInstance()->GetWorld());
}

bool UPSQuestManagerSubsystem::HasQuest(TSubclassOf<UPSQuestBase> QuestClass) const
{
    if (CompletedQuests.Contains(QuestClass))
    {
        return true;
    }

    for (const UPSQuestBase* Quest : ActiveQuests)
    {
        if (Quest && Quest->GetClass() == QuestClass)
        {
            return true;
        }
    }
    return false;
}

void UPSQuestManagerSubsystem::StartTrackingQuest(UPSQuestBase* Quest, UWorld* World)
{
    if (!IsValid(Quest) || !IsMyGameWorld(World) || Quest->IsTracking())
    {
        return;
    }

    Quest->OnStateChanged.AddUniqueDynamic(this, &UPSQuestManagerSubsystem::OnQuestStateChanged);
    Quest->StartTracking(World);
}

void UPSQuestManagerSubsystem::StopTrackingQuest(UPSQuestBase* Quest)
{
    if (!IsValid(Quest))
    {
        return;
    }

    Quest->OnStateChanged.RemoveDynamic(this, &UPSQuestManagerSubsystem::OnQuestStateChanged);
    Quest->StopTracking();
}

void UPSQuestManagerSubsystem::OnQuestStateChanged(UPSQuestBase* Quest)
{
    UpdateQuest();
}

void UPSQuestManagerSubsystem::UpdateQuest()
{
    TArray<UPSQuestBase*> ClearedQuests;
    for (UPSQuestBase* Quest : ActiveQuests)
    {
        if (IsValid(Quest) && Quest->ClearCondition())
        {
            ClearedQuests.Add(Quest);
        }
    }

    for (UPSQuestBase* Quest : ClearedQuests)
    {
        StopTrackingQuest(Quest);
        ActiveQuests.Remove(Quest);
        CompletedQuests.AddUnique(Quest->GetClass());
    }

    // 완료된 퀘스트의 연계 퀘스트 지급
    for (UPSQuestBase* Quest : ClearedQuests)
    {
        for (const TSubclassOf<UPSQuestBase>& NextQuestClass : Quest->GetNextQuests())
        {
            GiveQuest(NextQuestClass);
        }
    }

    OnQuestUpdated.Broadcast();
}

void UPSQuestManagerSubsystem::HandleWorldInitializedActors(const FActorsInitializedParams& Params)
{
    // 레벨 전환 후 진행 중인 퀘스트 추적 재개
    if (!IsMyGameWorld(Params.World))
    {
        return;
    }

    for (UPSQuestBase* Quest : ActiveQuests)
    {
        StartTrackingQuest(Quest, Params.World);
    }
}

void UPSQuestManagerSubsystem::HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
    // 월드 종료 전 퀘스트 추적 해제
    if (!IsMyGameWorld(World))
    {
        return;
    }

    for (UPSQuestBase* Quest : ActiveQuests)
    {
        StopTrackingQuest(Quest);
    }
}

bool UPSQuestManagerSubsystem::IsMyGameWorld(const UWorld* World) const
{
    return World && World->IsGameWorld() && World->GetGameInstance() == GetGameInstance();
}
