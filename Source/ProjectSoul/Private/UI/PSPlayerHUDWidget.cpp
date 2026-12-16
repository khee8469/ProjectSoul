#include "UI/PSPlayerHUDWidget.h"
#include "UI/PSMonsterHitWidget.h"
#include "UI/PSQuestTextWidget.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Character/PSCharacter.h"
#include "Enemy/PSEnemy.h"
#include "Gameplay/PSEnemyEventSubsystem.h"
#include "Gameplay/PSGameStateBase.h"
#include "Quest/PSQuestManagerSubsystem.h"
#include "Quest/PSQuestBase.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"

void UPSPlayerHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	LerpSpeed = 6.0f;
	SizeBoxMultiplier = 3.0f;
	HiddenBossStatusWidget();

	for (int32 i = 0; i < HitWidgetPoolSize; ++i)
	{
		CreateHitWidget();
	}
}

void UPSPlayerHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	LockOnTarget = nullptr;
	bLockOn = false;
	LockOnImage->SetVisibility(ESlateVisibility::Hidden);
	HiddenBossStatusWidget();

	BindGameEvents();
	RefreshQuestUI();
}

void UPSPlayerHUDWidget::NativeDestruct()
{
	UnbindGameEvents();

	for (UPSMonsterHitWidget* HitWidget : HitWidgetPool)
	{
		// 표시 중이던 위젯만 초기화
		if (HitWidget && HitWidget->IsInUse())
		{
			HitWidget->HiddenHitWidget();
		}
	}

	Super::NativeDestruct();
}

void UPSPlayerHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!FMath::IsNearlyEqual(DisplayHP, CurrentHP, 0.001f))
	{
		DisplayHP = FMath::FInterpTo(DisplayHP, CurrentHP, InDeltaTime, LerpSpeed);
		if (HPBar)
		{
			HPBar->SetPercent(DisplayHP);
		}
	}

	if (!FMath::IsNearlyEqual(DisplayMP, CurrentMP, 0.001f))
	{
		DisplayMP = FMath::FInterpTo(DisplayMP, CurrentMP, InDeltaTime, LerpSpeed);
		if (MPBar)
		{
			MPBar->SetPercent(DisplayMP);
		}
	}

	// 락온 중이면 표시 위치 갱신
	if (LockOnTarget.IsValid())
	{
		UpdateLockOnPosition();
	}
}

void UPSPlayerHUDWidget::BindGameEvents()
{
	if (APSCharacter* PSCharacter = GetCharacter())
	{
		BoundCharacter = PSCharacter;

		PSCharacter->OnHPChanged.AddUniqueDynamic(this, &UPSPlayerHUDWidget::OnUpdateHPBar);
		PSCharacter->OnMPChanged.AddUniqueDynamic(this, &UPSPlayerHUDWidget::OnUpdateMPBar);
		PSCharacter->OnStaminaChanged.AddUniqueDynamic(this, &UPSPlayerHUDWidget::OnUpdateStaminaBar);
		PSCharacter->OnEnemyTarget.AddUniqueDynamic(this, &UPSPlayerHUDWidget::ShowLockOnWidget);
		PSCharacter->OnPotionCountChanged.AddUniqueDynamic(this, &UPSPlayerHUDWidget::OnUpdatePotionCount);

		PotionCountText->SetText(FText::FromString(FString::Printf(TEXT("x%d"), PSCharacter->GetHealingPotionCount())));
		PotionImage->SetOpacity(1.0f);

		CurrentHP = PSCharacter->GetHealthPercent();
		DisplayHP = PSCharacter->GetHealthPercent();
	}

	// 각 몬스터에 구독하지 않고 Subsystem하나로 해결
	if (UPSEnemyEventSubsystem* EnemyEvents = GetWorld()->GetSubsystem<UPSEnemyEventSubsystem>())
	{
		EnemyEvents->OnEnemyHit.AddUniqueDynamic(this, &UPSPlayerHUDWidget::OnEnemyHit);
		EnemyEvents->OnEnemyDied.AddUniqueDynamic(this, &UPSPlayerHUDWidget::OnEnemyDied);
		EnemyEvents->OnBossEngaged.AddUniqueDynamic(this, &UPSPlayerHUDWidget::ShowBossStatusWidget);
	}

	if (UPSQuestManagerSubsystem* QuestManager = GetGameInstance()->GetSubsystem<UPSQuestManagerSubsystem>())
	{
		QuestManager->OnQuestUpdated.AddUniqueDynamic(this, &UPSPlayerHUDWidget::RefreshQuestUI);
	}

}

