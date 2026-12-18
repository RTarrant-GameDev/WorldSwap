// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameStateTypes.h"
#include "UIManager.generated.h"

class UUserWidget;

UCLASS(BlueprintType, Blueprintable)
class WORLDSWAP_API UUIManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void InitialiseForWorld(UWorld* World);
    void Shutdown();

    UFUNCTION()
    void HandleStateChanged(EGameState NewState);
       
private:

    void ProcessStateChange();
#pragma region Widgets
    void ShowStartMenu();
    void ShowHUD();
    void ShowPauseMenu();
    void ShowGameOverMenu();
    void ShowLevelCompleteMenu();
    void ShowLevelSelectionMenu();
#pragma endregion

    void SetUIOnlyMode();
    void SetGameOnlyMode();

    UPROPERTY()
    TObjectPtr<UUserWidget> CurrentWidget = nullptr;

    UPROPERTY()
    TWeakObjectPtr<APlayerController> CachedPC;

    EGameState PendingState;
};
