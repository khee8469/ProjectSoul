#include "UI/PSLoadingWidget.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"

void UPSLoadingWidget::SetProgress(float Progress)
{
	if (LoadingProgressBar)
	{
		LoadingProgressBar->SetPercent(FMath::Clamp(Progress, 0.f, 1.f));
	}
}

void UPSLoadingWidget::SetProgressVisible(bool bVisible)
{
	const ESlateVisibility NewVisibility = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;

	if (LoadingProgressBar)
	{
		LoadingProgressBar->SetVisibility(NewVisibility);
	}

	if (LoadingBarBackImage)
	{
		LoadingBarBackImage->SetVisibility(NewVisibility);
	}
}
