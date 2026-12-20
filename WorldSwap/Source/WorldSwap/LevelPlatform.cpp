// Fill out your copyright notice in the Description page of Project Settings.


#include "LevelPlatform.h"
#include "LevelPlatform_MovementComponent.h"
#include "WorldSwapGameMode.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ALevelPlatform::ALevelPlatform()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	PlatformMovementComponent = CreateDefaultSubobject<ULevelPlatform_MovementComponent>(TEXT("PlatformMovementComponent"));
	SetRootComponent(StaticMeshComponent);
}

// Called when the game starts or when spawned
void ALevelPlatform::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld()) {
		GameMode = Cast<AWorldSwapGameMode>(UGameplayStatics::GetGameMode(World));

		if (GameMode.IsValid()) {
			GameMode->OnWorldSwapStateChanged.AddDynamic(
				this,
				&ALevelPlatform::SetPlatformState);
			SetPlatformState(GameMode->GetWorldSwapState());
		}
	}
}

void ALevelPlatform::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GameMode.IsValid())
	{
		GameMode->OnWorldSwapStateChanged.RemoveDynamic(
			this,
			&ALevelPlatform::SetPlatformState);
	}

	Super::EndPlay(EndPlayReason);
}

bool ALevelPlatform::DoesWorldSwapNumMatch(int32 SwapStateToCompare)
{
	if (GameMode.IsValid()) {
		return worldSwapNum == SwapStateToCompare;
	}

	return false;
}

void ALevelPlatform::SetPlatformState(int32 NewSwapState)
{
	bool b_NumberMatchFound = DoesWorldSwapNumMatch(NewSwapState);
	if (!GameMode.IsValid() || !StaticMeshComponent) {
		return;
	}

	if (b_NumberMatchFound == true) {
		StaticMeshComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		StaticMeshComponent->SetMaterial(0, ActiveMaterial);
	}
	else {
		StaticMeshComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		StaticMeshComponent->SetMaterial(0, InactiveMaterial);
	}
}
