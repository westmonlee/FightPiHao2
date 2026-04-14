#include "LevelGenerator.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ALevelGenerator::ALevelGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	// Load meshes
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded()) CubeMesh = CubeFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded()) CylinderMesh = CylinderFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded()) SphereMesh = SphereFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneFinder.Succeeded()) PlaneMesh = PlaneFinder.Object;

	// Load sky sphere
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SkySphereFinder(TEXT("/Engine/MapTemplates/Sky/SM_SkySphere.SM_SkySphere"));
	if (SkySphereFinder.Succeeded()) SkySphere = SkySphereFinder.Object;

	// Load engine materials
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GridFinder(TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
	if (GridFinder.Succeeded()) GridMaterial = GridFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BA01Finder(TEXT("/Engine/MapTemplates/Materials/BasicAsset01.BasicAsset01"));
	if (BA01Finder.Succeeded()) BasicAsset01 = BA01Finder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BA02Finder(TEXT("/Engine/MapTemplates/Materials/BasicAsset02.BasicAsset02"));
	if (BA02Finder.Succeeded()) BasicAsset02 = BA02Finder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BA03Finder(TEXT("/Engine/MapTemplates/Materials/BasicAsset03.BasicAsset03"));
	if (BA03Finder.Succeeded()) BasicAsset03 = BA03Finder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicFinder.Succeeded()) BasicShapeMat = BasicFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EmissiveFinder(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
	if (EmissiveFinder.Succeeded()) EmissiveMat = EmissiveFinder.Object;

	// Load Anima LevelPrototyping assets
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ChamferCubeFinder(TEXT("/Game/LevelPrototyping/Meshes/SM_ChamferCube.SM_ChamferCube"));
	if (ChamferCubeFinder.Succeeded()) ChamferCubeMesh = ChamferCubeFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ProtoGridGrayFinder(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray.MI_PrototypeGrid_Gray"));
	if (ProtoGridGrayFinder.Succeeded()) ProtoGridGray = ProtoGridGrayFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ProtoGridDarkFinder(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark"));
	if (ProtoGridDarkFinder.Succeeded()) ProtoGridDark = ProtoGridDarkFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SolidBlueFinder(TEXT("/Game/LevelPrototyping/Materials/MI_Solid_Blue.MI_Solid_Blue"));
	if (SolidBlueFinder.Succeeded()) SolidBlueMat = SolidBlueFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SolidFinder(TEXT("/Game/LevelPrototyping/Materials/M_Solid.M_Solid"));
	if (SolidFinder.Succeeded()) SolidMat = SolidFinder.Object;
}

void ALevelGenerator::BeginPlay()
{
	Super::BeginPlay();

	// If the level has already been baked (contains static mesh actors), skip runtime generation.
	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AStaticMeshActor::StaticClass(), Existing);
	if (Existing.Num() > 4)
	{
		return;
	}

	GenerateAll();
}

void ALevelGenerator::GenerateAll()
{
	GenerateFloor();
	GenerateWalls();
	GenerateObstacles();
	GenerateSky();
	GenerateLighting();
	GeneratePlayerStart();
}

AStaticMeshActor* ALevelGenerator::SpawnMeshActor(UStaticMesh* Mesh, FVector Location, FVector Scale, FRotator Rotation, FString Name)
{
	if (!Mesh) return nullptr;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AStaticMeshActor* MeshActor = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(), Location, Rotation, SpawnParams);

	if (MeshActor)
	{
		UStaticMeshComponent* MeshComp = MeshActor->GetStaticMeshComponent();
		MeshComp->SetStaticMesh(Mesh);
		MeshActor->SetActorScale3D(Scale);
		MeshComp->SetMobility(EComponentMobility::Movable);
	}

	return MeshActor;
}

void ALevelGenerator::ApplyColorMaterial(AStaticMeshActor* Actor, FLinearColor Color, float Metallic, float Roughness)
{
	if (!Actor || !BasicShapeMat) return;

	UStaticMeshComponent* MeshComp = Actor->GetStaticMeshComponent();
	UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(BasicShapeMat, Actor);
	DynMat->SetVectorParameterValue(TEXT("Color"), Color);
	MeshComp->SetMaterial(0, DynMat);
}

