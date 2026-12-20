// Copyright Epic Games, Inc. All Rights Reserved.

#include "WorldSwapGameMode.h"
#include "WorldSwap.h"
#include "WorldSwapGameInstance.h"
#include "TimerObject.h"
#include "LevelEndpoint.h"
#include "LevelCollectable.h"
#include "GameStateSubSystem.h"
#include "Kismet/GameplayStatics.h"

AWorldSwapGameMode::AWorldSwapGameMode()
{
	// stub
}

void AWorldSwapGameMode::HandlePlayerDeath()
{
	SubtractFromLivesCount();
	if (UWorldSwapGameInstance* GI = GetWSGI()) {
		if (GI->GetLivesCount() <= 0)
		{
			GameOver();
		}
		else
		{
			RestartGame(ERestartReason::PlayerDeath);
		}
	}
}

void AWorldSwapGameMode::AddToLivesCount()
{
	if (UWorldSwapGameInstance* GI = GetWSGI()) {
		GI->AddToLivesCount();
	}
}

void AWorldSwapGameMode::SubtractFromLivesCount()
{
	if (UWorldSwapGameInstance* GI = GetWSGI()) {
		GI->SubtractFromLivesCount();
	}
}

int32 AWorldSwapGameMode::GetLivesCount() const
{
	if (UWorldSwapGameInstance* GI = GetWSGI()) {
		return GI->GetLivesCount();
	}

	return 0;
}

void AWorldSwapGameMode::SetWorldSwapState(int32 swapState)
{
	if (WorldSwapState == swapState) {
		return;
	}

	WorldSwapState = swapState;
	OnWorldSwapStateChanged.Broadcast(swapState);

	ResetWorldSwapTimer();
}

int32 AWorldSwapGameMode::GetWorldSwapState() const
{
	return WorldSwapState;
}

void AWorldSwapGameMode::StartGame()
{
	if (TimerRef.IsValid())
	{
		TimerRef->StartTimer();
	}

	ScheduleNextWorldSwap();

	if (UWorldSwapGameInstance* GI = GetWSGI()){ 
		GI->SetLivesCount(StartingLives); // Reset lives ONLY here
		if (UGameStateSubSystem* SM = GetGameStateSM())
		{
			SM->SetGameState(EGameState::Gameplay);
		}
	}
}

void AWorldSwapGameMode::PauseGame()
{
	if (TimerRef.IsValid())
	{
		TimerRef->PauseTimer();
	}

	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().PauseTimer(
			WorldSwapTimerHandle);

		if (UGameStateSubSystem* SM = GetGameStateSM())
		{
			SM->SetGameState(EGameState::Pause);
		}
	}
}

void AWorldSwapGameMode::ResumeGame()
{
	if (TimerRef.IsValid())
	{
		TimerRef->UnpauseTimer();
	}

	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().UnPauseTimer(
			WorldSwapTimerHandle);
		if (UGameStateSubSystem* SM = GetGameStateSM())
		{
			SM->SetGameState(EGameState::Gameplay);
		}
	}
}

void AWorldSwapGameMode::ReturnToMainMenu()
{
	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().ClearTimer(
			WorldSwapTimerHandle);

		if (UWorldSwapGameInstance* GI = GetWSGI()) {
			GI->LoadMainMenu();
		}
	}
}

void AWorldSwapGameMode::GameOver()
{
	if (UGameStateSubSystem* SM = GetGameStateSM())
	{
		SM->SetGameState(EGameState::GameOver);
	}
	
	if (TimerRef.IsValid())
	{
		TimerRef->ResetTimer();
	}

	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().ClearTimer(
			WorldSwapTimerHandle);
	}
}

void AWorldSwapGameMode::LevelComplete()
{
	if (TimerRef.IsValid())
	{
		TimerRef->ResetTimer();
	}

	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().ClearTimer(
			WorldSwapTimerHandle);
	}

	if (UGameStateSubSystem* SM = GetGameStateSM())
	{
		SM->SetGameState(EGameState::LevelComplete);
	}
}

void AWorldSwapGameMode::RestartGame(ERestartReason RestartReason)
{
	switch (RestartReason) {
		case ERestartReason::PlayerDeath: {
			if (APlayerController* PC = GetPlayerController()) {

				APawn* Pawn = PC->GetPawn();
				if (Pawn)
				{
					Pawn->Destroy();
				}

				RestartPlayer(PC); // built-in UE respawn
			}
			break;
		}

		case ERestartReason::GameOver: {
			if (UWorldSwapGameInstance* GI = GetWSGI()) {
				GI->SetLivesCount(StartingLives);
				GI->bRestartAfterReload = true;
				GI->ReloadCurrentLevel();
			}
			break;
		}
	}
}

