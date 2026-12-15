#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PSLoadingWidget.generated.h"

class UProgressBar;
class UImage;

UCLASS()
class PROJECTSOUL_API UPSLoadingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetProgress(float Progress);

	void SetProgressVisible(bool bVisible);

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> LoadingProgressBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> LoadingBarBackImage;
};
