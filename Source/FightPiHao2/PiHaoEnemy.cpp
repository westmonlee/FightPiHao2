#include "PiHaoEnemy.h"
#include "FPSCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "Engine/DamageEvents.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Texture2D.h"

APiHaoEnemy::APiHaoEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->GravityScale = 1.f;
	GetCharacterMovement()->MaxAcceleration = 1500.f;

	bUseControllerRotationYaw = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	CurrentHealth = MaxHealth;

	// ---- Load meshes ----
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));

	// ---- BODY (cylinder torso) ----
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -15.f));
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 0.8f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderFinder.Succeeded()) BodyMesh->SetStaticMesh(CylinderFinder.Object);

	// ---- HEAD (sphere) ----
	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetCapsuleComponent());
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	HeadMesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.6f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) HeadMesh->SetStaticMesh(SphereFinder.Object);

	// ---- LEFT ARM (small cylinder) ----
	LeftArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftArm"));
	LeftArm->SetupAttachment(GetCapsuleComponent());
	LeftArm->SetRelativeLocation(FVector(0.f, -50.f, 0.f));
	LeftArm->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.6f));
	LeftArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderFinder.Succeeded()) LeftArm->SetStaticMesh(CylinderFinder.Object);

	// ---- RIGHT ARM (small cylinder) ----
	RightArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightArm"));
	RightArm->SetupAttachment(GetCapsuleComponent());
	RightArm->SetRelativeLocation(FVector(0.f, 50.f, 0.f));
	RightArm->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.6f));
	RightArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderFinder.Succeeded()) RightArm->SetStaticMesh(CylinderFinder.Object);

	// ---- LEFT EYE (small sphere) ----
	LeftEye = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftEye"));
	LeftEye->SetupAttachment(HeadMesh);
	LeftEye->SetRelativeLocation(FVector(70.f, -30.f, 10.f));
	LeftEye->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.2f));
	LeftEye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) LeftEye->SetStaticMesh(SphereFinder.Object);

	// ---- RIGHT EYE (small sphere) ----
	RightEye = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightEye"));
	RightEye->SetupAttachment(HeadMesh);
	RightEye->SetRelativeLocation(FVector(70.f, 30.f, 10.f));
	RightEye->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.2f));
	RightEye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) RightEye->SetStaticMesh(SphereFinder.Object);

	// ---- FACE PLANE (photo of 屁豪 on the front) ----
	FacePlane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FacePlane"));
	FacePlane->SetupAttachment(HeadMesh);
	// Position in front of the head, facing forward. Plane default faces up (+Z), so rotate to face +X (forward)
	FacePlane->SetRelativeLocation(FVector(52.f, 0.f, 0.f));
	// Plane default normal is +Z. Pitch=90 rotates normal to +X (forward); Roll=90 keeps texture upright.
	FacePlane->SetRelativeRotation(FRotator(90.f, 0.f, 90.f));
	FacePlane->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.6f));
	FacePlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FacePlane->CastShadow = false;
	if (PlaneFinder.Succeeded()) FacePlane->SetStaticMesh(PlaneFinder.Object);
}

