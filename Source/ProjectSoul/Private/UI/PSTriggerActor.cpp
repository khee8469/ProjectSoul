#include "UI/PSTriggerActor.h"
#include "Character/PSCharacter.h"
#include "Enemy/PSBossEnemy.h"
#include "Gameplay/PSEnemyEventSubsystem.h"
#include "Components/BoxComponent.h"

APSTriggerActor::APSTriggerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	BossTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("BossTrigger"));
	SetRootComponent(BossTrigger);

	BossTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BossTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	BossTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void APSTriggerActor::BeginPlay()
{
	Super::BeginPlay();

	BossTrigger->OnComponentBeginOverlap.AddDynamic(this, &APSTriggerActor::TriggerOn);
	BossTrigger->OnComponentEndOverlap.AddDynamic(this, &APSTriggerActor::TriggerOff);
}

void APSTriggerActor::TriggerOn(
	UPrimitiveComponent* OverlappedComponent, 
	AActor* OtherActor,
    UPrimitiveComponent* OtherComp, 
	int32 OtherBodyIndex, 
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	RefreshEngagedBoss();
}

void APSTriggerActor::TriggerOff(
	UPrimitiveComponent* OverlappedComponent, 
	AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, 
	int32 OtherBodyIndex
)
{
	RefreshEngagedBoss();
}

void APSTriggerActor::RefreshEngagedBoss()
{
	TArray<AActor*> Players;
	BossTrigger->GetOverlappingActors(Players, APSCharacter::StaticClass());

	TArray<AActor*> Bosses;
	BossTrigger->GetOverlappingActors(Bosses, APSBossEnemy::StaticClass());

	AActor* NewBoss = (Players.Num() > 0 && Bosses.Num() > 0) ? Bosses[0] : nullptr;
	if (NewBoss == EngagedBoss.Get()) // 이미 참조 중이면 종료
	{
		return;
	}

	UPSEnemyEventSubsystem* EnemyEvents = GetWorld()->GetSubsystem<UPSEnemyEventSubsystem>();

	if (AActor* PrevBoss = EngagedBoss.Get())
	{
		if (EnemyEvents)
		{
			EnemyEvents->BroadcastBossEngaged(PrevBoss, false);
		}
	}

	EngagedBoss = NewBoss;

	if (NewBoss && EnemyEvents)
	{
		EnemyEvents->BroadcastBossEngaged(NewBoss, true);
	}
}
