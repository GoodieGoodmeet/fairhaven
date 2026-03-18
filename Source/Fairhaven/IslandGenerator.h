// IslandGenerator.h — Procedural floating island generator for Fairhaven
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IslandGenerator.generated.h"

class UProceduralMeshComponent;

UENUM(BlueprintType)
enum class EIslandShape : uint8
{
    Round       UMETA(DisplayName="Round"),
    Elongated   UMETA(DisplayName="Elongated"),
    Crescent    UMETA(DisplayName="Crescent"),
    Star        UMETA(DisplayName="Star"),
    Irregular   UMETA(DisplayName="Irregular"),
    Archipelago UMETA(DisplayName="Archipelago")
};

UCLASS()
class FAIRHAVEN_API AIslandGenerator : public AActor
{
	GENERATED_BODY()

public:
	AIslandGenerator();

	// --- Grid ---
	UPROPERTY(EditAnywhere, Category="Island|Grid", meta=(ClampMin="3", ClampMax="120"))
	int32 Rings = 60;

	UPROPERTY(EditAnywhere, Category="Island|Grid", meta=(ClampMin="6", ClampMax="360"))
	int32 Segments = 80;

	UPROPERTY(EditAnywhere, Category="Island|Grid", meta=(ClampMin="100"))
	float Radius = 2000.0f;

	// --- Terrain ---
	UPROPERTY(EditAnywhere, Category="Island|Terrain")
	int32 Seed = 42;

	UPROPERTY(EditAnywhere, Category="Island|Terrain", meta=(ClampMin="0"))
	float MaxHeight = 500.0f;

	UPROPERTY(EditAnywhere, Category="Island|Terrain", meta=(ClampMin="0.0001"))
	float NoiseScale = 0.002f;

	UPROPERTY(EditAnywhere, Category="Island|Terrain", meta=(ClampMin="0.1", ClampMax="10"))
	float FalloffSteepness = 5.0f;

	UPROPERTY(EditAnywhere, Category="Island|Terrain", meta=(ClampMin="0", ClampMax="20"))
	int32 TerrainSmoothPasses = 5;

