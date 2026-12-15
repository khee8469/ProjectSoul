#include "UI/PSUIManagerSubsystem.h"
#include "UI/PSPlayerHUDWidget.h"
#include "UI/PSGameOverWidget.h"
#include "UI/PSLoadingWidget.h"
#include "Components/Button.h"
#include "Blueprint/UserWidget.h"
#include "Gameplay/PSGameModeBase.h"
#include "Gameplay/PSGameSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Async/Async.h"
#include "ContentStreaming.h"
#include "MoviePlayer.h"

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
	PreloadedWorld = nullptr;
	bIsLevelLoading = false;
	LoadingShownTime = 0.f;
}

void UPSUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Project Settings > Game > Project Soul에서 지정
	const UPSGameSettings* Settings = GetDefault<UPSGameSettings>();
	MainMenuWidgetClass = Settings->MainMenuWidgetClass.LoadSynchronous();
	PlayerHUDWidgetClass = Settings->PlayerHUDWidgetClass.LoadSynchronous();
	GameOverWidgetClass = Settings->GameOverWidgetClass.LoadSynchronous();
	LoadingWidgetClass = Settings->LoadingWidgetClass.LoadSynchronous();

	if (!MainMenuWidgetClass || !PlayerHUDWidgetClass || !GameOverWidgetClass || !LoadingWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("UPSUIManagerSubsystem::Initialize : Widget class is not set in Project Settings"));
	}

	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UPSUIManagerSubsystem::HandlePostLoadMap);
}

void UPSUIManagerSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	Super::Deinitialize();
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
		// 레벨 로딩이 완료 된 후 UI 키기
		ShowPlayerHUD();

		// 텍스처 로딩이 끝날 때 까지 로딩 UI 활성화
		ShowLoadingUI();
		if (UPSLoadingWidget* LoadingWidget = GetLoadingWidget())
		{
			LoadingWidget->SetProgressVisible(true);
			LoadingWidget->SetProgress(1.f);
		}
		LoadingShownTime = GetWorld()->GetTimeSeconds();
		GetWorld()->GetTimerManager().SetTimer(LoadingCheckTimer, this, &UPSUIManagerSubsystem::CheckLoadingFinished, 0.1f, true);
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

void UPSUIManagerSubsystem::OpenGameLevel()
{
	OpenLevelAsync(GetDefault<UPSGameSettings>()->GameStartLevel, TEXT("GameStartLevel"));
}

void UPSUIManagerSubsystem::OpenMainMenuLevel()
{
	OpenLevelAsync(GetDefault<UPSGameSettings>()->MainMenuLevel, TEXT("MainMenuLevel"));
}

void UPSUIManagerSubsystem::RestartGameLevel()
{
	OpenLevelWithMoviePlayer(GetDefault<UPSGameSettings>()->GameStartLevel, TEXT("GameStartLevel"));
}

void UPSUIManagerSubsystem::OpenLevelAsync(const TSoftObjectPtr<UWorld>& Level, const TCHAR* SettingName)
{
	if (bIsLevelLoading)
	{
		return;
	}

	if (Level.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("UPSUIManagerSubsystem::OpenLevelAsync : %s is not set in Project Settings"), SettingName);
		return;
	}

	bIsLevelLoading = true;
	PendingLevelName = FName(*Level.GetLongPackageName());

	ShowLoadingUI();
	if (UPSLoadingWidget* LoadingWidget = GetLoadingWidget())
	{
		LoadingWidget->SetProgressVisible(true);
		LoadingWidget->SetProgress(0.f);
	}

	// 로딩이 끝났을 때
	FLoadPackageAsyncOptionalParams Params;
	Params.CompletionDelegate = MakeUnique<FLoadPackageAsyncDelegate>(
		FLoadPackageAsyncDelegate::CreateUObject(this, &UPSUIManagerSubsystem::HandleLevelPackageLoaded));

	// 람다에 전달용
	TWeakObjectPtr<UPSUIManagerSubsystem> WeakThis(this);
	Params.ProgressDelegate = MakeUnique<FLoadPackageAsyncProgressDelegate>(
		FLoadPackageAsyncProgressDelegate::CreateLambda([WeakThis](const FLoadPackageAsyncProgressParams& ProgressParams)
		{
			// 로딩 스레드에서 진행
			const EAsyncLoadingProgress Progress = ProgressParams.ProgressType;	
			AsyncTask(ENamedThreads::GameThread, [WeakThis, Progress]()
			{
				// 게임 스레드에서 진행
				if (WeakThis.IsValid())
				{
					WeakThis->HandleLevelLoadProgress(Progress);
				}
			});
		}));

	// 레벨을 비동기로 로딩
	LoadPackageAsync(PendingLevelName.ToString(), MoveTemp(Params));
}

