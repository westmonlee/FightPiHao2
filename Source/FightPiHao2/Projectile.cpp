#include "Projectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DamageEvents.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AProjectile::AProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	CollisionComponent->InitSphereRadius(10.f);
	CollisionComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComponent->SetGenerateOverlapEvents(false);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = CollisionComponent;

	// Main liquid blob mesh
	// Elongated teardrop shape in direction of motion (ProjectileMovement rotates actor to velocity)
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionComponent);
	MeshComponent->SetRelativeScale3D(FVector(0.7f, 0.3f, 0.3f));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->CastShadow = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		MeshComponent->SetStaticMesh(SphereMesh.Object);
	}

	// Secondary trailing blob for liquid stream feel
	TrailMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TrailMesh"));
	TrailMesh->SetupAttachment(CollisionComponent);
	TrailMesh->SetRelativeLocation(FVector(-14.f, 0.f, 0.f));
	TrailMesh->SetRelativeScale3D(FVector(0.4f, 0.22f, 0.22f));
	TrailMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TrailMesh->CastShadow = false;
	if (SphereMesh.Succeeded()) TrailMesh->SetStaticMesh(SphereMesh.Object);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionComponent;
	ProjectileMovement->InitialSpeed = 5000.f;
	ProjectileMovement->MaxSpeed = 5000.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	// Slight gravity for a liquid arc feel
	ProjectileMovement->ProjectileGravityScale = 0.3f;

	CollisionComponent->OnComponentHit.AddDynamic(this, &AProjectile::OnHit);
}

void AProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifeSpan);

	// Apply milky white material to both blobs
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat)
	{
		UMaterialInstanceDynamic* LiquidMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		LiquidMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.96f, 0.92f));
		if (MeshComponent) MeshComponent->SetMaterial(0, LiquidMat);
		if (TrailMesh) TrailMesh->SetMaterial(0, LiquidMat);
	}
}

void AProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && OtherActor != this && OtherActor != GetOwner())
	{
		FPointDamageEvent DamageEvent(Damage, Hit, GetActorForwardVector(), nullptr);
		OtherActor->TakeDamage(Damage, DamageEvent, GetInstigatorController(), this);

		// Leave a white liquid splat attached to the victim
		UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (SphereMesh && OtherComp)
		{
			UStaticMeshComponent* Splat = NewObject<UStaticMeshComponent>(OtherActor);
			Splat->SetStaticMesh(SphereMesh);
			Splat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Splat->SetCastShadow(false);
			Splat->SetupAttachment(OtherComp);
			Splat->RegisterComponent();
			// Flattened splat, oriented against the surface normal
			const float S = FMath::FRandRange(0.18f, 0.28f);
			Splat->SetWorldRotation(Hit.ImpactNormal.Rotation());
			Splat->SetWorldLocation(Hit.ImpactPoint + Hit.ImpactNormal * 2.f);
			Splat->SetWorldScale3D(FVector(S * 0.25f, S, S));
			if (BaseMat)
			{
				UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, Splat);
				M->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.98f, 0.94f));
				Splat->SetMaterial(0, M);
			}
		}
	}

	Destroy();
}