void UPSPlayerHUDWidget::UnbindGameEvents()
{
	if (APSCharacter* PSCharacter = BoundCharacter.Get())
	{
		PSCharacter->OnHPChanged.RemoveDynamic(this, &UPSPlayerHUDWidget::OnUpdateHPBar);
		PSCharacter->OnMPChanged.RemoveDynamic(this, &UPSPlayerHUDWidget::OnUpdateMPBar);
		PSCharacter->OnStaminaChanged.RemoveDynamic(this, &UPSPlayerHUDWidget::OnUpdateStaminaBar);
		PSCharacter->OnEnemyTarget.RemoveDynamic(this, &UPSPlayerHUDWidget::ShowLockOnWidget);
		PSCharacter->OnPotionCountChanged.RemoveDynamic(this, &UPSPlayerHUDWidget::OnUpdatePotionCount);
	}
	BoundCharacter.Reset();

	CurrentBoss.Reset();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UPSQuestManagerSubsystem* QuestManager = GameInstance->GetSubsystem<UPSQuestManagerSubsystem>())
		{
			QuestManager->OnQuestUpdated.RemoveDynamic(this, &UPSPlayerHUDWidget::RefreshQuestUI);
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (UPSEnemyEventSubsystem* EnemyEvents = World->GetSubsystem<UPSEnemyEventSubsystem>())
		{
			EnemyEvents->OnEnemyHit.RemoveDynamic(this, &UPSPlayerHUDWidget::OnEnemyHit);
			EnemyEvents->OnEnemyDied.RemoveDynamic(this, &UPSPlayerHUDWidget::OnEnemyDied);
			EnemyEvents->OnBossEngaged.RemoveDynamic(this, &UPSPlayerHUDWidget::ShowBossStatusWidget);
		}
	}
}

void UPSPlayerHUDWidget::OnEnemyHit(AActor* Enemy, float Damage)
{
	ShowHitWidget(Enemy, Damage);

	if (Enemy && Enemy == CurrentBoss.Get())
	{
		UpdateBossHPBar(Enemy);
	}
}

void UPSPlayerHUDWidget::OnEnemyDied(AActor* Enemy)
{
	// 보스가 죽으면 보스 HP 바 숨김
	if (Enemy && Enemy == CurrentBoss.Get())
	{
		HiddenBossStatusWidget();
	}
}

void UPSPlayerHUDWidget::OnUpdateHPBar(float CurrentValue, float MaxValue)
{
	CurrentHP = CurrentValue / MaxValue;

	if (HPBarContainer)
	{
		float NewWidth = MaxValue * SizeBoxMultiplier;
		HPBarContainer->SetWidthOverride(NewWidth);
	}

	if (HPBarBackImageContainer)
	{
		float NewWidth = MaxValue * SizeBoxMultiplier;
		HPBarBackImageContainer->SetWidthOverride(NewWidth + 10);
	}
}

void UPSPlayerHUDWidget::OnUpdateMPBar(float CurrentValue, float MaxValue)
{
	CurrentMP = CurrentValue / MaxValue;

	if (MPBarContainer)
	{
		float NewWidth = MaxValue * SizeBoxMultiplier;
		MPBarContainer->SetWidthOverride(NewWidth);
	}

	if (MPBarBackImageContainer)
	{
		float NewWidth = MaxValue * SizeBoxMultiplier;
		MPBarBackImageContainer->SetWidthOverride(NewWidth + 10);
	}
}

void UPSPlayerHUDWidget::OnUpdateStaminaBar(float CurrentValue, float MaxValue)
{
	if (StaminaBar)
	{
		StaminaBar->SetPercent(CurrentValue / MaxValue);
	}

	if (StaminaBarContainer)
	{
		float NewWidth = MaxValue * SizeBoxMultiplier;
		StaminaBarContainer->SetWidthOverride(NewWidth);
	}

	if (StaminaBarBackImageContainer)
	{
		float NewWidth = MaxValue * SizeBoxMultiplier;
		StaminaBarBackImageContainer->SetWidthOverride(NewWidth + 10);
	}
}

void UPSPlayerHUDWidget::ShowLockOnWidget(AActor* CurrentTarget)
{
	if (CurrentTarget)
	{
		bLockOn = true;
		LockOnTarget = CurrentTarget;
		LockOnImage->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		bLockOn = false;
		HiddenLockOnWidget();
	}
}

void UPSPlayerHUDWidget::HiddenLockOnWidget()
{
	LockOnImage->SetVisibility(ESlateVisibility::Hidden);
	LockOnTarget = nullptr;
}


void UPSPlayerHUDWidget::ShowHitWidget(AActor* LockOnMonster, float Damage)
{
	if (UPSMonsterHitWidget* HitWidget = GetHitWidgetFromPool())
	{
		HitWidget->ShowHitWidget(LockOnMonster, Damage);
	}
}

UPSMonsterHitWidget* UPSPlayerHUDWidget::GetHitWidgetFromPool()
{
	// 쉬고 있는 위젯 재사용
	for (UPSMonsterHitWidget* HitWidget : HitWidgetPool)
	{
		if (HitWidget && !HitWidget->IsInUse())
		{
			return HitWidget;
		}
	}

	// 모두 사용 중이면 새로 생성
	return CreateHitWidget();
}

