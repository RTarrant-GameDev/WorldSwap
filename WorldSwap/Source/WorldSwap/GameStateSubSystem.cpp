// Fill out your copyright notice in the Description page of Project Settings.


#include "GameStateSubSystem.h"

void UGameStateSubSystem::SetGameState(EGameState NewState)
{
    if (CurrentState == NewState)
    {
        return;
    }

    const EGameState PreviousState = CurrentState;
    OnStateExited.Broadcast(PreviousState);

    CurrentState = NewState;

    OnStateEntered.Broadcast(NewState);
    OnGameplayStateChanged.Broadcast(NewState);
}
