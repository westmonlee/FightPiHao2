#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGenerator.generated.h"

class UStaticMeshComponent;
class AStaticMeshActor;

UCLASS()
class FIGHTPIHAO2_API ALevelGenerator : public AActor
{
	GENERATED_BODY()

public:
	ALevelGenerator();

	virtual void BeginPlay() override;

	// Editor-callable: generate the whole level (floor, walls, obstacles, sky, lighting, PlayerStart).
	// Used by the bake Python script to persist the layout into MainMap.
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Level")
	void GenerateAll();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float ArenaSize = 8000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float WallHeight = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 NumObstacles = 15;

protected:
	void GenerateFloor();
	void GenerateWalls();
	void GenerateObstacles();
	void GenerateLighting();
	void GenerateSky();
	void GeneratePlayerStart();

	UPROPERTY()
	USceneComponent* SceneRoot;

	// Meshes
	UStaticMesh* CubeMesh;
	UStaticMesh* CylinderMesh;
	UStaticMesh* SphereMesh;
	UStaticMesh* PlaneMesh;
	UStaticMesh* SkySphere;
	UStaticMesh* ChamferCubeMesh;   // Anima rounded cube

	// Engine Materials
	UMaterialInterface* GridMaterial;
	UMaterialInterface* BasicAsset01;
	UMaterialInterface* BasicAsset02;
	UMaterialInterface* BasicAsset03;
	UMaterialInterface* BasicShapeMat;
	UMaterialInterface* EmissiveMat;

	// Anima LevelPrototyping Materials
	UMaterialInterface* ProtoGridGray;
	UMaterialInterface* ProtoGridDark;
	UMaterialInterface* SolidBlueMat;
	UMaterialInterface* SolidMat;

	AStaticMeshActor* SpawnMeshActor(UStaticMesh* Mesh, FVector Location, FVector Scale, FRotator Rotation, FString Name);
	void ApplyColorMaterial(AStaticMeshActor* Actor, FLinearColor Color, float Metallic = 0.f, float Roughness = 0.5f);
};
