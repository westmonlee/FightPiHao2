#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PiHaoEnemy.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EPiHaoState : uint8
{
	Idle,
	Chasing,
	Attacking,
	Dead
};

UCLASS()
class FIGHTPIHAO2_API APiHaoEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	APiHaoEnemy();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* LeftArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* RightArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* LeftEye;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* RightEye;

	/** Face photo plane */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visual")
	UStaticMeshComponent* FacePlane;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	FString EnemyName = TEXT("屁豪");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	float MaxHealth = 80.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Stats")
	float CurrentHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	float AttackDamage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	float AttackRange = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	float AttackCooldown = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	float DetectionRange = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	float ChaseSpeed = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats")
	int32 ScoreValue = 100;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|State")
	EPiHaoState CurrentState = EPiHaoState::Idle;

	UFUNCTION(BlueprintCallable)
	float GetHealthPercent() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintCallable)
	bool IsDead() const { return CurrentState == EPiHaoState::Dead; }

protected:
	void ChasePlayer(float DeltaTime);
	void AttackPlayer();
	void Die();

private:
	FTimerHandle AttackTimerHandle;
	bool bCanAttack = true;
	void ResetAttack();

	UPROPERTY()
	AActor* PlayerTarget;
};
