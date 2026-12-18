// Fill out your copyright notice in the Description page of Project Settings.

#include "WorldSwapGameInstance.h"
#include "WorldSwap.h"
#include "GameStateSubSystem.h"
#include "UIManager.h"
#include "WorldSwapGameMode.h"
#include "Kismet/GameplayStatics.h"

void UWorldSwapGameInstance::Init()
{
    Super::Init();

    Levels = {
        TEXT("Level1"),
        TEXT("Level2"),
        TEXT("Level3"),
        TEXT("Level4"),
        TEXT("Level5"),
        TEXT("Level6")
    };

    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
        this,
        &UWorldSwapGameInstance::HandleMapLoaded);
}

void UWorldSwapGameInstance::SetLivesCount(int32 LivesCountToSet)
{
    LivesCount = FMath::Max(0, LivesCountToSet);
}

void UWorldSwapGameInstance::AddToLivesCount()
{
    ++LivesCount;
}

void UWorldSwapGameInstance::SubtractFromLivesCount()
{
    LivesCount = FMath::Max(0, LivesCount - 1);
}

int32 UWorldSwapGameInstance::GetLivesCount() const
{
    return LivesCount;
}

void UWorldSwapGameInstance::StartGameFromFirstLevel()
{
    LoadLevel(TEXT("Level1"));
}

void UWorldSwapGameInstance::LoadBonusLevel()
{
    LoadLevel(TEXT("FirstLevel"));
}

void UWorldSwapGameInstance::ReloadCurrentLevel()
{
    if (UWorld* World = GetWorld()) {
        const FName CurrentLevelName(*UGameplayStatics::GetCurrentLevelName(World, true));
        LoadLevel(CurrentLevelName);
    }
}

void UWorldSwapGameInstance::LoadNextLevel()
{
    const int32 NextIndex = CurrentLevelIndex + 1;

    if (!Levels.IsValidIndex(NextIndex))
    {
        LoadMainMenu();
        return;
    }

    LoadLevel(Levels[NextIndex]);
}

void UWorldSwapGameInstance::LoadLevel(const FName& LevelName)
{
    CurrentLevelIndex =
        Levels.IndexOfByKey(LevelName);

    if (UUIManager* UI =
        GetSubsystem<UUIManager>())
    {
        UI->Shutdown();
    }

    UGameplayStatics::OpenLevel(
        GetWorld(),
        LevelName);
}

void UWorldSwapGameInstance::LoadMainMenu()
{
    if (UUIManager* UI =
        GetSubsystem<UUIManager>())
    {
        UI->Shutdown();
    }

    UGameplayStatics::OpenLevel(
        GetWorld(),
        TEXT("MainMenu")
    );
}

void UWorldSwapGameInstance::HandleMapLoaded(UWorld* LoadedWorld)
{
    if (!LoadedWorld)
    {
        return;
    }

    // Determine which level we just loaded
    const FName CurrentMapName(
        *UGameplayStatics::GetCurrentLevelName(
            LoadedWorld,
            true));

    CurrentLevelIndex =
        Levels.IndexOfByKey(CurrentMapName);

    if (UUIManager* UI =
        GetSubsystem<UUIManager>())
    {
        UI->InitialiseForWorld(LoadedWorld);
    }

    if (bRestartAfterReload)
    {
        APlayerController* PC =
            LoadedWorld->GetFirstPlayerController();

        if (PC)
        {
            if (AWorldSwapGameMode* GM =
                LoadedWorld->GetAuthGameMode<AWorldSwapGameMode>())
            {
                GM->RestartPlayer(PC);
            }

            PC->bShowMouseCursor = false;
            PC->SetPause(false);
        }

        bRestartAfterReload = false;
    }
}
