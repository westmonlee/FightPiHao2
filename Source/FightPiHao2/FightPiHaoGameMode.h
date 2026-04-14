#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FightPiHaoGameMode.generated.h"

class AController;
class APlayerController;

UCLASS()
class FIGHTPIHAO2_API AFightPiHaoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFightPiHaoGameMode();

	virtual void BeginPlay() override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	TSubclassOf<class APiHaoEnemy> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	float SpawnInterval = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	float MinSpawnDistance = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	float MaxSpawnDistance = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	int32 MaxEnemies = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawning")
	float SpawnRadius = 2000.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game")
	int32 WaveNumber = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game")
	int32 EnemiesAlive = 0;

protected:
	void SpawnEnemy();
	void SpawnWave();
	void EnsurePlayerStartExists();
	void EnsurePlayerIsControllable();

	FTimerHandle SpawnTimerHandle;
	FTimerHandle PlayerRecoveryTimerHandle;

	UFUNCTION()
	void OnEnemyDestroyed(AActor* DestroyedActor);
};
