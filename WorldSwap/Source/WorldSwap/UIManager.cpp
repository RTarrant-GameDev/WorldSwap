// Fill out your copyright notice in the Description page of Project Settings.


#include "UIManager.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameStateSubSystem.h"

void UUIManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    if (UGameStateSubSystem* SM =
        GetGameInstance()->GetSubsystem<UGameStateSubSystem>())
    {
        SM->OnGameplayStateChanged.AddDynamic(
            this,
            &UUIManager::HandleStateChanged);
    }
}

void UUIManager::Deinitialize()
{
    Shutdown();

    if (UGameStateSubSystem* SM =
        GetGameInstance()->GetSubsystem<UGameStateSubSystem>())
    {
        SM->OnGameplayStateChanged.RemoveDynamic(
            this,
            &UUIManager::HandleStateChanged);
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

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("State Changed: %d"),
        (int32)NewState);

    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("HandleStateChanged: World invalid"));
        return;
    }

    World->GetTimerManager().SetTimerForNextTick(this, &UUIManager::ProcessStateChange);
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

    if (UGameStateSubSystem* SM =
        GetGameInstance()->GetSubsystem<UGameStateSubSystem>())
    {
        HandleStateChanged(
            SM->GetState());
    }
}

static void ReplaceWidget(UUserWidget*& CurrentWidget, const TCHAR* Path, UWorld* World)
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
    ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_MainMenuWidget.BP_MainMenuWidget_C"), GetWorld());
}

void UUIManager::ShowHUD()
{
    ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_PlayerHUDWidget.BP_PlayerHUDWidget_C"), GetWorld());
}

void UUIManager::ShowPauseMenu()
{
    ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_PauseMenuWidget.BP_PauseMenuWidget_C"), GetWorld());
}

void UUIManager::ShowGameOverMenu()
{
    ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_GameOverMenuWidget.BP_GameOverMenuWidget_C"), GetWorld());
}

void UUIManager::ShowLevelCompleteMenu()
{
    ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_LevelCompleteWidget.BP_LevelCompleteWidget_C"), GetWorld());
}

void UUIManager::ShowLevelSelectionMenu()
{
    ReplaceWidget(CurrentWidget, TEXT("/Game/Widgets/BP_LevelSelectionWidget.BP_LevelSelectionWidget_C"), GetWorld());
}

void UUIManager::SetUIOnlyMode()
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    FInputModeUIOnly InputMode;
    PC->SetInputMode(InputMode);
    PC->SetShowMouseCursor(true);
}

void UUIManager::SetGameOnlyMode()
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (!PC) return;

    PC->EnableInput(PC);
    PC->SetShowMouseCursor(false);

    FInputModeGameOnly InputMode;
    PC->SetInputMode(InputMode);
}

void UUIManager::ProcessStateChange()
{

    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("ProcessStateChange: World invalid"));
        return;
    }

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