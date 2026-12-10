#include "Gameplay/PSAudioManagerSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Gameplay/PSGameSettings.h"

UPSAudioManagerSubsystem::UPSAudioManagerSubsystem() :
	CurrentBGMComponent(nullptr)
{
	DefaultBGM = nullptr;
	BossBGM = nullptr;
	GameOverSFX = nullptr;
	GameClearSFX = nullptr;
	DefaultAttenuation = nullptr;
}

void UPSAudioManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 사용할 사운드는 Project Settings > Game > Project Soul에서 지정
	const UPSGameSettings* Settings = GetDefault<UPSGameSettings>();
	DefaultBGM = Settings->DefaultBGM.LoadSynchronous();
	BossBGM = Settings->BossBGM.LoadSynchronous();
	GameOverSFX = Settings->GameOverSFX.LoadSynchronous();
	GameClearSFX = Settings->GameClearSFX.LoadSynchronous();
	DefaultAttenuation = Settings->DefaultAttenuation.LoadSynchronous();

	if (!DefaultBGM || !BossBGM || !GameOverSFX || !GameClearSFX || !DefaultAttenuation)
	{
		UE_LOG(LogTemp, Error, TEXT("AudioManager : Sound is not set in Project Settings > Project Soul"));
	}

	if (DefaultBGM)
	{
		BGMMap.Add("Default", DefaultBGM);
	}

	if (BossBGM)
	{
		BGMMap.Add("Boss", BossBGM);
	}
}

void UPSAudioManagerSubsystem::PlaySFX(USoundBase* Sound, FVector Location, float Volume)
{
	if (!Sound)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		GetWorld(),
		Sound,
		Location,
		Volume,
		1.0f,
		0.0f,
		DefaultAttenuation ? DefaultAttenuation : nullptr
	);
}

void UPSAudioManagerSubsystem::PlaySFX2D(USoundBase* Sound, float Volume)
{
	if (!Sound)
	{
		return;
	}

	UGameplayStatics::PlaySound2D(GetWorld(), Sound, Volume);
}

void UPSAudioManagerSubsystem::PlayBGM(FName BGMKey, float FadeInTime)
{
	if (!BGMMap.Contains(BGMKey))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayBGM: '%s' key not found"), *BGMKey.ToString());
		return;
	}

	if (CurrentBGMComponent && CurrentBGMComponent->IsPlaying())
	{
		CurrentBGMComponent->FadeOut(FadeInTime, 0.0f);
	}

	CurrentBGMComponent = UGameplayStatics::SpawnSound2D(GetWorld(), BGMMap[BGMKey], 1.0f, 1.0f, 0.0f, nullptr, true);
	if (CurrentBGMComponent)
	{
		CurrentBGMComponent->FadeIn(FadeInTime, 1.0f);
	}
}

void UPSAudioManagerSubsystem::StopBGM(float FadeOutTime)
{
	if (CurrentBGMComponent && CurrentBGMComponent->IsPlaying())
	{
		CurrentBGMComponent->FadeOut(FadeOutTime, 0.0f);
	}
}

void UPSAudioManagerSubsystem::PlayGameOverSFX(float Volume)
{
	PlaySFX2D(GameOverSFX, Volume);
}

void UPSAudioManagerSubsystem::PlayGameClearSFX(float Volume)
{
	PlaySFX2D(GameClearSFX, Volume);

}