// ==================== FLOOR ====================
void ALevelGenerator::GenerateFloor()
{
	float FloorScale = ArenaSize / 100.f;

	// Main arena floor - prefer Anima grid, fallback to engine grid
	AStaticMeshActor* Floor = SpawnMeshActor(CubeMesh,
		FVector(0.f, 0.f, -50.f),
		FVector(FloorScale, FloorScale, 1.f),
		FRotator::ZeroRotator,
		TEXT("Floor_Main"));

	if (Floor)
	{
		UMaterialInterface* FloorMat = ProtoGridGray ? ProtoGridGray : GridMaterial;
		if (FloorMat)
		{
			Floor->GetStaticMeshComponent()->SetMaterial(0, FloorMat);
		}
	}

	// Decorative border strips around the floor (dark metallic)
	float BorderWidth = 2.f;
	float HalfSize = ArenaSize * 0.5f;
	FLinearColor BorderColor(0.02f, 0.02f, 0.05f);

	struct FBorderInfo { FVector Loc; FVector Scale; };
	TArray<FBorderInfo> Borders = {
		{ FVector(HalfSize, 0.f, 2.f), FVector(BorderWidth, FloorScale + 2.f, 0.5f) },
		{ FVector(-HalfSize, 0.f, 2.f), FVector(BorderWidth, FloorScale + 2.f, 0.5f) },
		{ FVector(0.f, HalfSize, 2.f), FVector(FloorScale + 2.f, BorderWidth, 0.5f) },
		{ FVector(0.f, -HalfSize, 2.f), FVector(FloorScale + 2.f, BorderWidth, 0.5f) },
	};

	for (int32 i = 0; i < Borders.Num(); i++)
	{
		AStaticMeshActor* Border = SpawnMeshActor(CubeMesh, Borders[i].Loc, Borders[i].Scale,
			FRotator::ZeroRotator, FString::Printf(TEXT("FloorBorder_%d"), i));
		ApplyColorMaterial(Border, BorderColor);
	}
}

// ==================== WALLS ====================
void ALevelGenerator::GenerateWalls()
{
	float HalfSize = ArenaSize * 0.5f;
	float WallScale = ArenaSize / 100.f;
	float HeightScale = WallHeight / 100.f;
	float WallThickness = 1.f;

	// Dark grey-blue industrial walls
	FLinearColor WallColor(0.08f, 0.09f, 0.12f);
	// Accent stripe color (neon-ish orange)
	FLinearColor AccentColor(1.0f, 0.3f, 0.05f);

	struct FWallInfo { FVector Location; FVector Scale; FString Name; };
	TArray<FWallInfo> Walls = {
		{ FVector(HalfSize + 50.f, 0.f, WallHeight * 0.5f), FVector(WallThickness, WallScale, HeightScale), TEXT("Wall_North") },
		{ FVector(-HalfSize - 50.f, 0.f, WallHeight * 0.5f), FVector(WallThickness, WallScale, HeightScale), TEXT("Wall_South") },
		{ FVector(0.f, HalfSize + 50.f, WallHeight * 0.5f), FVector(WallScale, WallThickness, HeightScale), TEXT("Wall_East") },
		{ FVector(0.f, -HalfSize - 50.f, WallHeight * 0.5f), FVector(WallScale, WallThickness, HeightScale), TEXT("Wall_West") },
	};

	for (const FWallInfo& Wall : Walls)
	{
		AStaticMeshActor* WallActor = SpawnMeshActor(CubeMesh, Wall.Location, Wall.Scale,
			FRotator::ZeroRotator, Wall.Name);

		if (WallActor)
		{
			// Prefer Anima dark grid > BasicAsset01 > fallback color
			UMaterialInterface* WallMat = ProtoGridDark ? ProtoGridDark : (BasicAsset01 ? BasicAsset01 : nullptr);
			if (WallMat)
			{
				WallActor->GetStaticMeshComponent()->SetMaterial(0, WallMat);
			}
			else
			{
				ApplyColorMaterial(WallActor, WallColor);
			}
		}
	}

	// Accent stripes at wall base (glowing orange strips)
	struct FStripeInfo { FVector Location; FVector Scale; };
	TArray<FStripeInfo> Stripes = {
		{ FVector(HalfSize + 50.f, 0.f, 15.f), FVector(0.3f, WallScale, 0.15f) },
		{ FVector(-HalfSize - 50.f, 0.f, 15.f), FVector(0.3f, WallScale, 0.15f) },
		{ FVector(0.f, HalfSize + 50.f, 15.f), FVector(WallScale, 0.3f, 0.15f) },
		{ FVector(0.f, -HalfSize - 50.f, 15.f), FVector(WallScale, 0.3f, 0.15f) },
	};

	for (int32 i = 0; i < Stripes.Num(); i++)
	{
		AStaticMeshActor* Stripe = SpawnMeshActor(CubeMesh, Stripes[i].Location, Stripes[i].Scale,
			FRotator::ZeroRotator, FString::Printf(TEXT("WallStripe_%d"), i));
		ApplyColorMaterial(Stripe, AccentColor);
	}
}

