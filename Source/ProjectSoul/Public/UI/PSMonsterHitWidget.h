#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PSMonsterHitWidget.generated.h"

class UCanvasPanel;
class UTextBlock;
class UImage;
class UWidgetAnimation;

UCLASS()
class PROJECTSOUL_API UPSMonsterHitWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void ShowHitWidget(AActor* Monster, float Damage);

	// 풀에서 재사용 가능 여부
	bool IsInUse() const { return bInUse; }

	// 풀에 다시 넣기
	void HiddenHitWidget();

protected:
	virtual void NativeOnInitialized() override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
private:
	void SetDamageText(int Damage);
	void UpdateHitPosition();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> HitCanvasPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> HitMarkerImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DamageText;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Hit;

	// 몬스터가 사라지면 자동으로 제거되도록 약한 참조
	TWeakObjectPtr<AActor> TargetMonster;

	FTimerHandle HitEndTimer;
	bool bInUse;
};
