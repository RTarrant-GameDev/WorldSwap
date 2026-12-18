// Fill out your copyright notice in the Description page of Project Settings.


#include "UIManager.h"
#include "WorldSwap.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameStateSubSystem.h"

void UUIManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UGameStateSubSystem* SM =
            GI->GetSubsystem<UGameStateSubSystem>())
        {
            SM->OnGameplayStateChanged.AddDynamic(
                this,
                &UUIManager::HandleStateChanged);
        }
    }
}

void UUIManager::Deinitialize()
{
    Shutdown();

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UGameStateSubSystem* SM =
            GI->GetSubsystem<UGameStateSubSystem>())
        {
            SM->OnGameplayStateChanged.RemoveDynamic(
                this,
                &UUIManager::HandleStateChanged);
        }
    }

    Super::Deinitialize();
}

void UUIManager::Shutdown()
{
    if (CurrentWidget)
    {
        CurrentWidget->RemoveFromParent();
        CurrentWidget = nullptr;
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager()
            .ClearAllTimersForObject(this);
    }
}

void UUIManager::HandleStateChanged(EGameState NewState)
{
    PendingState = NewState;
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimerForNextTick(this, &UUIManager::ProcessStateChange);
    }
}

void UUIManager::InitialiseForWorld(UWorld* World)
{
    if (!World)
    {
        return;
    }

    CachedPC =
        UGameplayStatics::GetPlayerController(
            World,
            0);

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UGameStateSubSystem* SM =
            GI->GetSubsystem<UGameStateSubSystem>())
        {
            HandleStateChanged(
                SM->GetState());
        }
    }
}

static void ReplaceWidget(TObjectPtr<UUserWidget>& CurrentWidget, const TCHAR* Path, UWorld* World)
{
    if (CurrentWidget)
    {
        CurrentWidget->RemoveFromParent();
        CurrentWidget = nullptr;
    }

    UClass* WidgetClass = LoadClass<UUserWidget>(nullptr, Path);
    if (!WidgetClass || !World)
    {
        return;
    }

    CurrentWidget = CreateWidget<UUserWidget>(World, WidgetClass);
    if (CurrentWidget)
    {
        CurrentWidget->AddToViewport();
    }
}

void UUIManager::ShowStartMenu()
{
    if (UWorld* World = GetWorld())
    {
        ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_MainMenuWidget.BP_MainMenuWidget_C"), World);
    }
}

void UUIManager::ShowHUD()
{
    if (UWorld* World = GetWorld())
    {
        ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_PlayerHUDWidget.BP_PlayerHUDWidget_C"), World);
    }
}

void UUIManager::ShowPauseMenu()
{
    if (UWorld* World = GetWorld())
    {
        ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_PauseMenuWidget.BP_PauseMenuWidget_C"), World);
    }
}

void UUIManager::ShowGameOverMenu()
{
    if (UWorld* World = GetWorld())
    {
        ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_GameOverMenuWidget.BP_GameOverMenuWidget_C"), World);
    }
}

void UUIManager::ShowLevelCompleteMenu()
{
    if (UWorld* World = GetWorld())
    {
        ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_LevelCompleteWidget.BP_LevelCompleteWidget_C"), World);
    }
}

void UUIManager::ShowLevelSelectionMenu()
{
    if (UWorld* World = GetWorld())
    {
        ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_LevelSelectionWidget.BP_LevelSelectionWidget_C"), World);
    }
}

void UUIManager::SetUIOnlyMode()
{
    if (UWorld* World = GetWorld())
    {
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0)) {
            FInputModeUIOnly InputMode;
            PC->SetInputMode(InputMode);
            PC->SetShowMouseCursor(true);
        }
    }
}

void UUIManager::SetGameOnlyMode()
{
    if (UWorld* World = GetWorld())
    {
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0)) {

            PC->EnableInput(PC);
            PC->SetShowMouseCursor(false);

            FInputModeGameOnly InputMode;
            PC->SetInputMode(InputMode);
        }
    }
}

void UUIManager::ProcessStateChange()
{
    if (UWorld* World = GetWorld())
    {
        switch (PendingState)
        {
        case EGameState::Start:
            ShowStartMenu();
            SetUIOnlyMode();
            break;
        case EGameState::Gameplay:
            SetGameOnlyMode();
            ShowHUD();
            break;
        case EGameState::Pause:
            ShowPauseMenu();
            SetUIOnlyMode();
            break;
        case EGameState::GameOver:
            ShowGameOverMenu();
            SetUIOnlyMode();
            break;
        case EGameState::LevelComplete:
            ShowLevelCompleteMenu();
            SetUIOnlyMode();
            break;
        case EGameState::LevelSelection:
            ShowLevelSelectionMenu();
            SetUIOnlyMode();
            break;
        }
    }
}