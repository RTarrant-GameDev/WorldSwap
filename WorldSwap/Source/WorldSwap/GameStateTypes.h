#pragma once

#include "CoreMinimal.h"
#include "GameStateTypes.generated.h"

UENUM(BlueprintType)
enum class EGameState : uint8
{
    Default,
    Start,
    Gameplay,
    Pause,
    GameOver,
    LevelComplete,
    LevelSelection
};