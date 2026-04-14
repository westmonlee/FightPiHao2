#include "FightPiHaoGameMode.h"
#include "FPSCharacter.h"
#include "PiHaoEnemy.h"
#include "FightPiHaoHUD.h"
#include "LevelGenerator.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/StaticMeshActor.h"

AFightPiHaoGameMode::AFightPiHaoGameMode()
{
	DefaultPawnClass = AFPSCharacter::StaticClass();
	HUDClass = AFightPiHaoHUD::StaticClass();
	bStartPlayersAsSpectators = false;

	// Default enemy class to PiHaoEnemy
	EnemyClass = APiHaoEnemy::StaticClass();
}

void AFightPiHaoGameMode::BeginPlay()
{
	Super::BeginPlay();
	EnsurePlayerStartExists();

	// If the level is already baked (has many StaticMeshActors saved into the umap), skip runtime generation.
	// Otherwise, spawn a LevelGenerator to build the arena on the fly.
	TArray<AActor*> BakedMeshes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AStaticMeshActor::StaticClass(), BakedMeshes);
	const bool bIsBaked = BakedMeshes.Num() > 4;

	if (!bIsBaked)
	{
		TArray<AActor*> ExistingGenerators;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelGenerator::StaticClass(), ExistingGenerators);
		if (ExistingGenerators.Num() == 0)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<ALevelGenerator>(ALevelGenerator::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		}
	}

	// Keep trying shortly after startup in case possession happens before runtime-generated spawn points are ready.
	GetWorldTimerManager().SetTimer(PlayerRecoveryTimerHandle, this, &AFightPiHaoGameMode::EnsurePlayerIsControllable, 0.25f, true, 0.25f);

	// Delay enemy spawning to give the level time to generate
	GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AFightPiHaoGameMode::SpawnWave, 2.f, false);
}

AActor* AFightPiHaoGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	AActor* SelectedStart = Super::ChoosePlayerStart_Implementation(Player);
	if (!SelectedStart)
	{
		EnsurePlayerStartExists();
		SelectedStart = Super::ChoosePlayerStart_Implementation(Player);
	}

	return SelectedStart;
}

void AFightPiHaoGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);
	EnsurePlayerIsControllable();
}

void AFightPiHaoGameMode::EnsurePlayerStartExists()
{
	TArray<AActor*> ExistingStarts;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), ExistingStarts);
	if (ExistingStarts.Num() > 0)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(0.f, 0.f, 220.f), FRotator::ZeroRotator, SpawnParams);
}

void AFightPiHaoGameMode::EnsurePlayerIsControllable()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController)
	{
		return;
	}

	APawn* CurrentPawn = PlayerController->GetPawn();
	if (!CurrentPawn)
	{
		AActor* StartSpot = ChoosePlayerStart(PlayerController);
		const FVector SpawnLocation = StartSpot ? StartSpot->GetActorLocation() : FVector(0.f, 0.f, 220.f);
		const FRotator SpawnRotation = StartSpot ? StartSpot->GetActorRotation() : FRotator::ZeroRotator;

		UClass* PawnClass = DefaultPawnClass ? *DefaultPawnClass : AFPSCharacter::StaticClass();
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		CurrentPawn = GetWorld()->SpawnActor<APawn>(PawnClass, SpawnLocation, SpawnRotation, SpawnParams);
		if (CurrentPawn)
		{
			PlayerController->Possess(CurrentPawn);
		}
	}

	if (CurrentPawn)
	{
		PlayerController->SetViewTarget(CurrentPawn);
		GetWorldTimerManager().ClearTimer(PlayerRecoveryTimerHandle);
	}
}

void AFightPiHaoGameMode::SpawnWave()
{
	int32 EnemiesToSpawn = WaveNumber * 3 + 2; // Wave 1: 5, Wave 2: 8, etc.

	for (int32 i = 0; i < EnemiesToSpawn && EnemiesAlive < MaxEnemies; i++)
	{
		SpawnEnemy();
	}

	// Schedule next wave check
	GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AFightPiHaoGameMode::SpawnWave, SpawnInterval * WaveNumber, false);
}

void AFightPiHaoGameMode::SpawnEnemy()
{
	if (!EnemyClass) return;

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player) return;

	// Generate random spawn location around player
	float Angle = FMath::FRandRange(0.f, 360.f);
	float Distance = FMath::FRandRange(MinSpawnDistance, MaxSpawnDistance);

	FVector SpawnLocation = Player->GetActorLocation();
	SpawnLocation.X += FMath::Cos(FMath::DegreesToRadians(Angle)) * Distance;
	SpawnLocation.Y += FMath::Sin(FMath::DegreesToRadians(Angle)) * Distance;
	SpawnLocation.Z += 200.f; // Spawn above ground to let them fall

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APiHaoEnemy* NewEnemy = GetWorld()->SpawnActor<APiHaoEnemy>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

	if (NewEnemy)
	{
		EnemiesAlive++;
		NewEnemy->OnDestroyed.AddDynamic(this, &AFightPiHaoGameMode::OnEnemyDestroyed);
	}
}

void AFightPiHaoGameMode::OnEnemyDestroyed(AActor* DestroyedActor)
{
	EnemiesAlive = FMath::Max(0, EnemiesAlive - 1);

	if (EnemiesAlive <= 0)
	{
		WaveNumber++;
		// Spawn next wave after a short delay
		GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AFightPiHaoGameMode::SpawnWave, 3.f, false);
	}
}
