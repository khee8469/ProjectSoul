#include "UI/PSUIManagerSubsystem.h"
#include "UI/PSPlayerHUDWidget.h"
#include "UI/PSGameOverWidget.h"
#include "Components/Button.h"
#include "Blueprint/UserWidget.h"
#include "Gameplay/PSGameModeBase.h"
#include "Gameplay/PSGameSettings.h"
#include "Kismet/GameplayStatics.h"

UPSUIManagerSubsystem::UPSUIManagerSubsystem()
{
	MainMenuWidgetClass = nullptr;
	MainMenuWidgetInstance = nullptr;
	PlayerHUDWidgetClass = nullptr;
	PlayerHUDWidgetInstance = nullptr;
	GameOverWidgetClass = nullptr;
	GameOverWidgetInstance = nullptr;
	LoadingWidgetClass = nullptr;
	LoadingWidgetInstance = nullptr;
}

void UPSUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 사용할 위젯은 Project Settings > Game > Project Soul에서 지정
	const UPSGameSettings* Settings = GetDefault<UPSGameSettings>();
	MainMenuWidgetClass = Settings->MainMenuWidgetClass.LoadSynchronous();
	PlayerHUDWidgetClass = Settings->PlayerHUDWidgetClass.LoadSynchronous();
	GameOverWidgetClass = Settings->GameOverWidgetClass.LoadSynchronous();
	LoadingWidgetClass = Settings->LoadingWidgetClass.LoadSynchronous();

	if (!MainMenuWidgetClass || !PlayerHUDWidgetClass || !GameOverWidgetClass || !LoadingWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("UIManager : Widget class is not set in Project Settings > Project Soul"));
	}
}

void UPSUIManagerSubsystem::ShowCurrentWidget()
{
	FString CurrentMapName = GetWorld()->GetMapName();
	if (CurrentMapName.Contains("MenuLevel"))
	{
		ShowMainMenuUI();
	}
	else 
	{
		ShowPlayerHUD();
		ShowLoadingUI();
	}
}

void UPSUIManagerSubsystem::ShowMainMenuUI()
{
	if (PlayerHUDWidgetInstance)
	{
		PlayerHUDWidgetInstance->RemoveFromParent();
	}

	if (GameOverWidgetInstance)
	{
		GameOverWidgetInstance->RemoveFromParent();
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();

	if (!MainMenuWidgetInstance)
	{
		MainMenuWidgetInstance = CreateWidget(PC, MainMenuWidgetClass);
	}

	if (MainMenuWidgetInstance)
	{
		MainMenuWidgetInstance->AddToViewport();
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeUIOnly());
	}
}

void UPSUIManagerSubsystem::ShowPlayerHUD()
{
	if (MainMenuWidgetInstance)
	{
		MainMenuWidgetInstance->RemoveFromParent();
	}

	if (GameOverWidgetInstance)
	{
		GameOverWidgetInstance->RemoveFromParent();
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();

	if (!PlayerHUDWidgetInstance)
	{
		PlayerHUDWidgetInstance = CreateWidget(PC, PlayerHUDWidgetClass);
	}

	if (PlayerHUDWidgetInstance)
	{
		PlayerHUDWidgetInstance->AddToViewport();
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void UPSUIManagerSubsystem::ShowGameOverUI()
{
	if (MainMenuWidgetInstance)
	{
		MainMenuWidgetInstance->RemoveFromParent();
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();

	if (!GameOverWidgetInstance)
	{
		GameOverWidgetInstance = CreateWidget(PC, GameOverWidgetClass);
	}

	if (GameOverWidgetInstance)
	{
		GameOverWidgetInstance->AddToViewport();
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeUIOnly());

		UPSGameOverWidget* GameOverWidget = Cast<UPSGameOverWidget>(GameOverWidgetInstance);
		if (GameOverWidget)
		{
			GameOverWidget->WidgetFadeIn();
		}
	}
}

void UPSUIManagerSubsystem::LevelLoading(FName LevelName)
{
	OpenLevelName = LevelName;
	UGameplayStatics::OpenLevel(GetWorld(), OpenLevelName);
}

void UPSUIManagerSubsystem::ShowLoadingUI()
{
	if (LoadingWidgetInstance == nullptr)
	{
		LoadingWidgetInstance = CreateWidget(GetGameInstance(), LoadingWidgetClass);
	}
	LoadingWidgetInstance->AddToViewport();

	FTimerHandle DelayOpenLevelTimer;
	GetWorld()->GetTimerManager().SetTimer(
		DelayOpenLevelTimer,
		[this]()
		{
			LoadingWidgetInstance->RemoveFromParent();
		},
		3.5f,
		false
	);
}
