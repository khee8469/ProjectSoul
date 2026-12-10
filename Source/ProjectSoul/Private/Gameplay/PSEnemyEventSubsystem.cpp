#include "Gameplay/PSEnemyEventSubsystem.h"

bool UPSEnemyEventSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPSEnemyEventSubsystem::BroadcastEnemyHit(AActor* Enemy, float Damage)
{
	OnEnemyHit.Broadcast(Enemy, Damage);
}

void UPSEnemyEventSubsystem::BroadcastEnemyDied(AActor* Enemy)
{
	OnEnemyDied.Broadcast(Enemy);
}

void UPSEnemyEventSubsystem::BroadcastBossEngaged(AActor* Boss, bool bEngaged)
{
	OnBossEngaged.Broadcast(Boss, bEngaged);
}
