#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PSEnemyEventSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnemyHitEvent, AActor*, Enemy, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyDiedEvent, AActor*, Enemy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossEngagedEvent, AActor*, Boss, bool, bEngaged);

UCLASS()
class PROJECTSOUL_API UPSEnemyEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void BroadcastEnemyHit(AActor* Enemy, float Damage);

	void BroadcastEnemyDied(AActor* Enemy);

	// 보스 전투 시작(true), 종료(false)
	void BroadcastBossEngaged(AActor* Boss, bool bEngaged);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

public:
	UPROPERTY(BlueprintAssignable, Category = "Enemy Event")
	FOnEnemyHitEvent OnEnemyHit;

	UPROPERTY(BlueprintAssignable, Category = "Enemy Event")
	FOnEnemyDiedEvent OnEnemyDied;

	UPROPERTY(BlueprintAssignable, Category = "Enemy Event")
	FOnBossEngagedEvent OnBossEngaged;
};