void APiHaoEnemy::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;

	// Try to load Anima solid material for richer look
	UMaterialInterface* SolidMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LevelPrototyping/Materials/M_Solid.M_Solid"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInterface* BaseMat = SolidMat ? SolidMat : BasicMat;

	if (BaseMat)
	{
		// Body - angry red
		if (BodyMesh)
		{
			UMaterialInstanceDynamic* BodyMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			BodyMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.7f, 0.05f, 0.05f));
			BodyMesh->SetMaterial(0, BodyMat);
		}

		// Head - skin tone
		if (HeadMesh)
		{
			UMaterialInstanceDynamic* HeadMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			HeadMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.75f, 0.55f));
			HeadMesh->SetMaterial(0, HeadMat);
		}

		// Arms - same red as body
		if (LeftArm)
		{
			UMaterialInstanceDynamic* ArmMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			ArmMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.6f, 0.04f, 0.04f));
			LeftArm->SetMaterial(0, ArmMat);
		}
		if (RightArm)
		{
			UMaterialInstanceDynamic* ArmMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			ArmMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.6f, 0.04f, 0.04f));
			RightArm->SetMaterial(0, ArmMat);
		}

		// Eyes - glowing yellow
		if (LeftEye)
		{
			UMaterialInstanceDynamic* EyeMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			EyeMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 1.0f, 0.0f));
			LeftEye->SetMaterial(0, EyeMat);
		}
		if (RightEye)
		{
			UMaterialInstanceDynamic* EyeMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			EyeMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 1.0f, 0.0f));
			RightEye->SetMaterial(0, EyeMat);
		}
	}

	// ---- Face photo: use custom M_FacePhoto (has FaceTexture parameter). BasicShapeMaterial has no texture param. ----
	if (FacePlane)
	{
		UMaterialInterface* FaceBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_FacePhoto.M_FacePhoto"));
		UTexture2D* FaceTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Textures/T_PiHao_Face.T_PiHao_Face"));
		if (FaceBase)
		{
			UMaterialInstanceDynamic* FaceMat = UMaterialInstanceDynamic::Create(FaceBase, this);
			if (FaceTexture) FaceMat->SetTextureParameterValue(TEXT("FaceTexture"), FaceTexture);
			FacePlane->SetMaterial(0, FaceMat);
		}
	}

	PlayerTarget = UGameplayStatics::GetPlayerPawn(this, 0);
}

void APiHaoEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentState == EPiHaoState::Dead) return;

	if (!PlayerTarget)
	{
		PlayerTarget = UGameplayStatics::GetPlayerPawn(this, 0);
		if (!PlayerTarget) return;
	}

	float DistanceToPlayer = FVector::Dist(GetActorLocation(), PlayerTarget->GetActorLocation());

	if (DistanceToPlayer <= AttackRange)
	{
		CurrentState = EPiHaoState::Attacking;
		AttackPlayer();
	}
	else if (DistanceToPlayer <= DetectionRange)
	{
		CurrentState = EPiHaoState::Chasing;
		ChasePlayer(DeltaTime);
	}
	else
	{
		CurrentState = EPiHaoState::Idle;
	}
}

void APiHaoEnemy::ChasePlayer(float DeltaTime)
{
	if (!PlayerTarget) return;

	FVector Direction = (PlayerTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	AddMovementInput(Direction, 1.f);

	FRotator LookRotation = Direction.Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), LookRotation, DeltaTime, 5.f));
}

void APiHaoEnemy::AttackPlayer()
{
	if (!bCanAttack || !PlayerTarget) return;

	bCanAttack = false;

	FPointDamageEvent DamageEvent;
	DamageEvent.Damage = AttackDamage;
	PlayerTarget->TakeDamage(AttackDamage, DamageEvent, GetController(), this);

	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &APiHaoEnemy::ResetAttack, AttackCooldown, false);
}

void APiHaoEnemy::ResetAttack()
{
	bCanAttack = true;
}

float APiHaoEnemy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (CurrentState == EPiHaoState::Dead) return 0.f;

	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHealth = FMath::Clamp(CurrentHealth - ActualDamage, 0.f, MaxHealth);

	// Flash white when hit
	if (BodyMesh)
	{
		UMaterialInstanceDynamic* Mat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0));
		if (Mat)
		{
			Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 1.f, 1.f));
			FTimerHandle ColorResetHandle;
			GetWorldTimerManager().SetTimer(ColorResetHandle, [this]()
			{
				if (BodyMesh && !IsDead())
				{
					UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0));
					if (M) M->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.7f, 0.05f, 0.05f));
				}
			}, 0.1f, false);
		}
	}

	if (CurrentHealth <= 0.f)
	{
		Die();
	}

	return ActualDamage;
}

void APiHaoEnemy::Die()
{
	CurrentState = EPiHaoState::Dead;

	AFPSCharacter* Player = Cast<AFPSCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player)
	{
		Player->AddScore(ScoreValue);
	}

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();

	// Hide all mesh parts
	if (BodyMesh) BodyMesh->SetVisibility(false);
	if (HeadMesh) HeadMesh->SetVisibility(false);
	if (LeftArm) LeftArm->SetVisibility(false);
	if (RightArm) RightArm->SetVisibility(false);
	if (LeftEye) LeftEye->SetVisibility(false);
	if (RightEye) RightEye->SetVisibility(false);
	if (FacePlane) FacePlane->SetVisibility(false);

	SetLifeSpan(1.f);
}
