#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PSPlayerHUDWidget.generated.h"

class USizeBox;
class UProgressBar;
class UImage;
class UTextBlock;
class UVerticalBox;
class UCanvasPanel;
class UPSQuestTextWidget;
class UPSMonsterHitWidget;
class UPSQuestBase;
class APSCharacter;

UCLASS()
class PROJECTSOUL_API UPSPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void RefreshQuestUI();

protected:
	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 화면에 활성화 시 바인딩
	void BindGameEvents();

	void UnbindGameEvents();

	UFUNCTION()
	void OnEnemyHit(AActor* Enemy, float Damage);

	UFUNCTION()
	void OnEnemyDied(AActor* Enemy);

	UFUNCTION()
	void OnUpdateHPBar(float CurrentValue, float MaxValue);

	UFUNCTION()
	void OnUpdateMPBar(float CurrentValue, float MaxValue);

	UFUNCTION()
	void OnUpdateStaminaBar(float CurrentValue, float MaxValue);

	UFUNCTION()
	void ShowLockOnWidget(AActor* LockOnMonster);

	UFUNCTION()
	void ShowHitWidget(AActor* LockOnMonster, float Damage);

	UFUNCTION()
	void ShowBossStatusWidget(AActor* BossMonster, bool bIsAreaIn);

	void UpdateBossHPBar(AActor* Boss);

	UFUNCTION()
	void OnUpdatePotionCount(int32 CurrentPotionCount);

	void HiddenBossStatusWidget();

	void HiddenLockOnWidget();

	void UpdateLockOnPosition();

	APSCharacter* GetCharacter();

	// 히트위젯 풀에서 가져오기
	UPSMonsterHitWidget* GetHitWidgetFromPool();

	// 히트 위젯 풀에 추가
	UPSMonsterHitWidget* CreateHitWidget();

	void CreateQuestText(UPSQuestBase* Quest);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Widget Class")
	TSubclassOf<UUserWidget> MonsterHitWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Widget", meta = (ClampMin = "0"))
	int32 HitWidgetPoolSize = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Widget Class")
	TSubclassOf<UUserWidget> QuestTextWidgetClass;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> HitWidgetLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> HPBarContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> MPBarContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> StaminaBarContainer;


	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HPBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> MPBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> LockOnImage;


	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> BossStatsVerticalBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BossName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BossHPBar;


	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> HPBarBackImageContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> MPBarBackImageContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> StaminaBarBackImageContainer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> PotionImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PotionCountText;


	UPROPERTY()
	TMap<TObjectPtr<UPSQuestBase>, TObjectPtr<UPSQuestTextWidget>> QuestMap;

	// 히트 위젯 풀
	UPROPERTY()
	TArray<TObjectPtr<UPSMonsterHitWidget>> HitWidgetPool;

	// 해제용 참조
	TWeakObjectPtr<APSCharacter> BoundCharacter;
	TWeakObjectPtr<AActor> CurrentBoss;

	// 락온한 적이 죽어 사라지면 자동으로 무효가 되도록 약한 참조
	TWeakObjectPtr<AActor> LockOnTarget;

	float SizeBoxMultiplier;
	bool bLockOn;

	float CurrentHP;
	float DisplayHP;
	float LerpSpeed;

	float CurrentMP;
	float DisplayMP;
};