// ==================== OBSTACLES ====================
void ALevelGenerator::GenerateObstacles()
{
	float HalfSize = ArenaSize * 0.4f;

	// Color palette for obstacles
	TArray<FLinearColor> ObstacleColors = {
		FLinearColor(0.15f, 0.15f, 0.18f),  // Dark steel
		FLinearColor(0.08f, 0.12f, 0.08f),  // Dark green
		FLinearColor(0.18f, 0.12f, 0.06f),  // Rusty brown
		FLinearColor(0.12f, 0.12f, 0.15f),  // Concrete grey
		FLinearColor(0.05f, 0.08f, 0.15f),  // Dark blue
	};

	// Material choices for variety - prioritize Anima materials
	TArray<UMaterialInterface*> ObstacleMats;
	if (ProtoGridGray) ObstacleMats.Add(ProtoGridGray);
	if (ProtoGridDark) ObstacleMats.Add(ProtoGridDark);
	if (SolidBlueMat) ObstacleMats.Add(SolidBlueMat);
	if (BasicAsset02) ObstacleMats.Add(BasicAsset02);
	if (BasicAsset03) ObstacleMats.Add(BasicAsset03);

	for (int32 i = 0; i < NumObstacles; i++)
	{
		float RandX = FMath::FRandRange(-HalfSize, HalfSize);
		float RandY = FMath::FRandRange(-HalfSize, HalfSize);

		// Don't spawn near center (player spawn)
		if (FMath::Abs(RandX) < 600.f && FMath::Abs(RandY) < 600.f)
		{
			RandX += (RandX >= 0) ? 600.f : -600.f;
		}

		// Decide shape type
		int32 ShapeType = FMath::RandRange(0, 3); // 0=box, 1=cylinder, 2=tall pillar, 3=chamfer cube
		UStaticMesh* MeshToUse;
		FVector Scale;
		float Height;

		switch (ShapeType)
		{
		case 0: // Wide box (cover)
			MeshToUse = CubeMesh;
			Scale = FVector(FMath::FRandRange(2.f, 5.f), FMath::FRandRange(2.f, 5.f), FMath::FRandRange(1.f, 2.5f));
			Height = Scale.Z * 50.f;
			break;

		case 1: // Cylinder (barrel/pillar)
			MeshToUse = CylinderMesh;
			{
				float Radius = FMath::FRandRange(1.f, 2.5f);
				Scale = FVector(Radius, Radius, FMath::FRandRange(1.f, 3.f));
			}
			Height = Scale.Z * 50.f;
			break;

		case 2: // Tall pillar
			MeshToUse = CubeMesh;
			{
				float PillarSize = FMath::FRandRange(0.8f, 1.5f);
				Scale = FVector(PillarSize, PillarSize, FMath::FRandRange(3.f, 6.f));
			}
			Height = Scale.Z * 50.f;
			break;

		case 3: // Chamfer cube (rounded cover) - from Anima
		default:
			MeshToUse = ChamferCubeMesh ? ChamferCubeMesh : CubeMesh;
			Scale = FVector(FMath::FRandRange(1.5f, 3.f), FMath::FRandRange(1.5f, 3.f), FMath::FRandRange(1.f, 2.5f));
			Height = Scale.Z * 50.f;
			break;
		}

		FString Name = FString::Printf(TEXT("Obstacle_%d"), i);
		AStaticMeshActor* Obstacle = SpawnMeshActor(MeshToUse,
			FVector(RandX, RandY, Height),
			Scale,
			FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f),
			Name);

		if (Obstacle)
		{
			// Apply engine material or colored material
			if (ObstacleMats.Num() > 0 && FMath::RandBool())
			{
				int32 MatIndex = FMath::RandRange(0, ObstacleMats.Num() - 1);
				Obstacle->GetStaticMeshComponent()->SetMaterial(0, ObstacleMats[MatIndex]);
			}
			else
			{
				int32 ColorIndex = FMath::RandRange(0, ObstacleColors.Num() - 1);
				ApplyColorMaterial(Obstacle, ObstacleColors[ColorIndex]);
			}
		}
	}

	// Add some tall glowing accent pillars in corners for atmosphere
	FLinearColor GlowColor(0.8f, 0.2f, 0.0f); // Orange glow
	float CornerDist = HalfSize * 0.85f;
	TArray<FVector> CornerPositions = {
		FVector(CornerDist, CornerDist, 150.f),
		FVector(CornerDist, -CornerDist, 150.f),
		FVector(-CornerDist, CornerDist, 150.f),
		FVector(-CornerDist, -CornerDist, 150.f),
	};

	for (int32 i = 0; i < CornerPositions.Num(); i++)
	{
		AStaticMeshActor* Pillar = SpawnMeshActor(CylinderMesh,
			CornerPositions[i], FVector(0.5f, 0.5f, 3.f),
			FRotator::ZeroRotator, FString::Printf(TEXT("CornerPillar_%d"), i));
		ApplyColorMaterial(Pillar, GlowColor);
	}
}

