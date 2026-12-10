#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PSTriggerActor.generated.h"

class UBoxComponent;

// 보스 전투 영역
// 플레이어와 보스가 모두 영역 안에 있으면 전투 시작, 둘 중 하나라도 나가면 전투 종료를 적 이벤트 Subsystem으로 알림
UCLASS()
class PROJECTSOUL_API APSTriggerActor : public AActor
{
	GENERATED_BODY()
	
public:	
	APSTriggerActor();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void TriggerOn(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex, 
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void TriggerOff(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);

	void RefreshEngagedBoss();

private:
	UPROPERTY(EditAnywhere, Category = "Tirgger")
	TObjectPtr<UBoxComponent> BossTrigger;

	TWeakObjectPtr<AActor> EngagedBoss;
};