UPSMonsterHitWidget* UPSPlayerHUDWidget::CreateHitWidget()
{
	if (!HitWidgetLayer || !MonsterHitWidgetClass)
	{
		return nullptr;
	}

	UPSMonsterHitWidget* NewHitWidget = CreateWidget<UPSMonsterHitWidget>(this, MonsterHitWidgetClass);
	if (!NewHitWidget)
	{
		return nullptr;
	}

	HitWidgetLayer->AddChildToCanvas(NewHitWidget);
	NewHitWidget->SetVisibility(ESlateVisibility::Collapsed);
	HitWidgetPool.Add(NewHitWidget);

	return NewHitWidget;
}

void UPSPlayerHUDWidget::ShowBossStatusWidget(AActor* BossMonster, bool bIsAreaIn)
{
	if (bIsAreaIn)
	{
		BossStatsVerticalBox->SetVisibility(ESlateVisibility::Visible);
		CurrentBoss = BossMonster;
		if (BossMonster)
		{
			BossName->SetText(FText::FromString(FString::Printf(TEXT("%s"), *BossMonster->GetName())));
			BossHPBar->SetPercent(1.0f);
		}
	}
	else if (!BossMonster || BossMonster == CurrentBoss.Get())
	{
		HiddenBossStatusWidget();
	}
}

void UPSPlayerHUDWidget::HiddenBossStatusWidget()
{
	BossStatsVerticalBox->SetVisibility(ESlateVisibility::Hidden);
	CurrentBoss.Reset();
}

void UPSPlayerHUDWidget::UpdateBossHPBar(AActor* Monster)
{
	APSEnemy* BossMonster = Cast<APSEnemy>(Monster);
	if (BossHPBar && BossMonster)
	{
		BossHPBar->SetPercent(BossMonster->GetEnemyStats().GetHealthPercent());
	}
}

void UPSPlayerHUDWidget::OnUpdatePotionCount(int32 CurrentPotionCount)
{
	PotionCountText->SetText(FText::FromString(FString::Printf(TEXT("x%d"), CurrentPotionCount)));

	if (CurrentPotionCount <= 0)
	{
		PotionImage->SetOpacity(0.4f);
	}
}

void UPSPlayerHUDWidget::UpdateLockOnPosition()
{
	if (LockOnTarget.IsValid())
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			FVector MonsterWorldLocation = LockOnTarget->GetActorLocation();
			FVector2D MonsterScreenLocation;
			PC->ProjectWorldLocationToScreen(MonsterWorldLocation, MonsterScreenLocation);

			float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
			MonsterScreenLocation /= ViewportScale;

			if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(LockOnImage->Slot))
			{
				CanvasSlot->SetPosition(MonsterScreenLocation);
			}
		}
	}
}

APSCharacter* UPSPlayerHUDWidget::GetCharacter()
{
	if (APlayerController* PlayerContrller = GetWorld()->GetFirstPlayerController())
	{
		if (APSCharacter* PSCharacter = Cast<APSCharacter>(PlayerContrller->GetPawn()))
		{
			return PSCharacter;
		}
	}

	return nullptr;
}

void UPSPlayerHUDWidget::RefreshQuestUI()
{
	UPSQuestManagerSubsystem* QuestManager = GetGameInstance()->GetSubsystem<UPSQuestManagerSubsystem>();
	if (!QuestManager)
	{
		return;
	}

	const TArray<UPSQuestBase*>& ActiveQuests = QuestManager->GetActiveQuests();

	// 끝난 퀘스트 텍스트 제거
	for (auto It = QuestMap.CreateIterator(); It; ++It)
	{
		if (!ActiveQuests.Contains(It.Key()))
		{
			if (IsValid(It.Value()))
			{
				It.Value()->RemoveFromParent();
			}
			It.RemoveCurrent();
		}
	}

	// 진행 중인 퀘스트 텍스트 갱신
	for (UPSQuestBase* Quest : ActiveQuests)
	{
		if (!IsValid(Quest))
		{
			continue;
		}

		if (!QuestMap.Contains(Quest))
		{
			CreateQuestText(Quest);
		}

		if (UPSQuestTextWidget* QuestTextWidget = QuestMap.FindRef(Quest))
		{
			QuestTextWidget->SetQuestText(Quest->GetQuestText());
		}
	}
}

void UPSPlayerHUDWidget::CreateQuestText(UPSQuestBase* Quest)
{
	if (UPSQuestTextWidget* QuestTextWidget = CreateWidget<UPSQuestTextWidget>(this, QuestTextWidgetClass))
	{
		if (QuestTextWidget)
		{
			UVerticalBox* QuestsBox = Cast<UVerticalBox>(GetWidgetFromName(TEXT("QuestBox")));
			if (QuestsBox)
			{
				QuestsBox->AddChild(QuestTextWidget);
				QuestMap.Add(Quest, QuestTextWidget);
			}
		}
	}
}
