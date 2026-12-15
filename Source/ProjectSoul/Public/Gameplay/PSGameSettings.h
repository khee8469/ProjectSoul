#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PSGameSettings.generated.h"

class UUserWidget;
class USoundBase;
class USoundAttenuation;
class UWorld;

// Project Settings > Game > Project Soul에서 세팅, Config/DefaultGame.ini에 저장 
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Project Soul"))
class PROJECTSOUL_API UPSGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	TSoftObjectPtr<UWorld> MainMenuLevel;

	UPROPERTY(Config, EditAnywhere, Category = "Level")
	TSoftObjectPtr<UWorld> GameStartLevel;

	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<UUserWidget> MainMenuWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<UUserWidget> PlayerHUDWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<UUserWidget> GameOverWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftClassPtr<UUserWidget> LoadingWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundBase> DefaultBGM;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundBase> BossBGM;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundBase> GameOverSFX;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundBase> GameClearSFX;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundAttenuation> DefaultAttenuation;
};