void UPSUIManagerSubsystem::OpenLevelWithMoviePlayer(const TSoftObjectPtr<UWorld>& Level, const TCHAR* SettingName)
{
	if (Level.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("UPSUIManagerSubsystem::OpenLevelWithMoviePlayer : %s is not set in Project Settings"), SettingName);
		return;
	}
	
	UPSLoadingWidget* LoadingWidget = GetLoadingWidget();
	//  MoviePlayer 사용 가능 여부
	if (IsMoviePlayerEnabled() && LoadingWidget)
	{
		// MoviePlayer에서 사용하기 위해 뷰포트에서 떼기
		HideLoadingUI();
		LoadingWidget->SetProgressVisible(false);

		// MoviePlayer 로딩 화면의 설정 구조체
		FLoadingScreenAttributes LoadingScreen;
		LoadingScreen.WidgetLoadingScreen = LoadingWidget->TakeWidget();
		LoadingScreen.bAutoCompleteWhenLoadingCompletes = true;
		LoadingScreen.MinimumLoadingScreenDisplayTime = 0.5f;
		GetMoviePlayer()->SetupLoadingScreen(LoadingScreen);
	}

	UGameplayStatics::OpenLevel(GetWorld(), FName(*Level.GetLongPackageName()));
}

void UPSUIManagerSubsystem::HandleLevelLoadProgress(EAsyncLoadingProgress Progress)
{
	float TargetProgress = 0.f;
	switch (Progress)
	{
	case EAsyncLoadingProgress::Started:		TargetProgress = 0.1f; break;
	case EAsyncLoadingProgress::Read:			TargetProgress = 0.4f; break;
	case EAsyncLoadingProgress::Serialized:		TargetProgress = 0.7f; break;
	case EAsyncLoadingProgress::FullyLoaded:	TargetProgress = 0.9f; break;
	default: return;
	}

	if (UPSLoadingWidget* LoadingWidget = GetLoadingWidget())
	{
		LoadingWidget->SetProgress(TargetProgress);
	}
}

void UPSUIManagerSubsystem::HandleLevelPackageLoaded(const FName& PackageName, UPackage* LoadedPackage, EAsyncLoadingResult::Type Result)
{
	// 게임 창이 닫힌 경우
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (Result == EAsyncLoadingResult::Succeeded && LoadedPackage)
	{
		// OpenLevel로 GC가 호출될때 사라지지 않도록 해당 패키지의 월드 오브젝트 캐싱
		PreloadedWorld = UWorld::FindWorldInPackage(LoadedPackage);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UPSUIManagerSubsystem::HandleLevelPackageLoaded : Failed to preload %s"), *PackageName.ToString());
	}

	if (UPSLoadingWidget* LoadingWidget = GetLoadingWidget())
	{
		LoadingWidget->SetProgress(1.f);
	}

	// 다음 프레임에 로드된 레벨로 이동
	TWeakObjectPtr<UPSUIManagerSubsystem> WeakThis(this);
	World->GetTimerManager().SetTimerForNextTick([WeakThis]()
	{
		if (WeakThis.IsValid())
		{
			UGameplayStatics::OpenLevel(WeakThis->GetWorld(), WeakThis->PendingLevelName);
		}
	});
}

void UPSUIManagerSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	PreloadedWorld = nullptr;
	PendingLevelName = NAME_None;
	bIsLevelLoading = false;
}

void UPSUIManagerSubsystem::CheckLoadingFinished()
{
	const float MinDisplayTime = 0.5f;
	const float MaxDisplayTime = 5.f;

	const float ShownTime = GetWorld()->GetTimeSeconds() - LoadingShownTime;
	const bool bStreamingDone = IStreamingManager::Get().GetNumWantingResources() == 0;

	if ((ShownTime >= MinDisplayTime && bStreamingDone) || ShownTime >= MaxDisplayTime)
	{
		GetWorld()->GetTimerManager().ClearTimer(LoadingCheckTimer);
		HideLoadingUI();
	}
}

void UPSUIManagerSubsystem::ShowLoadingUI()
{
	if (!LoadingWidgetInstance)
	{
		LoadingWidgetInstance = CreateWidget(GetGameInstance(), LoadingWidgetClass);
	}

	if (LoadingWidgetInstance && !LoadingWidgetInstance->IsInViewport())
	{
		// HUD 위에 그려지기
		LoadingWidgetInstance->AddToViewport(100);
	}
}

void UPSUIManagerSubsystem::HideLoadingUI()
{
	if (LoadingWidgetInstance)
	{
		LoadingWidgetInstance->RemoveFromParent();
	}
}

UPSLoadingWidget* UPSUIManagerSubsystem::GetLoadingWidget()
{
	if (!LoadingWidgetInstance)
	{
		LoadingWidgetInstance = CreateWidget(GetGameInstance(), LoadingWidgetClass);
	}

	return Cast<UPSLoadingWidget>(LoadingWidgetInstance);
}
