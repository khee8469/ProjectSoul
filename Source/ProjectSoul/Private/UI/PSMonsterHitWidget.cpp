#include "UI/PSMonsterHitWidget.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Animation/WidgetAnimation.h"

void UPSMonsterHitWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	TargetMonster = nullptr;
	bInUse = false;
}

void UPSMonsterHitWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 몬스터 위치를 매 프레임 따라가기
	if (TargetMonster.IsValid())
	{
		UpdateHitPosition();
	}
}

void UPSMonsterHitWidget::SetDamageText(int Damage)
{
	UTextBlock* TextBlock = Cast<UTextBlock>(DamageText);
	TextBlock->SetText(FText::FromString(FString::Printf(TEXT("%d"), Damage)));
}

void UPSMonsterHitWidget::UpdateHitPosition()
{
	if (!TargetMonster.IsValid())
	{
		return;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	FVector MonsterLocation = TargetMonster->GetActorLocation();
	FVector2D ScreenPosition;
	PC->ProjectWorldLocationToScreen(MonsterLocation, ScreenPosition);

	float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	ScreenPosition /= ViewportScale;

	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(HitCanvasPanel->Slot))
	{
		CanvasSlot->SetPosition(ScreenPosition);

		if (!IsInViewport())
		{
			AddToViewport();
		}
	}
}

void UPSMonsterHitWidget::ShowHitWidget(AActor* Monster, float Damage)
{
	bInUse = true;
	TargetMonster = Monster;
	SetDamageText(Damage);
	UpdateHitPosition();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (Anim_Hit)
	{
		PlayAnimation(Anim_Hit);
	}

	GetWorld()->GetTimerManager().SetTimer(
		HitEndTimer,
		this,
		&UPSMonsterHitWidget::HiddenHitWidget,
		0.5f
	);
}

void UPSMonsterHitWidget::HiddenHitWidget()
{
	// 제거하지 않고 숨기기
	SetVisibility(ESlateVisibility::Collapsed);
	TargetMonster = nullptr;
	bInUse = false;

	GetWorld()->GetTimerManager().ClearTimer(HitEndTimer);
}