	// --- Shape ---
	UPROPERTY(EditAnywhere, Category="Island|Shape")
	EIslandShape IslandShape = EIslandShape::Round;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="1"))
	float ShapeVariation = 0.35f;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0.1"))
	float ShapeFrequency = 3.0f;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="1"))
	float Elongation = 0.0f;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="10"))
	int32 ShapeSmoothPasses = 3;

	// --- Cliff Edge ---
	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="1"))
	float CliffAmount = 0.8f;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0.5", ClampMax="0.95"))
	float CliffStart = 0.75f;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="5"))
	int32 BeachCount = 2;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="1"))
	float BeachConcavity = 0.6f;

	UPROPERTY(EditAnywhere, Category="Island|Shape", meta=(ClampMin="0", ClampMax="1"))
	float BeachPlateauWidth = 0.3f;

	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor SandColor = FLinearColor(0.90f, 0.82f, 0.60f, 1.0f);

	// --- Erosion ---
	UPROPERTY(EditAnywhere, Category="Island|Erosion", meta=(ClampMin="0", ClampMax="1"))
	float ErosionStrength = 0.4f;

	UPROPERTY(EditAnywhere, Category="Island|Erosion", meta=(ClampMin="0", ClampMax="300"))
	int32 ErosionIterations = 80;

	UPROPERTY(EditAnywhere, Category="Island|Erosion", meta=(ClampMin="5", ClampMax="100"))
	int32 ErosionDropletLifetime = 30;

	UPROPERTY(EditAnywhere, Category="Island|Erosion", meta=(ClampMin="0.01", ClampMax="1"))
	float ErosionRate = 0.3f;

	UPROPERTY(EditAnywhere, Category="Island|Erosion", meta=(ClampMin="0.01", ClampMax="1"))
	float DepositionRate = 0.3f;

	UPROPERTY(EditAnywhere, Category="Island|Erosion", meta=(ClampMin="0", ClampMax="0.5"))
	float ErosionInertia = 0.05f;

	// --- Plateaus ---
	UPROPERTY(EditAnywhere, Category="Island|Plateaus", meta=(ClampMin="0", ClampMax="5"))
	int32 PlateauCount = 1;

	UPROPERTY(EditAnywhere, Category="Island|Plateaus", meta=(ClampMin="0.1", ClampMax="0.9"))
	float PlateauRadius = 0.55f;

	UPROPERTY(EditAnywhere, Category="Island|Plateaus", meta=(ClampMin="1", ClampMax="30"))
	float PlateauEdgeSteepness = 10.0f;

	UPROPERTY(EditAnywhere, Category="Island|Plateaus", meta=(ClampMin="0"))
	float PlateauLift = 50.0f;

	UPROPERTY(EditAnywhere, Category="Island|Plateaus", meta=(ClampMin="0", ClampMax="0.5"))
	float PlateauShapeNoise = 0.2f;

	UPROPERTY(EditAnywhere, Category="Island|Plateaus", meta=(ClampMin="0", ClampMax="20"))
	int32 PlateauSmoothPasses = 3;

	// --- Colors ---
	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor GrassColorTop = FLinearColor(0.30f, 0.65f, 0.15f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor GrassColorBottom = FLinearColor(0.20f, 0.50f, 0.10f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor RockColorTop = FLinearColor(0.45f, 0.35f, 0.25f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor RockColorBottom = FLinearColor(0.30f, 0.22f, 0.15f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor ShoreColorTop = FLinearColor(0.85f, 0.78f, 0.55f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Colors")
	FLinearColor ShoreColorBottom = FLinearColor(0.70f, 0.60f, 0.40f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Colors", meta=(ClampMin="0", ClampMax="1"))
	float ShoreWidth = 0.15f;

	// --- Bottom Shell ---
	UPROPERTY(EditAnywhere, Category="Island|Bottom", meta=(ClampMin="0"))
	float BottomDepth = 600.0f;

	UPROPERTY(EditAnywhere, Category="Island|Bottom", meta=(ClampMin="0.1", ClampMax="10"))
	float BottomSteepness = 2.0f;

	UPROPERTY(EditAnywhere, Category="Island|Bottom")
	FLinearColor BottomColorTop = FLinearColor(0.40f, 0.32f, 0.22f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Bottom")
	FLinearColor BottomColorBottom = FLinearColor(0.25f, 0.18f, 0.12f, 1.0f);

	// --- High Lakes (on plateaus, shallow ponds) ---
	UPROPERTY(EditAnywhere, Category="Island|HighLakes", meta=(ClampMin="0", ClampMax="4"))
	int32 HighLakeCount = 1;

	UPROPERTY(EditAnywhere, Category="Island|HighLakes", meta=(ClampMin="0.03", ClampMax="0.3"))
	float HighLakeRadius = 0.06f;

	UPROPERTY(EditAnywhere, Category="Island|HighLakes", meta=(ClampMin="0"))
	float HighLakeDepth = 25.0f;

	UPROPERTY(EditAnywhere, Category="Island|HighLakes", meta=(ClampMin="0", ClampMax="20"))
	int32 HighLakeSmoothPasses = 6;

	// --- Low Lakes (in valleys, deeper) ---
	UPROPERTY(EditAnywhere, Category="Island|LowLakes", meta=(ClampMin="0", ClampMax="4"))
	int32 LowLakeCount = 1;

	UPROPERTY(EditAnywhere, Category="Island|LowLakes", meta=(ClampMin="0.03", ClampMax="0.3"))
	float LowLakeRadius = 0.08f;

	UPROPERTY(EditAnywhere, Category="Island|LowLakes", meta=(ClampMin="0"))
	float LowLakeDepth = 50.0f;

	UPROPERTY(EditAnywhere, Category="Island|LowLakes", meta=(ClampMin="0", ClampMax="20"))
	int32 LowLakeSmoothPasses = 6;

	// --- Water (shared) ---
	UPROPERTY(EditAnywhere, Category="Island|Water", meta=(ClampMin="0", ClampMax="100"))
	float LakeShoreWidth = 20.0f;

	UPROPERTY(EditAnywhere, Category="Island|Water")
	FLinearColor WaterColor = FLinearColor(0.15f, 0.45f, 0.65f, 0.7f);

	UPROPERTY(EditAnywhere, Category="Island|Water")
	FLinearColor WaterColorDeep = FLinearColor(0.05f, 0.20f, 0.40f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Water")
	FLinearColor WaterColorShallow = FLinearColor(0.15f, 0.55f, 0.70f, 1.0f);

	UPROPERTY(EditAnywhere, Category="Island|Water", meta=(ClampMin="10", ClampMax="500"))
	float WaterDepthFadeDistance = 40.0f;

	UPROPERTY(EditAnywhere, Category="Island|Water", meta=(ClampMin="0.1", ClampMax="5"))
	float WaterWaveSpeed = 1.0f;

	UPROPERTY(EditAnywhere, Category="Island|Water", meta=(ClampMin="0", ClampMax="2"))
	float WaterWaveScale = 0.8f;

	/** Number of segments for terrain-conforming lake edge (higher = smoother) */
	UPROPERTY(EditAnywhere, Category="Island|Water", meta=(ClampMin="16", ClampMax="96"))
	int32 LakeEdgeSegments = 48;

	// --- Rivers ---
	/** Width of the river */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="5", ClampMax="80"))
	float RiverWidth = 25.0f;

	/** Noise-based variation in river width (0 = constant, 1 = heavily varied) */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="0", ClampMax="1"))
	float RiverWidthVariation = 0.3f;

	/** Softness of the river bank transition (0 = hard edge, 2 = very soft) */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="0", ClampMax="2"))
	float RiverBankSoftness = 0.5f;

	/** How deep to carve the river bed */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="1", ClampMax="50"))
	float RiverDepth = 15.0f;

	/** How much to offset the river path for organic curves */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="0", ClampMax="1"))
	float RiverMeander = 0.3f;

	/** Minimum slope ratio to trigger a waterfall (height/distance) */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="0.1", ClampMax="2.0"))
	float WaterfallThreshold = 0.4f;

	/** Size of the collection basin at the bottom of each waterfall */
	UPROPERTY(EditAnywhere, Category="Island|Rivers", meta=(ClampMin="10", ClampMax="150"))
	float WaterfallBasinSize = 70.0f;

	/** Color for waterfall sections */
	UPROPERTY(EditAnywhere, Category="Island|Rivers")
	FLinearColor WaterfallColor = FLinearColor(0.85f, 0.92f, 1.0f, 0.9f);

	// --- Cliff Profile ---
	/** Vertical subdivisions for cliff detail (higher = smoother profile) */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="4", ClampMax="32"))
	int32 CliffSteps = 20;

	/** How much the cliff bulges outward at the top (overhang) */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="1"))
	float CliffOverhang = 0.4f;

	/** How deep the undercut carves inward in the middle */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="1"))
	float CliffUndercut = 0.3f;

	/** How much the cliff tapers inward at the bottom */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="1"))
	float CliffTaper = 0.2f;

	/** Number of horizontal rock ledges on the cliff wall */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="5"))
	int32 CliffLedgeCount = 2;

	/** How far ledges protrude from the cliff face */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="5", ClampMax="80"))
	float CliffLedgeDepth = 25.0f;

	/** Width (vertical extent) of each ledge */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0.02", ClampMax="0.15"))
	float CliffLedgeWidth = 0.06f;

	/** Color for moss patches on north-facing cliff surfaces */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs")
	FLinearColor CliffMossColor = FLinearColor(0.15f, 0.35f, 0.10f, 1.0f);

	/** How much moss appears on the cliff (0 = none, 1 = heavy) */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="1"))
	float CliffMossAmount = 0.4f;

	/** Number of visible horizontal rock strata layers */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="8"))
	int32 CliffStrataCount = 4;

	/** Color variation between strata layers */
	UPROPERTY(EditAnywhere, Category="Island|Cliffs", meta=(ClampMin="0", ClampMax="0.3"))
	float CliffStrataVariation = 0.12f;

	// --- Polish ---
	/** How much the terrain overhangs the cliff edge */
	UPROPERTY(EditAnywhere, Category="Island|Polish", meta=(ClampMin="0", ClampMax="50"))
	float EdgeOverhang = 15.0f;

	/** Noise roughness at the cliff-terrain transition */
	UPROPERTY(EditAnywhere, Category="Island|Polish", meta=(ClampMin="0", ClampMax="30"))
	float EdgeNoise = 8.0f;

	/** UV tiling scale for world-space UVs (lower = larger texture tiles) */
	UPROPERTY(EditAnywhere, Category="Island|Polish", meta=(ClampMin="0.0001", ClampMax="0.01"))
	float UVScale = 0.001f;

	UPROPERTY(EditAnywhere, Category="Island|Polish", meta=(ClampMin="0", ClampMax="1"))
	float CliffRoughness = 0.0f;

	UPROPERTY(EditAnywhere, Category="Island|Polish", meta=(ClampMin="0"))
	float DetailNoiseScale = 0.01f;

	UPROPERTY(EditAnywhere, Category="Island|Polish", meta=(ClampMin="0"))
	float DetailNoiseStrength = 0.0f;

	// --- Rebuild ---
	UPROPERTY(EditAnywhere, Category="Island")
	bool bAutoRebuild = true;

	UFUNCTION(CallInEditor, Category="Island")
	void Rebuild();

	/** Derive ALL parameters deterministically from the current Seed, then rebuild */
	UFUNCTION(CallInEditor, Category="Island")
	void GenerateFromSeed();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> TopMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> CliffMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> BottomMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> WaterMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> RiverMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> VertexColorMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> WaterMaterial;

	// ---- Vertex metadata for downstream systems (foliage, gameplay, etc.) ----
	// Indexed per top-mesh vertex: [0] = center, [1..Rings*Segments] = grid
	struct FVertexMeta
	{
		float Slope = 1.0f;          // 1 = flat, 0 = vertical wall
		float ShoreBlend = 0.0f;     // 0 = inland, 1 = island edge shore
		float LakeShoreBlend = 0.0f; // 0 = far from lake, 1 = at lake edge
		float RiverBlend = 0.0f;     // 0 = far from river, 1 = in river corridor
		float PlateauBlend = 0.0f;   // 0 = off plateau, 1 = on plateau center
		float HeightNorm = 0.0f;     // 0 = sea level, 1 = max height
		float BeachBlend = 0.0f;     // 0 = not beach, 1 = center of beach
	};
	TArray<FVertexMeta> TopVertexMeta;

	// Indexed per cliff-mesh vertex: [step * Segments + seg]
	struct FCliffVertexMeta
	{
		float MossFactor = 0.0f;     // 0 = bare rock, 1 = full moss
		float LedgeFactor = 0.0f;    // 0 = normal wall, 1 = ledge surface
		float StrataValue = 0.0f;    // -1..1 strata layer wave
		float Weathering = 0.0f;     // 0 = clean, 1 = heavily weathered
		float DepthT = 0.0f;         // 0 = cliff top, 1 = cliff bottom
	};
	TArray<FCliffVertexMeta> CliffVertexMeta;

	// Internal data
	TArray<float> PerSegmentRadius;

	struct FPlateauInfo
	{
		FVector2D Center;
		float EffectiveRadius;
		float Height;
	};
	TArray<FPlateauInfo> DetectedPlateaus;

	struct FLakeInfo
	{
		FVector2D Center;
		float WaterZ;
		float BasinRadius;
		TArray<int32> BasinVertices;
	};
	TArray<FLakeInfo> DetectedLakes;

	struct FRiverPoint
	{
		FVector Position;
		bool bIsWaterfall = false;
	};
	struct FRiverPath
	{
		TArray<FRiverPoint> Points;
		int32 SourceLakeIdx;
		int32 TargetLakeIdx;
	};
	TArray<FRiverPath> Rivers;

	void GenerateIsland();
	void BuildTopMesh();
	void BuildCliffWalls();
	void BuildBottomMesh();
	void BuildWaterMesh();
	void ComputeRiverPaths(const TArray<FVector>& Vertices);
	void CarveRiverBeds(TArray<FVector>& Vertices);
	void BuildRiverMesh();

	// Helpers
	void ComputePerSegmentRadii(const class FSimplexNoise& Noise);
	float ComputeHeight(float WorldX, float WorldY, float NormR, const class FSimplexNoise& Noise) const;
	void ApplyPlateaus(TArray<FVector>& Vertices, const class FSimplexNoise& Noise);
	void FindAndCarveLakes(TArray<FVector>& Vertices, const class FSimplexNoise& Noise);
	float ComputeBeachFactor(float Angle, const class FSimplexNoise& Noise) const;
	void ApplyBeachProfile(TArray<FVector>& Vertices, const class FSimplexNoise& Noise);
	void ApplyHydraulicErosion(TArray<FVector>& Vertices, const class FSimplexNoise& Noise);
	FColor ComputeVertexColor(const FVector& Position, const FVector& Normal, float NormR, float MaxH, const class FSimplexNoise& Noise) const;
	FColor ComputeBottomColor(const FVector& Position, float NormR) const;
	void SmoothHeights(TArray<FVector>& Vertices, int32 Passes) const;
	void ComputeSmoothNormals(const TArray<FVector>& Vertices, const TArray<int32>& Triangles, TArray<FVector>& Normals) const;

	void CreateVertexColorMaterial();
	void CreateWaterMaterial();
	UTexture2D* GenerateWaterNormalMap();

	UPROPERTY()
	TObjectPtr<UTexture2D> WaterNormalTexture;

	int32 VertexIndex(int32 Ring, int32 Seg) const;
};
