#include "UI/PSGameOverWidget.h"
#include "UI/PSUIManagerSubsystem.h"
#include "Quest/PSQuestManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Animation/WidgetAnimation.h"
#include "Kismet/GameplayStatics.h"
#include "Gameplay/PSGameModeBase.h"
#include "Gameplay/PSGameStateBase.h"

void UPSGameOverWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	MainMenuButton->OnClicked.AddDynamic(this, &UPSGameOverWidget::MainMenuButtonClick);
	MainMenuButton->OnHovered.AddDynamic(this, &UPSGameOverWidget::MainMenuButtonHovered);
	MainMenuButton->OnUnhovered.AddDynamic(this, &UPSGameOverWidget::MainMenuButtonUnHovered);

	ReStartButton->OnClicked.AddDynamic(this, &UPSGameOverWidget::RestartButtonClick);
	ReStartButton->OnHovered.AddDynamic(this, &UPSGameOverWidget::RestartButtonHovered);
	ReStartButton->OnUnhovered.AddDynamic(this, &UPSGameOverWidget::RestartButtonUnHovered);
}

void UPSGameOverWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	MainMenuButtonText->SetColorAndOpacity(FColor::White);
	ReStartButtonText->SetColorAndOpacity(FColor::White);

	UpdateUI();
}

void UPSGameOverWidget::UpdateUI()
{
	APSGameStateBase* GameStateBase = Cast<APSGameStateBase>(GetWorld()->GetGameState());
	if (GameStateBase)
	{
		TotalScoreText->SetText(FText::FromString(FString::Printf(TEXT("TotalScore : %d"), GameStateBase->CurrentScore)));
	}

	if (APSGameStateBase* GameState = GetWorld()->GetGameState<APSGameStateBase>())
	{
		if (GameState->bIsGameClear) 
		{
			ClearOrDieText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			ClearOrDieText->SetText(FText::FromString(FString::Printf(TEXT("Game Clear"))));
		}
		else
		{
			ClearOrDieText->SetColorAndOpacity(FSlateColor(FLinearColor::Red));
			ClearOrDieText->SetText(FText::FromString(FString::Printf(TEXT("YOU DIED"))));
		}
	}
}

void UPSGameOverWidget::WidgetFadeIn()
{
	if (FadeInAnim)
	{
		PlayAnimation(FadeInAnim);
	}
	else
	{
		// 애니메이션 없으면 바로 버튼 표시
		MainMenuButton->SetVisibility(ESlateVisibility::Visible);
		ReStartButton->SetVisibility(ESlateVisibility::Visible);
	}
}

void UPSGameOverWidget::MainMenuButtonClick()
{
	GetGameInstance()->GetSubsystem<UPSQuestManagerSubsystem>()->ResetQuests();
	GetGameInstance()->GetSubsystem<UPSUIManagerSubsystem>()->OpenMainMenuLevel();
}

void UPSGameOverWidget::RestartButtonClick()
{
	GetGameInstance()->GetSubsystem<UPSQuestManagerSubsystem>()->ResetQuests();
	GetGameInstance()->GetSubsystem<UPSUIManagerSubsystem>()->RestartGameLevel();
}

void UPSGameOverWidget::MainMenuButtonHovered()
{
	MainMenuButtonText->SetColorAndOpacity(FColor::Yellow);
}

void UPSGameOverWidget::MainMenuButtonUnHovered()
{
	MainMenuButtonText->SetColorAndOpacity(FColor::White);
}

void UPSGameOverWidget::RestartButtonHovered()
{
	ReStartButtonText->SetColorAndOpacity(FColor::Yellow);
}

void UPSGameOverWidget::RestartButtonUnHovered()
{
	ReStartButtonText->SetColorAndOpacity(FColor::White);
}
