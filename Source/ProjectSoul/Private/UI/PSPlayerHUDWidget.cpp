#include "UI/PSPlayerHUDWidget.h"
#include "UI/PSMonsterHitWidget.h"
#include "UI/PSQuestTextWidget.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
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

	Super::NativeDestruct();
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

		// 타이머 정리
		World->GetTimerManager().ClearTimer(HPUpdateTimer);
		World->GetTimerManager().ClearTimer(MPUpdateTimer);
		World->GetTimerManager().ClearTimer(LockOnPositionHandle);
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

	if (GetWorld()->GetTimerManager().IsTimerActive(HPUpdateTimer))
	{
		GetWorld()->GetTimerManager().ClearTimer(HPUpdateTimer);
	}

	GetWorld()->GetTimerManager().SetTimer(
		HPUpdateTimer,
		[this]()
		{
			DisplayHP = FMath::FInterpTo(DisplayHP, CurrentHP, 0.02f, LerpSpeed);
			if (HPBar)
			{
				HPBar->SetPercent(DisplayHP);
			}

			if (FMath::IsNearlyEqual(DisplayHP, CurrentHP, 0.001f))
			{
				GetWorld()->GetTimerManager().ClearTimer(HPUpdateTimer);
			}
		},
		0.02f,
		true
	);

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

	if (GetWorld()->GetTimerManager().IsTimerActive(MPUpdateTimer))
	{
		GetWorld()->GetTimerManager().ClearTimer(MPUpdateTimer);
	}

	GetWorld()->GetTimerManager().SetTimer(
		MPUpdateTimer,
		[this]()
		{
			DisplayMP = FMath::FInterpTo(DisplayMP, CurrentMP, 0.02f, LerpSpeed);
			if (MPBar)
			{
				MPBar->SetPercent(DisplayMP);
			}

			if (FMath::IsNearlyEqual(DisplayMP, CurrentMP, 0.001f))
			{
				GetWorld()->GetTimerManager().ClearTimer(MPUpdateTimer);
			}
		},
		0.02f,
		true
	);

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

		GetWorld()->GetTimerManager().SetTimer(
			LockOnPositionHandle,
			this,
			&UPSPlayerHUDWidget::UpdateLockOnPosition,
			0.02f,
			true
		);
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
	GetWorld()->GetTimerManager().ClearTimer(LockOnPositionHandle);
	LockOnTarget = nullptr;
}


void UPSPlayerHUDWidget::ShowHitWidget(AActor* LockOnMonster, float Damage)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();

	UPSMonsterHitWidget* HitWidgetInstance = CreateWidget<UPSMonsterHitWidget>(PC, MonsterHitWidgetClass);
	HitWidgetInstance->ShowHitWidget(LockOnMonster, Damage);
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
	if (LockOnTarget)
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

	const TArray<UPSQuestBase*>& ActiveQuests = QuestManager->ActiveQuests;

	TSet<FName> ActiveQuestNames;
	for (UPSQuestBase* Quest : ActiveQuests)
	{
		if (IsValid(Quest))
		{
			ActiveQuestNames.Add(Quest->GetQuestName());
		}
	}

	// 끝난 퀘스트 텍스트 제거
	for (auto It = QuestMap.CreateIterator(); It; ++It)
	{
		if (!ActiveQuestNames.Contains(It.Key()))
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

		const FName QuestName = Quest->GetQuestName();
		if (!QuestMap.Contains(QuestName))
		{
			CreateQuestText(QuestName);
		}

		if (UPSQuestTextWidget* QuestTextWidget = QuestMap.FindRef(QuestName))
		{
			QuestTextWidget->SetQuestText(FText::FromString(Quest->QuestTextUpdate()));
		}
	}
}

void UPSPlayerHUDWidget::CreateQuestText(FName QuestName)
{
	if (UPSQuestTextWidget* QuestTextWidget = CreateWidget<UPSQuestTextWidget>(this, QuestTextWidgetClass))
	{
		if (QuestTextWidget)
		{
			UVerticalBox* QuestsBox = Cast<UVerticalBox>(GetWidgetFromName(TEXT("QuestBox")));
			if (QuestsBox)
			{
				QuestsBox->AddChild(QuestTextWidget);
				QuestMap.Add(QuestName, QuestTextWidget);
			}
		}
	}
}