// ==================== SKY ====================
void ALevelGenerator::GenerateSky()
{
	if (!SkySphere) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AStaticMeshActor* Sky = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(),
		FVector(0.f, 0.f, 0.f),
		FRotator::ZeroRotator,
		SpawnParams);

	if (Sky)
	{
		UStaticMeshComponent* MeshComp = Sky->GetStaticMeshComponent();
		MeshComp->SetStaticMesh(SkySphere);
		Sky->SetActorScale3D(FVector(100.f, 100.f, 100.f));
		MeshComp->SetMobility(EComponentMobility::Movable);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComp->CastShadow = false;

		// Apply sky color gradient
		if (BasicShapeMat)
		{
			UMaterialInstanceDynamic* SkyMat = UMaterialInstanceDynamic::Create(BasicShapeMat, Sky);
			SkyMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.1f, 0.15f, 0.3f)); // Deep blue sky
			MeshComp->SetMaterial(0, SkyMat);
		}
	}
}

// ==================== LIGHTING ====================
void ALevelGenerator::GenerateLighting()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Sun - warm directional light
	ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(
		ADirectionalLight::StaticClass(),
		FVector(0.f, 0.f, 5000.f),
		FRotator(-50.f, -30.f, 0.f),
		SpawnParams);

	if (Sun)
	{
		UDirectionalLightComponent* LightComp = Sun->FindComponentByClass<UDirectionalLightComponent>();
		if (LightComp)
		{
			LightComp->SetIntensity(4.f);
			LightComp->SetLightColor(FLinearColor(1.f, 0.92f, 0.8f)); // Warm sunlight
			LightComp->SetMobility(EComponentMobility::Movable);
			LightComp->CastShadows = true;
		}
	}

	// Sky light for ambient fill
	ASkyLight* SkyLight = GetWorld()->SpawnActor<ASkyLight>(
		ASkyLight::StaticClass(),
		FVector(0.f, 0.f, 3000.f),
		FRotator::ZeroRotator,
		SpawnParams);

	if (SkyLight)
	{
		USkyLightComponent* SkyComp = SkyLight->FindComponentByClass<USkyLightComponent>();
		if (SkyComp)
		{
			SkyComp->SetIntensity(1.5f);
			SkyComp->SetLightColor(FLinearColor(0.6f, 0.7f, 1.0f)); // Cool blue ambient
			SkyComp->SetMobility(EComponentMobility::Movable);
			SkyComp->RecaptureSky();
		}
	}

	// Atmospheric fog
	AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(
		AExponentialHeightFog::StaticClass(),
		FVector(0.f, 0.f, 0.f),
		FRotator::ZeroRotator,
		SpawnParams);

	if (Fog)
	{
		UExponentialHeightFogComponent* FogComp = Fog->FindComponentByClass<UExponentialHeightFogComponent>();
		if (FogComp)
		{
			FogComp->SetFogDensity(0.003f);
			FogComp->SetFogInscatteringColor(FLinearColor(0.4f, 0.45f, 0.6f)); // Blue-ish fog
			FogComp->SetMobility(EComponentMobility::Movable);
		}
	}
}

// ==================== PLAYER START ====================
void ALevelGenerator::GeneratePlayerStart()
{
	TArray<AActor*> ExistingStarts;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), ExistingStarts);
	if (ExistingStarts.Num() > 0) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	GetWorld()->SpawnActor<APlayerStart>(
		APlayerStart::StaticClass(),
		FVector(0.f, 0.f, 200.f),
		FRotator::ZeroRotator,
		SpawnParams);
}
