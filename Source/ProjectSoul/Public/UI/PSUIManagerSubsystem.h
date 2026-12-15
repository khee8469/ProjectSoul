#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PSUIManagerSubsystem.generated.h"

class UPSPlayerHUDWidget;
class UPSLoadingWidget;

UCLASS()
class PROJECTSOUL_API UPSUIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UPSUIManagerSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

	UFUNCTION()
	void ShowCurrentWidget();

	void ShowGameOverUI();

	void OpenGameLevel();

	void OpenMainMenuLevel();

	void RestartGameLevel();

private:
	void OpenLevelAsync(const TSoftObjectPtr<UWorld>& Level, const TCHAR* SettingName);

	void OpenLevelWithMoviePlayer(const TSoftObjectPtr<UWorld>& Level, const TCHAR* SettingName);

	void ShowMainMenuUI();

	void ShowPlayerHUD();

	void ShowLoadingUI();

	void HideLoadingUI();

	UPSLoadingWidget* GetLoadingWidget();

	void HandleLevelLoadProgress(EAsyncLoadingProgress Progress);

	void HandleLevelPackageLoaded(const FName& PackageName, UPackage* LoadedPackage, EAsyncLoadingResult::Type Result);

	void HandlePostLoadMap(UWorld* LoadedWorld);

	void CheckLoadingFinished();

private:
	UPROPERTY()
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> MainMenuWidgetInstance;


	UPROPERTY()
	TSubclassOf<UUserWidget> PlayerHUDWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PlayerHUDWidgetInstance;
	

	UPROPERTY()
	TSubclassOf<UUserWidget> GameOverWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> GameOverWidgetInstance;


	UPROPERTY()
	TSubclassOf<UUserWidget> LoadingWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> LoadingWidgetInstance;


	// 레벨 전환 전까지 GC되지 않도록 잡아 두는 미리 불러온 월드
	// (패키지만 잡으면 안의 월드는 GC됨)
	UPROPERTY()
	TObjectPtr<UWorld> PreloadedWorld;

	FName PendingLevelName;

	bool bIsLevelLoading;

	FTimerHandle LoadingCheckTimer;

	float LoadingShownTime;
};