APlayerController* AWorldSwapGameMode::GetPlayerController()
{
	return UGameplayStatics::GetPlayerController(GetWorld(), 0);
}

void AWorldSwapGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
}

void AWorldSwapGameMode::BeginPlay()
{
	Super::BeginPlay();

	InitTimer();
	InitCollectables();
	StartGame();
}

UWorldSwapGameInstance* AWorldSwapGameMode::GetWSGI() const
{
	return Cast<UWorldSwapGameInstance>(GetGameInstance());
}

UGameStateSubSystem* AWorldSwapGameMode::GetGameStateSM() const
{
	if (UWorldSwapGameInstance* GI = GetWSGI())
	{
		return GI->GetSubsystem<UGameStateSubSystem>();
	}

	return nullptr;
}

void AWorldSwapGameMode::InitCollectables()
{
	LevelEndpointRef =
		Cast<ALevelEndpoint>(
			UGameplayStatics::GetActorOfClass(
				GetWorld(),
				ALevelEndpoint::StaticClass()));

	if (LevelEndpointRef.IsValid())
	{
		TArray<AActor*> Collectables;

		if (UWorld* World = GetWorld()) {

			UGameplayStatics::GetAllActorsOfClass(
				World,
				ALevelCollectable::StaticClass(),
				Collectables);

			for (AActor* Actor : Collectables)
			{
				ALevelCollectable* Collectable = Cast<ALevelCollectable>(Actor);

				if (!Collectable)
				{
					continue;
				}

				if (Collectable->CollectableType == ECollectableType::Key)
				{
					TotalCollectablesRequired++;
				}
			}

			CurrentCollectablesCollected = 0;

			if (TotalCollectablesRequired == 0)
			{
				if (LevelEndpointRef.IsValid())
				{
					LevelEndpointRef->SetActive(true);
				}
			}
		}
	}
}

void AWorldSwapGameMode::InitTimer()
{
	TimerRef = Cast<ATimerObject>(UGameplayStatics::GetActorOfClass(this, ATimerObject::StaticClass()));
}

void AWorldSwapGameMode::ScheduleNextWorldSwap()
{
	CurrentWorldSwapDuration =
		FMath::RandRange(
			MinWorldSwapTime,
			MaxWorldSwapTime);

	WorldSwapTimeRemaining =
		CurrentWorldSwapDuration;

	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().SetTimer(
			WorldSwapTimerHandle,
			this,
			&AWorldSwapGameMode::HandleWorldSwapTimerExpired,
			CurrentWorldSwapDuration,
			false);
	}
}

void AWorldSwapGameMode::HandleWorldSwapTimerExpired()
{
	const int32 NewState =
		(WorldSwapState == 0)
		? 1
		: 0;

	SetWorldSwapState(NewState);
}

void AWorldSwapGameMode::UpdateWorldSwapCountdown()
{
	if (UWorld* World = GetWorld()) {
		WorldSwapTimeRemaining =
			World->GetTimerManager().GetTimerRemaining(
				WorldSwapTimerHandle);

		if (WorldSwapTimeRemaining < 0.f)
		{
			WorldSwapTimeRemaining = 0.f;
		}
	}
}

int32 AWorldSwapGameMode::GetWorldSwapTimeRemaining() const
{
	if (UWorld* World = GetWorld()) {
	const float Remaining =
		World->GetTimerManager().GetTimerRemaining(
			WorldSwapTimerHandle);

		return FMath::Max(0, FMath::CeilToInt(Remaining));
	}
	
	return 0;
}

float AWorldSwapGameMode::GetWorldSwapDuration() const
{
	return CurrentWorldSwapDuration;
}

void AWorldSwapGameMode::ResetWorldSwapTimer()
{
	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().ClearTimer(
			WorldSwapTimerHandle);
	}

	ScheduleNextWorldSwap();
}

void AWorldSwapGameMode::CollectablePickedUp()
{
	CurrentCollectablesCollected++;

	if (CurrentCollectablesCollected >= TotalCollectablesRequired)
	{
		if (LevelEndpointRef.IsValid())
		{
			LevelEndpointRef->SetActive(true);
		}
	}
}

void AWorldSwapGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (UWorld* World = GetWorld()) {
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
}