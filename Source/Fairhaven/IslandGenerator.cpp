// IslandGenerator.cpp — Full procedural floating island generator
#include "IslandGenerator.h"
#include "SimplexNoise.h"
#include "ProceduralMeshComponent.h"
#include "Materials/Material.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#if WITH_EDITOR
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionPanner.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionOneMinus.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#endif

AIslandGenerator::AIslandGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	TopMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TopMesh"));
	TopMesh->SetupAttachment(Root);

	CliffMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CliffMesh"));
	CliffMesh->SetupAttachment(Root);

	BottomMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BottomMesh"));
	BottomMesh->SetupAttachment(Root);

	WaterMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WaterMesh"));
	WaterMesh->SetupAttachment(Root);

	RiverMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RiverMesh"));
	RiverMesh->SetupAttachment(Root);
}

void AIslandGenerator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (bAutoRebuild)
	{
		GenerateIsland();
	}
}

#if WITH_EDITOR
void AIslandGenerator::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (bAutoRebuild && Event.Property)
	{
		GenerateIsland();
	}
}
#endif

void AIslandGenerator::Rebuild()
{
	GenerateIsland();
}

void AIslandGenerator::GenerateFromSeed()
{
	FRandomStream RNG(Seed);

	// --- Shape ---
	IslandShape = (EIslandShape)RNG.RandRange(0, (int32)EIslandShape::Archipelago);
	Radius = RNG.FRandRange(1500.0f, 3500.0f);
	ShapeVariation = RNG.FRandRange(0.15f, 0.5f);
	ShapeFrequency = RNG.FRandRange(1.5f, 5.0f);
	Elongation = (IslandShape == EIslandShape::Elongated) ? RNG.FRandRange(0.3f, 0.7f) : RNG.FRandRange(0.0f, 0.2f);
	ShapeSmoothPasses = RNG.RandRange(2, 5);

	// --- Terrain ---
	MaxHeight = RNG.FRandRange(300.0f, 700.0f);
	NoiseScale = RNG.FRandRange(0.001f, 0.004f);
	FalloffSteepness = RNG.FRandRange(2.0f, 7.0f);
	TerrainSmoothPasses = RNG.RandRange(3, 8);

	// --- Cliff Edge ---
	CliffAmount = RNG.FRandRange(0.5f, 0.95f);
	CliffStart = RNG.FRandRange(0.65f, 0.85f);
	BeachCount = RNG.RandRange(1, 4);
	BeachConcavity = RNG.FRandRange(0.3f, 0.8f);
	BeachPlateauWidth = RNG.FRandRange(0.15f, 0.5f);

	// --- Erosion ---
	ErosionStrength = RNG.FRandRange(0.1f, 0.6f);
	ErosionIterations = RNG.RandRange(40, 150);
	ErosionDropletLifetime = RNG.RandRange(15, 40);
	ErosionRate = RNG.FRandRange(0.15f, 0.5f);
	DepositionRate = RNG.FRandRange(0.15f, 0.5f);
	ErosionInertia = RNG.FRandRange(0.02f, 0.15f);

	// --- Plateaus ---
	PlateauCount = RNG.RandRange(1, 3);
	PlateauRadius = RNG.FRandRange(0.3f, 0.7f);
	PlateauEdgeSteepness = RNG.FRandRange(5.0f, 20.0f);
	PlateauLift = RNG.FRandRange(20.0f, 100.0f);
	PlateauShapeNoise = RNG.FRandRange(0.1f, 0.4f);
	PlateauSmoothPasses = RNG.RandRange(2, 6);

	// --- Bottom Shell ---
	BottomDepth = RNG.FRandRange(400.0f, 800.0f);
	BottomSteepness = RNG.FRandRange(1.0f, 4.0f);

	// --- Lakes ---
	HighLakeCount = RNG.RandRange(0, 2);
	HighLakeRadius = RNG.FRandRange(0.04f, 0.15f);
	HighLakeDepth = RNG.FRandRange(15.0f, 40.0f);
	HighLakeSmoothPasses = RNG.RandRange(4, 8);

	LowLakeCount = RNG.RandRange(0, 2);
	LowLakeRadius = RNG.FRandRange(0.05f, 0.2f);
	LowLakeDepth = RNG.FRandRange(30.0f, 80.0f);
	LowLakeSmoothPasses = RNG.RandRange(4, 8);

	LakeShoreWidth = RNG.FRandRange(10.0f, 40.0f);

	// --- Rivers ---
	RiverWidth = RNG.FRandRange(15.0f, 45.0f);
	RiverWidthVariation = RNG.FRandRange(0.1f, 0.5f);
	RiverBankSoftness = RNG.FRandRange(0.2f, 1.0f);
	RiverDepth = RNG.FRandRange(8.0f, 25.0f);
	RiverMeander = RNG.FRandRange(0.1f, 0.6f);
	WaterfallThreshold = RNG.FRandRange(0.2f, 0.8f);
	WaterfallBasinSize = RNG.FRandRange(40.0f, 100.0f);

	// --- Cliff Profile ---
	CliffSteps = RNG.RandRange(12, 24);
	CliffOverhang = RNG.FRandRange(0.1f, 0.6f);
	CliffUndercut = RNG.FRandRange(0.1f, 0.5f);
	CliffTaper = RNG.FRandRange(0.05f, 0.35f);
	CliffLedgeCount = RNG.RandRange(0, 4);
	CliffLedgeDepth = RNG.FRandRange(10.0f, 50.0f);
	CliffLedgeWidth = RNG.FRandRange(0.03f, 0.1f);
	CliffMossAmount = RNG.FRandRange(0.1f, 0.6f);
	CliffStrataCount = RNG.RandRange(2, 6);
	CliffStrataVariation = RNG.FRandRange(0.05f, 0.2f);

	// --- Polish ---
	EdgeOverhang = RNG.FRandRange(5.0f, 25.0f);
	EdgeNoise = RNG.FRandRange(3.0f, 15.0f);
	CliffRoughness = RNG.FRandRange(0.0f, 0.4f);
	DetailNoiseScale = RNG.FRandRange(0.005f, 0.02f);
	DetailNoiseStrength = RNG.FRandRange(0.0f, 15.0f);

	UVScale = RNG.FRandRange(0.0005f, 0.003f);

	// Grid stays fixed (Rings, Segments affect performance, not aesthetics)
	// Colors stay at defaults (will be handled by biome system later)
	// Water parameters stay at defaults (will be handled by water system later)

	GenerateIsland();
}

// ============================================================
// Material Creation
// ============================================================

void AIslandGenerator::CreateVertexColorMaterial()
{
	// Try loading saved asset first
	VertexColorMaterial = LoadObject<UMaterial>(nullptr,
		TEXT("/Game/Island/M_IslandVertexColor.M_IslandVertexColor"));
	if (VertexColorMaterial) return;

#if WITH_EDITOR
	UPackage* Package = CreatePackage(TEXT("/Game/Island/M_IslandVertexColor"));
	Package->FullyLoad();

	UMaterial* Mat = NewObject<UMaterial>(Package, TEXT("M_IslandVertexColor"), RF_Public | RF_Standalone);

	UMaterialExpressionVertexColor* VCExpr = NewObject<UMaterialExpressionVertexColor>(Mat);
	Mat->GetExpressionCollection().AddExpression(VCExpr);
	Mat->GetEditorOnlyData()->BaseColor.Connect(0, VCExpr);
	Mat->SetShadingModel(MSM_DefaultLit);
	Mat->PostEditChange();

	FAssetRegistryModule::AssetCreated(Mat);
	Package->MarkPackageDirty();

	FString Filename = FPackageName::LongPackageNameToFilename(
		TEXT("/Game/Island/M_IslandVertexColor"), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	UPackage::SavePackage(Package, Mat, *Filename, SaveArgs);

	VertexColorMaterial = Mat;
#endif
}

// ============================================================
// Water Normal Map Generation
// ============================================================

UTexture2D* AIslandGenerator::GenerateWaterNormalMap()
{
	// Try loading saved asset first
	UTexture2D* Existing = LoadObject<UTexture2D>(nullptr,
		TEXT("/Game/Island/T_WaterNormal.T_WaterNormal"));
	if (Existing) return Existing;

#if WITH_EDITOR
	const int32 Res = 512;
	TArray<FColor> Pixels;
	Pixels.SetNum(Res * Res);

	// Layered sine waves for tileable water ripples
	// Each layer: direction, frequency, amplitude
	struct FWaveLayer
	{
		float DirX, DirY, Freq, Amp;
	};
	const FWaveLayer WaveLayers[] = {
		{  1.0f,  0.0f,  2.0f, 0.35f },  // broad horizontal
		{  0.0f,  1.0f,  3.0f, 0.25f },  // broad vertical
		{  0.7f,  0.7f,  5.0f, 0.18f },  // medium diagonal
		{ -0.6f,  0.8f,  7.0f, 0.12f },  // medium counter-diagonal
		{  1.0f,  0.3f, 11.0f, 0.08f },  // fine detail 1
		{ -0.3f,  1.0f, 13.0f, 0.06f },  // fine detail 2
		{  0.9f, -0.4f, 17.0f, 0.04f },  // very fine 1
		{ -0.5f, -0.9f, 19.0f, 0.03f },  // very fine 2
	};
	const int32 NumLayers = UE_ARRAY_COUNT(WaveLayers);

	for (int32 Y = 0; Y < Res; Y++)
	{
		for (int32 X = 0; X < Res; X++)
		{
			float U = (float)X / (float)Res;
			float V = (float)Y / (float)Res;

			// Accumulate height derivatives (dH/dU, dH/dV) for normal computation
			float dHdU = 0.0f;
			float dHdV = 0.0f;

			for (int32 L = 0; L < NumLayers; L++)
			{
				const FWaveLayer& W = WaveLayers[L];
				float Phase = (U * W.DirX + V * W.DirY) * W.Freq * 2.0f * PI;
				float CosPhase = FMath::Cos(Phase);

				// Partial derivatives of sin wave
				dHdU += W.Amp * CosPhase * W.Freq * 2.0f * PI * W.DirX;
				dHdV += W.Amp * CosPhase * W.Freq * 2.0f * PI * W.DirY;
			}

			// Normal from height derivatives: N = normalize(-dH/dU, -dH/dV, 1)
			FVector N(-dHdU, -dHdV, 1.0f);
			N.Normalize();

			// Encode to [0,255]: tangent-space normal, (0.5, 0.5, 1.0) = flat
			uint8 R = (uint8)FMath::Clamp((int32)((N.X * 0.5f + 0.5f) * 255.0f), 0, 255);
			uint8 G = (uint8)FMath::Clamp((int32)((N.Y * 0.5f + 0.5f) * 255.0f), 0, 255);
			uint8 B = (uint8)FMath::Clamp((int32)((N.Z * 0.5f + 0.5f) * 255.0f), 0, 255);

			Pixels[Y * Res + X] = FColor(R, G, B, 255);
		}
	}

	// Create texture asset
	UPackage* Package = CreatePackage(TEXT("/Game/Island/T_WaterNormal"));
	Package->FullyLoad();

	UTexture2D* Tex = NewObject<UTexture2D>(Package, TEXT("T_WaterNormal"), RF_Public | RF_Standalone);
	Tex->CompressionSettings = TC_Normalmap;
	Tex->SRGB = false;
	Tex->LODGroup = TEXTUREGROUP_WorldNormalMap;
	Tex->AddressX = TA_Wrap;
	Tex->AddressY = TA_Wrap;

	// Set up platform data
	FTexturePlatformData* PlatformData = new FTexturePlatformData();
	PlatformData->SizeX = Res;
	PlatformData->SizeY = Res;
	PlatformData->PixelFormat = PF_B8G8R8A8;
	Tex->SetPlatformData(PlatformData);

	// Create mip 0
	FTexture2DMipMap* Mip = new FTexture2DMipMap();
	PlatformData->Mips.Add(Mip);
	Mip->SizeX = Res;
	Mip->SizeY = Res;
	Mip->BulkData.Lock(LOCK_READ_WRITE);
	void* Data = Mip->BulkData.Realloc(Res * Res * 4);
	FMemory::Memcpy(Data, Pixels.GetData(), Res * Res * 4);
	Mip->BulkData.Unlock();

	Tex->Source.Init(Res, Res, 1, 1, TSF_BGRA8, (const uint8*)Pixels.GetData());
	Tex->UpdateResource();
	Tex->PostEditChange();

	FAssetRegistryModule::AssetCreated(Tex);
	Package->MarkPackageDirty();

	FString Filename = FPackageName::LongPackageNameToFilename(
		TEXT("/Game/Island/T_WaterNormal"), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	UPackage::SavePackage(Package, Tex, *Filename, SaveArgs);

	return Tex;
#else
	return nullptr;
#endif
}

// ============================================================
// Water Material Creation
// ============================================================

void AIslandGenerator::CreateWaterMaterial()
{
#if WITH_EDITOR
	// Always recreate in editor so parameter changes take effect
	UPackage* Package = CreatePackage(TEXT("/Game/Island/M_IslandWater"));
	Package->FullyLoad();

	UMaterial* Mat = NewObject<UMaterial>(Package, TEXT("M_IslandWater"), RF_Public | RF_Standalone);
	Mat->SetShadingModel(MSM_DefaultLit);
	Mat->TwoSided = false;
	// NOTE: BlendMode set AFTER connections — setting Translucent before connections
	// causes UE 5.7 Substrate to disconnect the legacy output pins

	auto AddExpr = [&](UMaterialExpression* Expr, int32 X, int32 Y) {
		Expr->MaterialExpressionEditorX = X;
		Expr->MaterialExpressionEditorY = Y;
		Mat->GetExpressionCollection().AddExpression(Expr);
	};

	// =============================================
	// Row 1: Base Color (depth-based deep/shallow)
	// =============================================

	auto* DeepColor = NewObject<UMaterialExpressionVectorParameter>(Mat);
	DeepColor->ParameterName = TEXT("DeepColor");
	DeepColor->DefaultValue = WaterColorDeep;
	AddExpr(DeepColor, -800, -200);

	auto* ShallowColor = NewObject<UMaterialExpressionVectorParameter>(Mat);
	ShallowColor->ParameterName = TEXT("ShallowColor");
	ShallowColor->DefaultValue = WaterColorShallow;
	AddExpr(ShallowColor, -800, -50);

	auto* DepthFade = NewObject<UMaterialExpressionDepthFade>(Mat);
	DepthFade->FadeDistanceDefault = WaterDepthFadeDistance;
	AddExpr(DepthFade, -600, 100);

	auto* ColorLerp = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
	ColorLerp->A.Connect(0, DeepColor);
	ColorLerp->B.Connect(0, ShallowColor);
	ColorLerp->Alpha.Connect(0, DepthFade);
	AddExpr(ColorLerp, -400, -100);

	Mat->GetEditorOnlyData()->BaseColor.Connect(0, ColorLerp);

	// =============================================
	// Row 2: Fresnel → Emissive (rim highlight)
	// =============================================

	auto* Fresnel = NewObject<UMaterialExpressionFresnel>(Mat);
	Fresnel->Exponent = 3.0f;
	Fresnel->BaseReflectFraction = 0.04f;
	AddExpr(Fresnel, -600, 250);

	auto* FresnelMul = NewObject<UMaterialExpressionMultiply>(Mat);
	FresnelMul->A.Connect(0, Fresnel);
	FresnelMul->B.Connect(0, ShallowColor);
	AddExpr(FresnelMul, -400, 250);

	auto* FresnelScale = NewObject<UMaterialExpressionConstant>(Mat);
	FresnelScale->R = 0.4f;
	AddExpr(FresnelScale, -400, 350);

	auto* EmissiveResult = NewObject<UMaterialExpressionMultiply>(Mat);
	EmissiveResult->A.Connect(0, FresnelMul);
	EmissiveResult->B.Connect(0, FresnelScale);
	AddExpr(EmissiveResult, -200, 280);

	Mat->GetEditorOnlyData()->EmissiveColor.Connect(0, EmissiveResult);

	// =============================================
	// Row 3: Normal map (two panning layers)
	// =============================================

	WaterNormalTexture = GenerateWaterNormalMap();

	if (WaterNormalTexture)
	{
		// Layer 1
		auto* TexCoord1 = NewObject<UMaterialExpressionTextureCoordinate>(Mat);
		TexCoord1->UTiling = 3.0f;
		TexCoord1->VTiling = 3.0f;
		AddExpr(TexCoord1, -1000, 500);

		auto* Panner1 = NewObject<UMaterialExpressionPanner>(Mat);
		Panner1->SpeedX = 0.03f * WaterWaveSpeed;
		Panner1->SpeedY = 0.02f * WaterWaveSpeed;
		Panner1->Coordinate.Connect(0, TexCoord1);
		AddExpr(Panner1, -800, 500);

		auto* TexSample1 = NewObject<UMaterialExpressionTextureSample>(Mat);
		TexSample1->Texture = WaterNormalTexture;
		TexSample1->SamplerType = SAMPLERTYPE_Normal;
		TexSample1->Coordinates.Connect(0, Panner1);
		AddExpr(TexSample1, -600, 500);

		// Layer 2 (different scale + counter-direction)
		auto* TexCoord2 = NewObject<UMaterialExpressionTextureCoordinate>(Mat);
		TexCoord2->UTiling = 5.0f;
		TexCoord2->VTiling = 5.0f;
		AddExpr(TexCoord2, -1000, 700);

		auto* Panner2 = NewObject<UMaterialExpressionPanner>(Mat);
		Panner2->SpeedX = -0.025f * WaterWaveSpeed;
		Panner2->SpeedY = 0.035f * WaterWaveSpeed;
		Panner2->Coordinate.Connect(0, TexCoord2);
		AddExpr(Panner2, -800, 700);

		auto* TexSample2 = NewObject<UMaterialExpressionTextureSample>(Mat);
		TexSample2->Texture = WaterNormalTexture;
		TexSample2->SamplerType = SAMPLERTYPE_Normal;
		TexSample2->Coordinates.Connect(0, Panner2);
		AddExpr(TexSample2, -600, 700);

		// Blend: add both normal samples, scale by wave intensity
		auto* NormalAdd = NewObject<UMaterialExpressionAdd>(Mat);
		NormalAdd->A.Connect(0, TexSample1);
		NormalAdd->B.Connect(0, TexSample2);
		AddExpr(NormalAdd, -400, 600);

		auto* WaveScaleConst = NewObject<UMaterialExpressionConstant>(Mat);
		WaveScaleConst->R = WaterWaveScale;
		AddExpr(WaveScaleConst, -400, 750);

		auto* NormalResult = NewObject<UMaterialExpressionMultiply>(Mat);
		NormalResult->A.Connect(0, NormalAdd);
		NormalResult->B.Connect(0, WaveScaleConst);
		AddExpr(NormalResult, -200, 630);

		Mat->GetEditorOnlyData()->Normal.Connect(0, NormalResult);
	}

	// =============================================
	// Row 4: Opacity (depth-based)
	// =============================================

	auto* OneMinusDepth = NewObject<UMaterialExpressionOneMinus>(Mat);
	OneMinusDepth->Input.Connect(0, DepthFade);
	AddExpr(OneMinusDepth, -600, 900);

	auto* OpacityMin = NewObject<UMaterialExpressionConstant>(Mat);
	OpacityMin->R = 0.4f;
	AddExpr(OpacityMin, -600, 1000);

	auto* OpacityMax = NewObject<UMaterialExpressionConstant>(Mat);
	OpacityMax->R = 0.9f;
	AddExpr(OpacityMax, -600, 1060);

	auto* OpacityLerp = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
	OpacityLerp->A.Connect(0, OpacityMin);
	OpacityLerp->B.Connect(0, OpacityMax);
	OpacityLerp->Alpha.Connect(0, OneMinusDepth);
	AddExpr(OpacityLerp, -400, 950);

	Mat->GetEditorOnlyData()->Opacity.Connect(0, OpacityLerp);

	// Set translucent AFTER all connections are made
	Mat->BlendMode = BLEND_Translucent;

	// Compile and save
	Mat->PostEditChange();

	FAssetRegistryModule::AssetCreated(Mat);
	Package->MarkPackageDirty();

	FString Filename = FPackageName::LongPackageNameToFilename(
		TEXT("/Game/Island/M_IslandWater"), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	UPackage::SavePackage(Package, Mat, *Filename, SaveArgs);

	WaterMaterial = Mat;
#else
	// Runtime: load saved asset
	WaterMaterial = LoadObject<UMaterial>(nullptr,
		TEXT("/Game/Island/M_IslandWater.M_IslandWater"));
#endif
}

// ============================================================
// Grid Indexing
// ============================================================

int32 AIslandGenerator::VertexIndex(int32 Ring, int32 Seg) const
{
	if (Ring == 0) return 0;
	return 1 + (Ring - 1) * Segments + (Seg % Segments);
}

// ============================================================
// Phase 3: Per-Segment Radii (organic coastline)
// ============================================================

void AIslandGenerator::ComputePerSegmentRadii(const FSimplexNoise& Noise)
{
	PerSegmentRadius.SetNum(Segments);

	for (int32 s = 0; s < Segments; s++)
	{
		float Angle = (float)s / (float)Segments * 2.0f * PI;

		// Shape template modifier
		float ShapeMod = 1.0f;
		switch (IslandShape)
		{
		case EIslandShape::Round:
			// No modification
			break;
		case EIslandShape::Elongated:
			ShapeMod = 1.0f + 0.4f * FMath::Abs(FMath::Cos(Angle));
			break;
		case EIslandShape::Crescent:
		{
			float CrescentAngle = Noise.Noise2D(Seed * 0.7f, 123.0f) * PI * 2.0f;
			float CrescentFactor = FMath::Max(0.0f, FMath::Cos(Angle - CrescentAngle));
			ShapeMod = 1.0f - 0.35f * CrescentFactor * CrescentFactor;
			break;
		}
		case EIslandShape::Star:
		{
			int32 StarPoints = 4 + FMath::Abs((int32)(Noise.Noise2D(Seed * 0.3f, 456.0f) * 3.0f));
			ShapeMod = 1.0f + 0.3f * FMath::Cos(Angle * StarPoints);
			break;
		}
		case EIslandShape::Irregular:
		{
			float N1 = Noise.Noise2D(FMath::Cos(Angle * 2.0f) * 8.0f + 200.0f, FMath::Sin(Angle * 2.0f) * 8.0f);
			float N2 = Noise.Noise2D(FMath::Cos(Angle * 5.0f) * 8.0f + 400.0f, FMath::Sin(Angle * 5.0f) * 8.0f);
			float N3 = Noise.Noise2D(FMath::Cos(Angle * 9.0f) * 8.0f + 600.0f, FMath::Sin(Angle * 9.0f) * 8.0f);
			ShapeMod = 1.0f + 0.3f * N1 + 0.15f * N2 + 0.08f * N3;
			break;
		}
		case EIslandShape::Archipelago:
		{
			// Smaller base, with gaussian lobes
			ShapeMod = 0.55f;
			int32 LobeCount = 3 + FMath::Abs((int32)(Noise.Noise2D(Seed * 0.5f, 789.0f) * 2.0f));
			for (int32 L = 0; L < LobeCount; L++)
			{
				float LobeAngle = (float)L / LobeCount * 2.0f * PI + Noise.Noise2D(L * 50.0f, Seed * 0.2f) * 0.5f;
				float LobePeak = 0.6f + FMath::Abs(Noise.Noise2D(L * 100.0f, 0.0f)) * 0.4f;
				float LobeWidth = 0.3f + FMath::Abs(Noise.Noise2D(L * 77.0f, 0.0f)) * 0.2f;
				float AngDist = FMath::FindDeltaAngleRadians(Angle, LobeAngle);
				ShapeMod += LobePeak * FMath::Exp(-AngDist * AngDist / (LobeWidth * LobeWidth));
			}
			break;
		}
		}

		// Apply shape modifier to base radius before noise
		float R = Radius * ShapeMod;

		// Shape noise sampled on a unit circle
		float Nx = FMath::Cos(Angle * ShapeFrequency) * 10.0f;
		float Ny = FMath::Sin(Angle * ShapeFrequency) * 10.0f;
		float ShapeNoise = Noise.Noise2D(Nx + 100.0f, Ny + 100.0f); // offset to avoid origin symmetry

		R = R * (1.0f + ShapeVariation * ShapeNoise);

		// Elongation
		if (Elongation > 0.0f)
		{
			float AxisFactor = FMath::Abs(FMath::Cos(Angle));
			R *= FMath::Lerp(1.0f, 1.0f + Elongation * 0.5f, AxisFactor);
		}

		PerSegmentRadius[s] = R;
	}

	// Smoothing passes
	for (int32 Pass = 0; Pass < ShapeSmoothPasses; Pass++)
	{
		TArray<float> Smoothed;
		Smoothed.SetNum(Segments);
		for (int32 s = 0; s < Segments; s++)
		{
			int32 Prev = (s - 1 + Segments) % Segments;
			int32 Next = (s + 1) % Segments;
			Smoothed[s] = PerSegmentRadius[Prev] * 0.25f + PerSegmentRadius[s] * 0.5f + PerSegmentRadius[Next] * 0.25f;
		}
		PerSegmentRadius = MoveTemp(Smoothed);
	}
}

// ============================================================
// Beach Factor Helper
// ============================================================

float AIslandGenerator::ComputeBeachFactor(float Angle, const FSimplexNoise& Noise) const
{
	float BeachFactor = 0.0f;
	if (BeachCount > 0)
	{
		for (int32 b = 0; b < BeachCount; b++)
		{
			float BeachAngle = Noise.Noise2D(b * 50.0f + 123.0f, Seed * 0.3f) * PI * 2.0f;
			float BeachWidth = 0.3f + FMath::Abs(Noise.Noise2D(b * 77.0f, 0.0f)) * 0.3f;
			float AngleDist = FMath::Abs(FMath::FindDeltaAngleRadians(Angle, BeachAngle));
			float Beach = 1.0f - FMath::Clamp(AngleDist / BeachWidth, 0.0f, 1.0f);
			Beach *= Beach;
			BeachFactor = FMath::Max(BeachFactor, Beach);
		}
	}
	return BeachFactor;
}

// ============================================================
// Phase 2: Height computation (noise + falloff)
// ============================================================

float AIslandGenerator::ComputeHeight(float WorldX, float WorldY, float NormR, const FSimplexNoise& Noise) const
{
	if (NormR >= 1.0f) return 0.0f;

	// Two noise layers for organic terrain:
	float Broad = Noise.FBM(WorldX * NoiseScale * 0.5f, WorldY * NoiseScale * 0.5f, 2);
	Broad = (Broad + 1.0f) * 0.5f;

	float Detail = Noise.FBM(WorldX * NoiseScale * 1.5f + 300.0f, WorldY * NoiseScale * 1.5f + 300.0f, 3);
	Detail = (Detail + 1.0f) * 0.5f;

	float N = Broad * 0.7f + Detail * 0.3f;

	// Cliff edge profile:
	// - Flat from center to CliffStart
	// - Then steep cliff drop to the edge
	// - With noise-based beach gaps where it's gentle instead
	float ClampedR = FMath::Clamp(NormR, 0.0f, 1.0f);
	float Falloff;

	if (ClampedR < CliffStart)
	{
		// Inner area: gentle falloff (mostly flat)
		float InnerR = ClampedR / CliffStart;
		Falloff = 1.0f - 0.15f * FMath::Pow(InnerR, FalloffSteepness);
	}
	else
	{
		// Outer edge: cliff or beach?
		float Angle = FMath::Atan2(WorldY, WorldX);
		float BeachFactor = ComputeBeachFactor(Angle, Noise);

		float EdgeR = (ClampedR - CliffStart) / (1.0f - CliffStart);
		float EffectiveCliff = CliffAmount * (1.0f - BeachFactor);

		// Cliff: terrain stays at FULL HEIGHT up to the edge (cliff wall is separate mesh)
		float CliffFalloff = 1.0f - 0.15f; // maintain inner edge height

		// Beach: gentle slope down to 0
		float BeachFalloff = (1.0f - EdgeR) * (1.0f - 0.15f);

		Falloff = FMath::Lerp(BeachFalloff, CliffFalloff, EffectiveCliff);
	}

	Falloff = FMath::Max(Falloff, 0.0f);
	return N * Falloff * MaxHeight;
}

// ============================================================
// Beach Profile — concave shaping on beach segments
// ============================================================

void AIslandGenerator::ApplyBeachProfile(TArray<FVector>& Vertices, const FSimplexNoise& Noise)
{
	int32 CliffRing = FMath::Clamp((int32)(CliffStart * Rings), 2, Rings - 1);

	for (int32 s = 0; s < Segments; s++)
	{
		float Angle = (float)s / (float)Segments * 2.0f * PI;
		float BF = ComputeBeachFactor(Angle, Noise);
		if (BF <= 0.1f) continue;

		float BlendStrength = BF * BF;
		float CliffZ = Vertices[VertexIndex(CliffRing, s)].Z;

		for (int32 r = CliffRing; r <= Rings; r++)
		{
			int32 Idx = VertexIndex(r, s);
			float EdgeT = (float)(r - CliffRing) / (float)(Rings - CliffRing); // 0 at CliffRing, 1 at edge

			// Flat sand plateau at the outer edge (last BeachPlateauWidth fraction)
			float PlateauStart = 1.0f - BeachPlateauWidth;
			float ProfileZ;
			if (EdgeT > PlateauStart)
			{
				// Flat plateau near the edge
				ProfileZ = 0.0f;
			}
			else
			{
				// Concave transition curve from cliff height down to plateau
				float CurveT = EdgeT / PlateauStart; // 0..1 within transition zone
				float Concavity = FMath::Pow(CurveT, 1.0f + BeachConcavity * 2.0f);
				ProfileZ = FMath::Lerp(CliffZ, 0.0f, Concavity);
			}

			float TargetZ = FMath::Lerp(Vertices[Idx].Z, ProfileZ, BlendStrength);
			Vertices[Idx].Z = TargetZ;
		}
	}
}

// ============================================================
// Hydraulic Erosion — particle-based terrain erosion
// ============================================================

void AIslandGenerator::ApplyHydraulicErosion(TArray<FVector>& Vertices, const FSimplexNoise& Noise)
{
	if (ErosionIterations <= 0 || ErosionStrength <= 0.0f) return;

	int32 NumVerts = Vertices.Num();
	FRandomStream RandStream(Seed + 4444);

	// Track which vertices have been modified for targeted smoothing
	TSet<int32> ModifiedVerts;

	float InnerLimit = CliffStart * 0.9f;

	for (int32 Iter = 0; Iter < ErosionIterations; Iter++)
	{
		// Drop a random water droplet on the inner terrain
		int32 StartRing = RandStream.RandRange(2, FMath::Max(2, (int32)(InnerLimit * Rings)));
		int32 StartSeg = RandStream.RandRange(0, Segments - 1);

		int32 CurRing = StartRing;
		int32 CurSeg = StartSeg;

		float Sediment = 0.0f;
		float Velocity = 1.0f;
		float Water = 1.0f;
		float DirR = 0.0f;
		float DirS = 0.0f;

		for (int32 Step = 0; Step < ErosionDropletLifetime; Step++)
		{
			int32 CurIdx = VertexIndex(CurRing, CurSeg);
			float CurZ = Vertices[CurIdx].Z;
			float NormR = (float)CurRing / (float)Rings;

			// Only erode inner area
			if (NormR >= InnerLimit) break;

			// Compute gradient from 4 neighbors
			int32 NRing = FMath::Min(CurRing + 1, Rings);
			int32 SRing = FMath::Max(CurRing - 1, 1);
			int32 ESeg = (CurSeg + 1) % Segments;
			int32 WSeg = (CurSeg - 1 + Segments) % Segments;

			float GradR = Vertices[VertexIndex(NRing, CurSeg)].Z - Vertices[VertexIndex(SRing, CurSeg)].Z;
			float GradS = Vertices[VertexIndex(CurRing, ESeg)].Z - Vertices[VertexIndex(CurRing, WSeg)].Z;

			// Apply inertia
			DirR = DirR * ErosionInertia - GradR * (1.0f - ErosionInertia);
			DirS = DirS * ErosionInertia - GradS * (1.0f - ErosionInertia);

			// Normalize direction to step by 1 cell
			float DirLen = FMath::Sqrt(DirR * DirR + DirS * DirS);
			if (DirLen < 0.001f) break;
			DirR /= DirLen;
			DirS /= DirLen;

			// Move droplet
			int32 NewRing = FMath::Clamp(CurRing + FMath::RoundToInt(DirR), 1, Rings);
			int32 NewSeg = (CurSeg + FMath::RoundToInt(DirS) + Segments) % Segments;
			int32 NewIdx = VertexIndex(NewRing, NewSeg);

			float NewZ = Vertices[NewIdx].Z;
			float HeightDiff = NewZ - CurZ;

			// Compute sediment capacity
			float Capacity = FMath::Max(-HeightDiff, 0.01f) * Velocity * Water * ErosionStrength * 4.0f;

			if (Sediment > Capacity || HeightDiff > 0.0f)
			{
				// Deposit sediment
				float DepositAmount = (HeightDiff > 0.0f)
					? FMath::Min(Sediment, HeightDiff)
					: (Sediment - Capacity) * DepositionRate;

				// Distribute to nearby vertices
				for (int32 dr = -2; dr <= 2; dr++)
				{
					for (int32 ds = -2; ds <= 2; ds++)
					{
						int32 nr = FMath::Clamp(CurRing + dr, 1, Rings);
						int32 ns = (CurSeg + ds + Segments) % Segments;
						int32 ni = VertexIndex(nr, ns);
						float Dist = FMath::Sqrt((float)(dr * dr + ds * ds));
						if (Dist > 2.5f) continue;
						float Weight = FMath::Max(0.0f, 1.0f - Dist / 2.5f);
						Vertices[ni].Z += DepositAmount * Weight * 0.1f;
						ModifiedVerts.Add(ni);
					}
				}
				Sediment -= DepositAmount;
			}
			else
			{
				// Erode terrain
				float ErodeAmount = FMath::Min((Capacity - Sediment) * ErosionRate, -HeightDiff);

				// Distribute erosion to nearby vertices
				for (int32 dr = -2; dr <= 2; dr++)
				{
					for (int32 ds = -2; ds <= 2; ds++)
					{
						int32 nr = FMath::Clamp(CurRing + dr, 1, Rings);
						int32 ns = (CurSeg + ds + Segments) % Segments;
						int32 ni = VertexIndex(nr, ns);
						float Dist = FMath::Sqrt((float)(dr * dr + ds * ds));
						if (Dist > 2.5f) continue;
						float Weight = FMath::Max(0.0f, 1.0f - Dist / 2.5f);
						Vertices[ni].Z -= ErodeAmount * Weight * 0.1f;
						ModifiedVerts.Add(ni);
					}
				}
				Sediment += ErodeAmount;
			}

			// Update velocity and water
			Velocity = FMath::Sqrt(FMath::Max(Velocity * Velocity - HeightDiff, 0.0f));
			Water *= 0.99f;

			CurRing = NewRing;
			CurSeg = NewSeg;
		}
	}

	// Smoothing passes on modified vertices only
	for (int32 Pass = 0; Pass < 2; Pass++)
	{
		TArray<float> SmoothedZ;
		SmoothedZ.SetNum(NumVerts);
		for (int32 i = 0; i < NumVerts; i++) SmoothedZ[i] = Vertices[i].Z;

		for (int32 Vi : ModifiedVerts)
		{
			if (Vi == 0)
			{
				float Avg = 0.0f;
				for (int32 ss = 0; ss < Segments; ss++)
					Avg += Vertices[VertexIndex(1, ss)].Z;
				SmoothedZ[0] = FMath::Lerp(Vertices[0].Z, Avg / Segments, 0.3f);
				continue;
			}

			int32 r = (Vi - 1) / Segments + 1;
			int32 s = (Vi - 1) % Segments;
			if (r < 1 || r > Rings) continue;

			float Avg = 0.0f;
			int32 Count = 0;
			Avg += Vertices[VertexIndex(r, (s - 1 + Segments) % Segments)].Z; Count++;
			Avg += Vertices[VertexIndex(r, (s + 1) % Segments)].Z; Count++;
			if (r > 1) { Avg += Vertices[VertexIndex(r - 1, s)].Z; Count++; }
			else { Avg += Vertices[0].Z; Count++; }
			if (r < Rings) { Avg += Vertices[VertexIndex(r + 1, s)].Z; Count++; }

			SmoothedZ[Vi] = FMath::Lerp(Vertices[Vi].Z, Avg / Count, 0.3f);
		}

		for (int32 Vi : ModifiedVerts)
		{
			Vertices[Vi].Z = SmoothedZ[Vi];
		}
	}
}

// ============================================================
// Phase 4: Plateau Stamps
// ============================================================

void AIslandGenerator::ApplyPlateaus(TArray<FVector>& Vertices, const FSimplexNoise& Noise)
{
	DetectedPlateaus.Empty();
	if (PlateauCount <= 0) return;

	// Generate plateau centers from noise
	for (int32 p = 0; p < PlateauCount; p++)
	{
		// Plateau center position — main plateau (p=0) is near center,
		// additional ones are placed via noise at varying distances
		float CenterX, CenterY;
		if (p == 0)
		{
			// Main plateau: slightly offset from center for organic feel
			CenterX = Noise.Noise2D(Seed * 0.1f, 0.0f) * Radius * 0.1f;
			CenterY = Noise.Noise2D(0.0f, Seed * 0.1f) * Radius * 0.1f;
		}
		else
		{
			// Additional plateaus: placed further out
			float Angle = Noise.Noise2D(p * 50.0f, Seed * 0.2f) * PI * 2.0f;
			float Dist = Radius * (0.25f + FMath::Abs(Noise.Noise2D(p * 100.0f, 0.0f)) * 0.35f);
			CenterX = FMath::Cos(Angle) * Dist;
			CenterY = FMath::Sin(Angle) * Dist;
		}

		// Plateau radius shrinks for secondary plateaus
		float ThisPlateauRadius = Radius * PlateauRadius;
		if (p > 0) ThisPlateauRadius *= 0.4f + FMath::Abs(Noise.Noise2D(p * 77.0f, 0.0f)) * 0.3f;

		// Find average height within the plateau area
		float HeightSum = 0.0f;
		int32 HeightCount = 0;
		for (int32 i = 0; i < Vertices.Num(); i++)
		{
			float Dx = Vertices[i].X - CenterX;
			float Dy = Vertices[i].Y - CenterY;
			float Dist = FMath::Sqrt(Dx * Dx + Dy * Dy);
			if (Dist < ThisPlateauRadius * 0.5f)
			{
				HeightSum += Vertices[i].Z;
				HeightCount++;
			}
		}

		if (HeightCount == 0) continue;
		float PlateauHeight = (HeightSum / HeightCount) + PlateauLift;

		// Store plateau info for downstream systems (caves, etc.)
		FPlateauInfo PInfo;
		PInfo.Center = FVector2D(CenterX, CenterY);
		PInfo.EffectiveRadius = ThisPlateauRadius;
		PInfo.Height = PlateauHeight;
		DetectedPlateaus.Add(PInfo);

		// Apply plateau stamp to each vertex
		for (int32 i = 0; i < Vertices.Num(); i++)
		{
			float Dx = Vertices[i].X - CenterX;
			float Dy = Vertices[i].Y - CenterY;
			float Dist = FMath::Sqrt(Dx * Dx + Dy * Dy);

			// Noise-based border shape
			float BorderAngle = FMath::Atan2(Dy, Dx);
			float BorderNoise = Noise.Noise2D(
				FMath::Cos(BorderAngle * 3.0f) * 5.0f + p * 200.0f,
				FMath::Sin(BorderAngle * 3.0f) * 5.0f) * PlateauShapeNoise;
			float EffectiveRadius = ThisPlateauRadius * (1.0f + BorderNoise);

			// Normalized distance from plateau center (0 = center, 1 = edge)
			float NormDist = Dist / FMath::Max(EffectiveRadius, 1.0f);

			if (NormDist < 1.0f)
			{
				// Sigmoid-like blend: flat in center, steep cliff at edge
				float Blend = 1.0f - FMath::Pow(FMath::Clamp(NormDist, 0.0f, 1.0f), PlateauEdgeSteepness);
				Blend = FMath::Clamp(Blend, 0.0f, 1.0f);

				// Lerp vertex height toward plateau height
				Vertices[i].Z = FMath::Lerp(Vertices[i].Z, PlateauHeight, Blend);
			}
		}
	}

	// Smooth after stamping to remove hard edges on plateau surface
	SmoothHeights(Vertices, PlateauSmoothPasses);

	// Light smoothing only at the very last 3 rings (edge cleanup, preserve cliffs)
	for (int32 Pass = 0; Pass < 2; Pass++)
	{
		for (int32 r = FMath::Max(1, Rings - 3); r <= Rings; r++)
		{
			for (int32 s = 0; s < Segments; s++)
			{
				int32 Idx = VertexIndex(r, s);
				float Avg = 0.0f;
				int32 Count = 0;

				Avg += Vertices[VertexIndex(r, (s - 1 + Segments) % Segments)].Z; Count++;
				Avg += Vertices[VertexIndex(r, (s + 1) % Segments)].Z; Count++;
				if (r > 1) { Avg += Vertices[VertexIndex(r - 1, s)].Z; Count++; }
				if (r < Rings) { Avg += Vertices[VertexIndex(r + 1, s)].Z; Count++; }

				Vertices[Idx].Z = FMath::Lerp(Vertices[Idx].Z, Avg / Count, 0.3f);
			}
		}
	}
}

// ============================================================
// Phase 7: Dynamic Lake Detection & Carving
// ============================================================

void AIslandGenerator::FindAndCarveLakes(TArray<FVector>& Vertices, const FSimplexNoise& Noise)
{
	DetectedLakes.Empty();
	int32 LakeCount = HighLakeCount + LowLakeCount;
	if (LakeCount <= 0) return;

	int32 NumVerts = Vertices.Num();

	// Compute average plateau height for filtering
	float PlateauAvgZ = 0.0f;
	int32 PlateauVertCount = 0;
	{
		int32 InnerRings = Rings / 3;
		for (int32 r = 1; r <= InnerRings; r++)
		{
			for (int32 s = 0; s < Segments; s++)
			{
				PlateauAvgZ += Vertices[VertexIndex(r, s)].Z;
				PlateauVertCount++;
			}
		}
		if (PlateauVertCount > 0) PlateauAvgZ /= PlateauVertCount;
	}

	int32 PlateauLakes = HighLakeCount;
	int32 ValleyLakes = LowLakeCount;

	// Helper lambda to find candidates
	auto FindCandidates = [&](bool bOnPlateauFilter) -> TArray<TPair<float, int32>>
	{
		TArray<TPair<float, int32>> Cands;
		int32 MaxRing = FMath::Clamp((int32)(CliffStart * Rings) - 5, 4, Rings - 10);
		for (int32 r = 4; r < MaxRing; r++)
		{
			for (int32 s = 0; s < Segments; s++)
			{
				int32 Idx = VertexIndex(r, s);
				float Z = Vertices[Idx].Z;
				if (Z < 10.0f) continue;

				bool bOnPlateau = (Z > PlateauAvgZ * 0.7f);
				if (bOnPlateauFilter && !bOnPlateau) continue;
				if (!bOnPlateauFilter && bOnPlateau) continue;

				int32 Prev = VertexIndex(r, (s - 1 + Segments) % Segments);
				int32 Next = VertexIndex(r, (s + 1) % Segments);
				int32 Inner = (r > 1) ? VertexIndex(r - 1, s) : 0;
				int32 Outer = (r < Rings) ? VertexIndex(r + 1, s) : Idx;

				if (bOnPlateauFilter)
				{
					// For plateaus: accept flat spots (not just strict minima)
					float MaxDiff = FMath::Max(
						FMath::Max(FMath::Abs(Z - Vertices[Prev].Z), FMath::Abs(Z - Vertices[Next].Z)),
						FMath::Max(FMath::Abs(Z - Vertices[Inner].Z), FMath::Abs(Z - Vertices[Outer].Z)));
					if (MaxDiff < MaxHeight * 0.05f)
					{
						Cands.Add(TPair<float, int32>(Z, Idx));
					}
				}
				else
				{
					// For valleys: strict local minima
					if (Z < Vertices[Prev].Z && Z < Vertices[Next].Z &&
						Z < Vertices[Inner].Z && Z < Vertices[Outer].Z)
					{
						Cands.Add(TPair<float, int32>(Z, Idx));
					}
				}
			}
		}
		// Plateau lakes: prefer higher. Valley lakes: prefer lower.
		if (bOnPlateauFilter)
			Cands.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key > B.Key; });
		else
			Cands.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		return Cands;
	};

	// Select positions from both pools
	TArray<int32> AllSelected;

	auto SelectFromPool = [&](const TArray<TPair<float, int32>>& Pool, int32 Count)
	{
		for (const auto& Cand : Pool)
		{
			if (AllSelected.Num() >= LakeCount) break;
			if (Count <= 0) break;

			const FVector& Pos = Vertices[Cand.Value];
			bool bTooClose = false;
			for (int32 Existing : AllSelected)
			{
				float MinSepRadius = Radius * FMath::Max(HighLakeRadius, LowLakeRadius);
				if (FVector::Dist2D(Pos, Vertices[Existing]) < MinSepRadius * 4.0f)
				{
					bTooClose = true;
					break;
				}
			}
			if (!bTooClose)
			{
				AllSelected.Add(Cand.Value);
				Count--;
			}
		}
	};

	// Fill plateau lakes first, then valley lakes
	if (PlateauLakes > 0)
	{
		TArray<TPair<float, int32>> PlateauCands = FindCandidates(true);
		SelectFromPool(PlateauCands, PlateauLakes);
	}
	{
		TArray<TPair<float, int32>> ValleyCands = FindCandidates(false);
		SelectFromPool(ValleyCands, ValleyLakes);
	}

	// Step 3: Carve smooth lake basins
	for (int32 CenterIdx : AllSelected)
	{
		FVector Center = Vertices[CenterIdx];
		FVector2D Center2D(Center.X, Center.Y);
		bool bOnPlateau = (Center.Z > PlateauAvgZ * 0.7f);

		// Pick parameters based on lake type
		float MinLakeR = Radius * (bOnPlateau ? HighLakeRadius : LowLakeRadius);
		float ThisLakeDepth = bOnPlateau ? HighLakeDepth : LowLakeDepth;
		int32 ThisSmoothPasses = bOnPlateau ? HighLakeSmoothPasses : LowLakeSmoothPasses;

		// Basin radius with noise variation
		float NoiseR = FMath::Abs(Noise.Noise2D(Center.X * 0.01f + 777.0f, Center.Y * 0.01f));
		float BasinRadius = MinLakeR * (1.5f + NoiseR * 2.0f);

		// Clamp: lake disc must stay within the cliff edge
		float DistFromCenter = FMath::Sqrt(Center2D.X * Center2D.X + Center2D.Y * Center2D.Y);
		float MaxAllowedRadius = (Radius * CliffStart) - DistFromCenter - 50.0f;
		BasinRadius = FMath::Min(BasinRadius, FMath::Max(MaxAllowedRadius, MinLakeR));

		// Collect basin and rim vertices
		FLakeInfo Lake;
		Lake.Center = Center2D;
		Lake.BasinRadius = BasinRadius;

		// Wider smooth zone for plateau lakes to prevent "drilling"
		float RimZoneMult = bOnPlateau ? 2.0f : 1.5f;

		TArray<int32> SmoothZone;
		float RimMinZ = MaxHeight;

		// Include ALL vertices (including center vertex 0)
		for (int32 i = 0; i < NumVerts; i++)
		{
			float Dist = FVector::Dist2D(Vertices[i], FVector(Center2D.X, Center2D.Y, 0));
			if (Dist < BasinRadius)
			{
				Lake.BasinVertices.Add(i);
				SmoothZone.Add(i);
			}
			else if (Dist < BasinRadius * RimZoneMult)
			{
				RimMinZ = FMath::Min(RimMinZ, Vertices[i].Z);
				SmoothZone.Add(i);
			}
		}

		if (Lake.BasinVertices.Num() < 3) continue;

		// Water level: on plateaus, just a gentle dip below surface
		// In valleys, use rim height
		if (bOnPlateau)
		{
			// Shallow lake: water sits just below the plateau surface
			float SurfaceAvg = 0.0f;
			for (int32 Vi : Lake.BasinVertices)
				SurfaceAvg += Vertices[Vi].Z;
			SurfaceAvg /= Lake.BasinVertices.Num();

			Lake.WaterZ = SurfaceAvg - ThisLakeDepth * 0.3f;
		}
		else
		{
			Lake.WaterZ = RimMinZ - 3.0f;
		}

		// Carve: plateau lakes are shallow depressions, valley lakes are deeper bowls
		float EffectiveDepth = bOnPlateau ? ThisLakeDepth * 0.5f : ThisLakeDepth;

		for (int32 Vi : Lake.BasinVertices)
		{
			float Dist = FVector::Dist2D(Vertices[Vi], FVector(Center2D.X, Center2D.Y, 0));
			float NormDist = Dist / BasinRadius;

			// Smooth bowl: cosine curve
			float BowlFactor = 0.5f * (1.0f + FMath::Cos(NormDist * PI));
			float TargetZ = Lake.WaterZ - EffectiveDepth * BowlFactor;

			// Gentle blend — more gentle on plateaus
			float CarveBlend = 1.0f - NormDist * NormDist;
			CarveBlend = FMath::Clamp(CarveBlend, 0.0f, 1.0f);
			float BlendStrength = bOnPlateau ? 0.6f : 0.85f;
			Vertices[Vi].Z = FMath::Lerp(Vertices[Vi].Z, TargetZ, CarveBlend * BlendStrength);
		}

		// Guarantee: all basin vertices at least 5 units below water surface
		// Prevents z-fighting at basin edges
		for (int32 Vi : Lake.BasinVertices)
		{
			float MaxZ = Lake.WaterZ - 5.0f;
			if (Vertices[Vi].Z > MaxZ)
			{
				Vertices[Vi].Z = MaxZ;
			}
		}

		// Smooth the lake zone to eliminate jagged edges
		for (int32 Pass = 0; Pass < ThisSmoothPasses; Pass++)
		{
			TArray<float> SmoothedZ;
			SmoothedZ.SetNum(NumVerts);
			for (int32 i = 0; i < NumVerts; i++) SmoothedZ[i] = Vertices[i].Z;

			for (int32 Vi : SmoothZone)
			{
				if (Vi == 0)
				{
					// Center vertex: average of all ring-1 vertices
					float Avg = 0.0f;
					for (int32 ss = 0; ss < Segments; ss++)
						Avg += Vertices[VertexIndex(1, ss)].Z;
					SmoothedZ[0] = FMath::Lerp(Vertices[0].Z, Avg / Segments, 0.5f);
					continue;
				}

				// Find ring and segment from vertex index
				int32 r = (Vi - 1) / Segments + 1;
				int32 s = (Vi - 1) % Segments;
				if (r < 1 || r > Rings) continue;

				float Avg = 0.0f;
				int32 Count = 0;

				Avg += Vertices[VertexIndex(r, (s - 1 + Segments) % Segments)].Z; Count++;
				Avg += Vertices[VertexIndex(r, (s + 1) % Segments)].Z; Count++;
				if (r > 1) { Avg += Vertices[VertexIndex(r - 1, s)].Z; Count++; }
				else { Avg += Vertices[0].Z; Count++; }
				if (r < Rings) { Avg += Vertices[VertexIndex(r + 1, s)].Z; Count++; }

				SmoothedZ[Vi] = FMath::Lerp(Vertices[Vi].Z, Avg / Count, 0.5f);
			}

			for (int32 Vi : SmoothZone)
			{
				Vertices[Vi].Z = SmoothedZ[Vi];
			}
		}

		DetectedLakes.Add(MoveTemp(Lake));
	}
}

// ============================================================
// Phase 5: Vertex color based on slope and position
// ============================================================

FColor AIslandGenerator::ComputeVertexColor(const FVector& Position, const FVector& Normal, float NormR, float MaxH, const FSimplexNoise& Noise) const
{
	// Slope: 1 = flat, 0 = vertical
	float Slope = FMath::Abs(FVector::DotProduct(Normal, FVector::UpVector));

	// Height ratio for color variation
	float HeightRatio = (MaxH > 0.0f) ? FMath::Clamp(Position.Z / MaxH, 0.0f, 1.0f) : 0.0f;

	// Base colors: lerp between top/bottom by height
	FLinearColor Grass = FMath::Lerp(GrassColorBottom, GrassColorTop, HeightRatio);
	FLinearColor Rock = FMath::Lerp(RockColorBottom, RockColorTop, HeightRatio);
	FLinearColor Shore = FMath::Lerp(ShoreColorBottom, ShoreColorTop, HeightRatio);

	// Grass vs Rock based on slope
	float RockBlend = FMath::Clamp((1.0f - Slope - 0.3f) / 0.3f, 0.0f, 1.0f);
	FLinearColor SurfaceColor = FMath::Lerp(Grass, Rock, RockBlend);

	// Shore blend at outer edge
	if (NormR > (1.0f - ShoreWidth))
	{
		float ShoreBlend = FMath::Clamp((NormR - (1.0f - ShoreWidth)) / ShoreWidth, 0.0f, 1.0f);
		SurfaceColor = FMath::Lerp(SurfaceColor, Shore, ShoreBlend);
	}

	// Beach sand coloring based on angle
	{
		float Angle = FMath::Atan2(Position.Y, Position.X);
		float BF = ComputeBeachFactor(Angle, Noise);
		if (BF > 0.1f && NormR > CliffStart * 0.8f)
		{
			float SandBlend = BF * FMath::Clamp((NormR - CliffStart * 0.8f) / (1.0f - CliffStart * 0.8f), 0.0f, 1.0f);
			SurfaceColor = FMath::Lerp(SurfaceColor, FLinearColor(SandColor), SandBlend);
		}
	}

	// Lake shore: sandy color near detected lakes
	for (const FLakeInfo& Lake : DetectedLakes)
	{
		float Dist = FVector::Dist2D(Position, FVector(Lake.Center.X, Lake.Center.Y, 0));
		float LakeEdge = Lake.BasinRadius;
		if (Dist < LakeEdge + LakeShoreWidth && Dist > LakeEdge * 0.3f)
		{
			// Close to lake edge = sandy
			float ShoreBlend = 1.0f - FMath::Clamp((Dist - LakeEdge) / LakeShoreWidth, 0.0f, 1.0f);
			// Also sandy inside the lake basin
			if (Dist < LakeEdge)
			{
				ShoreBlend = FMath::Max(ShoreBlend, 0.6f);
			}
			SurfaceColor = FMath::Lerp(SurfaceColor, Shore, ShoreBlend * 0.7f);
		}
	}

	return SurfaceColor.ToFColor(true);
}

FColor AIslandGenerator::ComputeBottomColor(const FVector& Position, float NormR) const
{
	float DepthRatio = FMath::Clamp(-Position.Z / BottomDepth, 0.0f, 1.0f);
	FLinearColor C = FMath::Lerp(BottomColorTop, BottomColorBottom, DepthRatio);
	return C.ToFColor(true);
}

// ============================================================
// Smooth Heights (post-terrace)
// ============================================================

void AIslandGenerator::SmoothHeights(TArray<FVector>& Vertices, int32 Passes) const
{
	if (Passes <= 0) return;

	int32 TotalVerts = Vertices.Num();

	for (int32 Pass = 0; Pass < Passes; Pass++)
	{
		TArray<float> SmoothedZ;
		SmoothedZ.SetNum(TotalVerts);

		// Center vertex: average of first ring
		float Sum = 0.0f;
		for (int32 s = 0; s < Segments; s++)
		{
			Sum += Vertices[VertexIndex(1, s)].Z;
		}
		SmoothedZ[0] = (Vertices[0].Z + Sum / Segments) * 0.5f;

		// Inner vertices
		for (int32 r = 1; r <= Rings; r++)
		{
			for (int32 s = 0; s < Segments; s++)
			{
				int32 Idx = VertexIndex(r, s);
				float Avg = 0.0f;
				int32 Count = 0;

				// Neighbors in same ring
				Avg += Vertices[VertexIndex(r, (s - 1 + Segments) % Segments)].Z; Count++;
				Avg += Vertices[VertexIndex(r, (s + 1) % Segments)].Z; Count++;

				// Inner ring
				if (r > 1)
				{
					Avg += Vertices[VertexIndex(r - 1, s)].Z; Count++;
				}
				else
				{
					Avg += Vertices[0].Z; Count++;
				}

				// Outer ring
				if (r < Rings)
				{
					Avg += Vertices[VertexIndex(r + 1, s)].Z; Count++;
				}

				SmoothedZ[Idx] = FMath::Lerp(Vertices[Idx].Z, Avg / Count, 0.5f);
			}
		}

		for (int32 i = 0; i < TotalVerts; i++)
		{
			Vertices[i].Z = SmoothedZ[i];
		}
	}
}

// ============================================================
// Smooth Normals
// ============================================================

void AIslandGenerator::ComputeSmoothNormals(const TArray<FVector>& Vertices, const TArray<int32>& Triangles, TArray<FVector>& Normals) const
{
	Normals.SetNumZeroed(Vertices.Num());

	for (int32 i = 0; i < Triangles.Num(); i += 3)
	{
		const FVector& A = Vertices[Triangles[i]];
		const FVector& B = Vertices[Triangles[i + 1]];
		const FVector& C = Vertices[Triangles[i + 2]];

		FVector FaceNormal = FVector::CrossProduct(C - A, B - A).GetSafeNormal();

		Normals[Triangles[i]] += FaceNormal;
		Normals[Triangles[i + 1]] += FaceNormal;
		Normals[Triangles[i + 2]] += FaceNormal;
	}

	for (FVector& N : Normals)
	{
		N = N.GetSafeNormal();
		if (N.IsNearlyZero()) N = FVector::UpVector;
	}
}

// ============================================================
// Main Generation
// ============================================================

void AIslandGenerator::GenerateIsland()
{
	TopMesh->ClearAllMeshSections();
	CliffMesh->ClearAllMeshSections();
	BottomMesh->ClearAllMeshSections();
	WaterMesh->ClearAllMeshSections();
	RiverMesh->ClearAllMeshSections();

	CreateVertexColorMaterial();

	BuildTopMesh();     // terrain + plateaus + lakes + river carving
	BuildBottomMesh();
	BuildCliffWalls();
	BuildWaterMesh();   // lake discs
	BuildRiverMesh();   // river water strip
}

// ============================================================
// Phase 1-5: Top Mesh
// ============================================================

void AIslandGenerator::BuildTopMesh()
{
	FSimplexNoise Noise(Seed);

	// Phase 3: compute organic radii
	ComputePerSegmentRadii(Noise);

	int32 NumVerts = 1 + Rings * Segments;
	TArray<FVector> Vertices;
	TArray<FVector2D> UVs;
	TArray<int32> Triangles;
	Vertices.SetNum(NumVerts);
	UVs.SetNum(NumVerts);

	// --- Vertices ---

	// Center vertex
	float CenterHeight = ComputeHeight(0, 0, 0, Noise);
	Vertices[0] = FVector(0, 0, CenterHeight);

	for (int32 r = 1; r <= Rings; r++)
	{
		float RingFrac = (float)r / (float)Rings;

		for (int32 s = 0; s < Segments; s++)
		{
			float Angle = (float)s / (float)Segments * 2.0f * PI;

			float SegRadius = PerSegmentRadius[s];
			float ActualR = RingFrac * SegRadius;

			float X = FMath::Cos(Angle) * ActualR;
			float Y = FMath::Sin(Angle) * ActualR;

			// NormR relative to this segment's radius
			float NormR = (SegRadius > 0) ? (ActualR / SegRadius) : 1.0f;

			float H = ComputeHeight(X, Y, NormR, Noise);

			// Phase 8: Detail noise
			if (DetailNoiseStrength > 0.0f && DetailNoiseScale > 0.0f)
			{
				float Detail = Noise.Noise2D(X * DetailNoiseScale + 1000.0f, Y * DetailNoiseScale + 1000.0f);
				H += Detail * DetailNoiseStrength * (1.0f - NormR); // less detail at edges
			}

			H = FMath::Max(H, 0.0f);

			int32 Idx = VertexIndex(r, s);
			Vertices[Idx] = FVector(X, Y, H);
		}
	}

	// Phase 4: Apply plateau stamps
	ApplyPlateaus(Vertices, Noise);

	// Fix center star: aggressively flatten inner rings
	// The polar grid creates degenerate triangles at center — remove all
	// height variation within the inner rings so no radial pattern is visible
	{
		int32 FlattenRings = FMath::Max(3, Rings / 8); // flatten ~12% of inner area

		// Compute average height of the flatten boundary ring
		float BoundaryAvg = 0.0f;
		for (int32 s = 0; s < Segments; s++)
		{
			BoundaryAvg += Vertices[VertexIndex(FlattenRings, s)].Z;
		}
		BoundaryAvg /= (float)Segments;

		// Set center vertex
		Vertices[0].Z = BoundaryAvg;

		// Blend inner rings toward the average — full blend at center, fading out
		for (int32 r = 1; r < FlattenRings; r++)
		{
			// Ring average
			float RingAvg = 0.0f;
			for (int32 s = 0; s < Segments; s++)
			{
				RingAvg += Vertices[VertexIndex(r, s)].Z;
			}
			RingAvg /= (float)Segments;

			// Blend: fully flat at center, gradually allowing variation outward
			float Blend = (float)r / (float)FlattenRings;
			float TargetZ = FMath::Lerp(BoundaryAvg, RingAvg, Blend * Blend);

			for (int32 s = 0; s < Segments; s++)
			{
				int32 Idx = VertexIndex(r, s);
				// Also blend each vertex toward the ring target to remove per-segment variation
				float SegBlend = Blend * Blend; // stronger flattening near center
				Vertices[Idx].Z = FMath::Lerp(TargetZ, Vertices[Idx].Z, SegBlend);
			}
		}
	}

	// Global terrain smoothing — rounds off all sharp edges
	SmoothHeights(Vertices, TerrainSmoothPasses);

	// Cliff edge clamp: rings beyond CliffStart get clamped to CliffStart ring height
	// This creates a clean flat overhang with no shelving artifacts
	{
		int32 CliffRing = FMath::Clamp((int32)(CliffStart * Rings), 2, Rings - 1);

		for (int32 s = 0; s < Segments; s++)
		{
			float CliffZ = Vertices[VertexIndex(CliffRing, s)].Z;

			for (int32 r = CliffRing + 1; r <= Rings; r++)
			{
				int32 Idx = VertexIndex(r, s);

				// Check if this angle is a beach (should slope down, not clamp)
				float Angle = (float)s / (float)Segments * 2.0f * PI;
				float BeachFactor = ComputeBeachFactor(Angle, Noise);

				float EffectiveCliff = CliffAmount * (1.0f - BeachFactor);

				// Cliff sections: clamp to cliff ring height
				// Beach sections: keep original (sloped) height
				Vertices[Idx].Z = FMath::Lerp(Vertices[Idx].Z, CliffZ, EffectiveCliff);
			}
		}
	}

	// Hydraulic erosion and beach shaping before lakes
	ApplyHydraulicErosion(Vertices, Noise);
	ApplyBeachProfile(Vertices, Noise);

	// Phase 7: Find valleys and carve lake basins
	FindAndCarveLakes(Vertices, Noise);

	// Phase 7b: Compute river paths (HighLake → LowLake) and carve beds
	ComputeRiverPaths(Vertices);
	CarveRiverBeds(Vertices);

	// --- 6.3: Edge softening — overhang + noise at cliff edge ---
	if (EdgeOverhang > 0.0f || EdgeNoise > 0.0f)
	{
		int32 CliffRing = FMath::Clamp((int32)(CliffStart * Rings), 2, Rings - 1);
		int32 EdgeRings = FMath::Max(1, Rings - CliffRing);

		for (int32 s = 0; s < Segments; s++)
		{
			FVector OuterPos = Vertices[VertexIndex(Rings, s)];
			FVector Outward = FVector(OuterPos.X, OuterPos.Y, 0).GetSafeNormal();

			for (int32 r = CliffRing; r <= Rings; r++)
			{
				int32 Idx = VertexIndex(r, s);
				float EdgeT = (float)(r - CliffRing) / (float)EdgeRings; // 0 at cliff start, 1 at edge

				// Check beach — don't overhang at beaches
				float Angle = (float)s / (float)Segments * 2.0f * PI;
				float BF = ComputeBeachFactor(Angle, Noise);
				if (BF > 0.3f) continue;

				// Overhang: push outer rings outward (terrain lip over cliff)
				float OverhangAmount = EdgeOverhang * EdgeT * EdgeT; // quadratic — mostly at the very edge
				Vertices[Idx].X += Outward.X * OverhangAmount;
				Vertices[Idx].Y += Outward.Y * OverhangAmount;

				// Edge noise: irregular displacement at the cliff edge
				float NoiseX = Noise.Noise2D(OuterPos.X * 0.015f + s * 5.0f, OuterPos.Y * 0.015f + 800.0f);
				float NoiseZ = Noise.Noise2D(OuterPos.X * 0.02f + s * 7.0f + 400.0f, OuterPos.Y * 0.02f);

				float NoiseFade = EdgeT * EdgeT; // stronger at the edge
				Vertices[Idx].X += Outward.X * NoiseX * EdgeNoise * NoiseFade;
				Vertices[Idx].Y += Outward.Y * NoiseX * EdgeNoise * NoiseFade;
				Vertices[Idx].Z += NoiseZ * EdgeNoise * NoiseFade * 0.5f; // subtle vertical roughness
			}
		}
	}

	// --- World-Space UVs (based on final vertex positions) ---
	for (int32 i = 0; i < NumVerts; i++)
	{
		UVs[i] = FVector2D(Vertices[i].X * UVScale, Vertices[i].Y * UVScale);
	}

	// --- Triangles ---

	// Center fan — CW from above (UE5/DX front-face), reversed cross gives UP normals
	for (int32 s = 0; s < Segments; s++)
	{
		int32 Next = (s + 1) % Segments;
		Triangles.Add(0);
		Triangles.Add(VertexIndex(1, Next));
		Triangles.Add(VertexIndex(1, s));
	}

	// Ring quads — consistent CW from above
	for (int32 r = 1; r < Rings; r++)
	{
		for (int32 s = 0; s < Segments; s++)
		{
			int32 Next = (s + 1) % Segments;

			int32 TL = VertexIndex(r, s);
			int32 TR = VertexIndex(r, Next);
			int32 BL = VertexIndex(r + 1, s);
			int32 BR = VertexIndex(r + 1, Next);

			Triangles.Add(TL);
			Triangles.Add(TR);
			Triangles.Add(BL);

			Triangles.Add(TR);
			Triangles.Add(BR);
			Triangles.Add(BL);
		}
	}

	// --- Normals ---
	TArray<FVector> Normals;
	ComputeSmoothNormals(Vertices, Triangles, Normals);

	// Fix center polar pattern: force inner ring normals to straight up
	// The geometry is already flat here, so radial normal variation is pure artifact
	{
		int32 FlattenNormalRings = FMath::Max(3, Rings / 6);
		Normals[0] = FVector::UpVector;
		for (int32 r = 1; r <= FlattenNormalRings; r++)
		{
			float Blend = (float)r / (float)FlattenNormalRings;
			Blend = Blend * Blend; // ease in — full up at center, gradual transition
			for (int32 s = 0; s < Segments; s++)
			{
				int32 Idx = VertexIndex(r, s);
				Normals[Idx] = FMath::Lerp(FVector::UpVector, Normals[Idx], Blend).GetSafeNormal();
			}
		}
	}

	// Phase 8: Cliff roughness displacement
	if (CliffRoughness > 0.0f)
	{
		for (int32 i = 1; i < NumVerts; i++)
		{
			float Slope = FMath::Abs(FVector::DotProduct(Normals[i], FVector::UpVector));
			if (Slope < 0.7f) // steep
			{
				float Disp = Noise.Noise2D(Vertices[i].X * 0.02f + 2000.0f, Vertices[i].Y * 0.02f + 2000.0f);
				Vertices[i] += Normals[i] * Disp * CliffRoughness * 50.0f * (1.0f - Slope);
			}
		}
		// Recompute normals after displacement
		ComputeSmoothNormals(Vertices, Triangles, Normals);
	}

	// --- Phase 5: Vertex Colors ---
	// Find actual max height for color normalization
	float ActualMaxH = 0.0f;
	for (const FVector& V : Vertices)
	{
		ActualMaxH = FMath::Max(ActualMaxH, V.Z);
	}

	TArray<FColor> Colors;
	Colors.SetNum(NumVerts);

	// --- Populate vertex metadata for downstream systems (foliage, gameplay) ---
	TopVertexMeta.SetNum(NumVerts);
	for (int32 i = 0; i < NumVerts; i++)
	{
		float NR = 0.0f;
		if (i > 0)
		{
			int32 Ring = (i - 1) / Segments + 1;
			int32 Seg = (i - 1) % Segments;
			float SegR = PerSegmentRadius[Seg];
			float RingFrac = (float)Ring / (float)Rings;
			NR = RingFrac;
		}
		Colors[i] = ComputeVertexColor(Vertices[i], Normals[i], NR, ActualMaxH, Noise);

		FVertexMeta& Meta = TopVertexMeta[i];

		// Slope: 1 = flat ground, 0 = vertical wall
		Meta.Slope = FMath::Abs(FVector::DotProduct(Normals[i], FVector::UpVector));

		// Height normalized to [0,1]
		Meta.HeightNorm = (ActualMaxH > 0.0f) ? FMath::Clamp(Vertices[i].Z / ActualMaxH, 0.0f, 1.0f) : 0.0f;

		// Shore blend at island edge
		Meta.ShoreBlend = (NR > (1.0f - ShoreWidth))
			? FMath::Clamp((NR - (1.0f - ShoreWidth)) / ShoreWidth, 0.0f, 1.0f)
			: 0.0f;

		// Lake shore proximity
		Meta.LakeShoreBlend = 0.0f;
		for (const FLakeInfo& Lake : DetectedLakes)
		{
			float Dist = FVector::Dist2D(Vertices[i], FVector(Lake.Center.X, Lake.Center.Y, 0));
			float LakeEdge = Lake.BasinRadius;
			if (Dist < LakeEdge + LakeShoreWidth)
			{
				float Blend = 1.0f - FMath::Clamp((Dist - LakeEdge) / LakeShoreWidth, 0.0f, 1.0f);
				if (Dist < LakeEdge) Blend = FMath::Max(Blend, 0.6f);
				Meta.LakeShoreBlend = FMath::Max(Meta.LakeShoreBlend, Blend);
			}
		}

		// River corridor proximity
		Meta.RiverBlend = 0.0f;
		for (const FRiverPath& River : Rivers)
		{
			for (const FRiverPoint& RP : River.Points)
			{
				float D = FVector::Dist2D(Vertices[i], RP.Position);
				if (D < RiverWidth * 2.0f)
				{
					float Blend = 1.0f - FMath::Clamp(D / (RiverWidth * 2.0f), 0.0f, 1.0f);
					Meta.RiverBlend = FMath::Max(Meta.RiverBlend, Blend);
				}
			}
		}

		// Beach blend
		{
			float VertAngle = FMath::Atan2(Vertices[i].Y, Vertices[i].X);
			Meta.BeachBlend = ComputeBeachFactor(VertAngle, Noise);
		}

		// Plateau membership (approximated: high + flat + inner area)
		Meta.PlateauBlend = 0.0f;
		if (NR < CliffStart && Meta.Slope > 0.85f && Meta.HeightNorm > 0.5f)
		{
			Meta.PlateauBlend = FMath::Clamp((Meta.HeightNorm - 0.5f) * 2.0f, 0.0f, 1.0f)
				* FMath::Clamp((CliffStart - NR) / 0.2f, 0.0f, 1.0f);
		}
	}

	// --- Tangents ---
	TArray<FProcMeshTangent> Tangents;
	Tangents.SetNum(NumVerts);
	for (int32 i = 0; i < NumVerts; i++)
	{
		FVector T = FVector::CrossProduct(Normals[i], FVector::UpVector);
		if (T.IsNearlyZero()) T = FVector::ForwardVector;
		Tangents[i] = FProcMeshTangent(T.GetSafeNormal(), false);
	}

	TopMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
	if (VertexColorMaterial)
	{
		TopMesh->SetMaterial(0, VertexColorMaterial);
	}
}

// ============================================================
// Rivers — path computation, bed carving, water mesh
// ============================================================

void AIslandGenerator::ComputeRiverPaths(const TArray<FVector>& Vertices)
{
	Rivers.Empty();

	int32 NumHigh = HighLakeCount;
	int32 NumLow = LowLakeCount;
	int32 TotalLakes = DetectedLakes.Num();
	if (NumHigh <= 0 || NumLow <= 0 || TotalLakes < 2) return;

	TArray<int32> HighIndices, LowIndices;
	for (int32 i = 0; i < TotalLakes; i++)
	{
		if (i < NumHigh) HighIndices.Add(i);
		else LowIndices.Add(i);
	}
	if (LowIndices.Num() == 0) return;

	// Helper: sample terrain height at any XY from current vertices
	auto SampleTerrainZ = [&](float X, float Y) -> float
	{
		float D2C = FMath::Sqrt(X * X + Y * Y);
		float Ang = FMath::Atan2(Y, X); if (Ang < 0) Ang += 2.0f * PI;
		int32 aS = FMath::Clamp((int32)(Ang / (2.0f * PI) * Segments), 0, Segments - 1);
		int32 aR = FMath::Clamp((int32)(D2C / Radius * Rings), 1, Rings);
		float BestDist = FLT_MAX;
		float BestZ = 0.0f;
		for (int32 dr = -3; dr <= 3; dr++)
			for (int32 ds = -3; ds <= 3; ds++)
			{
				int32 r = FMath::Clamp(aR + dr, 1, Rings);
				int32 s = (aS + ds + Segments) % Segments;
				int32 Idx = VertexIndex(r, s);
				if (Idx >= Vertices.Num()) continue;
				float D = FMath::Square(Vertices[Idx].X - X) + FMath::Square(Vertices[Idx].Y - Y);
				if (D < BestDist) { BestDist = D; BestZ = Vertices[Idx].Z; }
			}
		return BestZ;
	};

	FSimplexNoise Noise(Seed + 3333);

	for (int32 hi = 0; hi < HighIndices.Num(); hi++)
	{
		int32 SrcIdx = HighIndices[hi];
		const FLakeInfo& SrcLake = DetectedLakes[SrcIdx];

		int32 BestLow = LowIndices[0];
		float BestDist = FLT_MAX;
		for (int32 li : LowIndices)
		{
			float D = FVector2D::Distance(SrcLake.Center, DetectedLakes[li].Center);
			if (D < BestDist) { BestDist = D; BestLow = li; }
		}

		const FLakeInfo& DstLake = DetectedLakes[BestLow];

		FRiverPath River;
		River.SourceLakeIdx = SrcIdx;
		River.TargetLakeIdx = BestLow;

		FVector2D Start = SrcLake.Center;
		FVector2D End = DstLake.Center;
		FVector2D Dir = (End - Start).GetSafeNormal();
		FVector2D Perp(-Dir.Y, Dir.X);
		float TotalDist = FVector2D::Distance(Start, End);

		int32 NumPoints = FMath::Clamp((int32)(TotalDist / 15.0f), 10, 80);

		// Step 1: Build path, Z = actual terrain height at each XY
		for (int32 i = 0; i <= NumPoints; i++)
		{
			float T = (float)i / (float)NumPoints;
			FVector2D Pos = FMath::Lerp(Start, End, T);

			float MeanderEnvelope = FMath::Sin(T * PI);
			float NoiseVal = Noise.Noise2D(Pos.X * 0.003f, Pos.Y * 0.003f);
			Pos += Perp * NoiseVal * RiverMeander * TotalDist * 0.15f * MeanderEnvelope;

			// Z = terrain surface at this XY position
			float TerrainZ = SampleTerrainZ(Pos.X, Pos.Y);

			FRiverPoint Pt;
			Pt.Position = FVector(Pos.X, Pos.Y, TerrainZ);
			Pt.bIsWaterfall = false;
			River.Points.Add(Pt);
		}

		// Step 2: Enforce monotonic downhill — river never flows upward
		// On a plateau this means the river stays at plateau height
		// until the cliff edge where it drops
		for (int32 i = 1; i < River.Points.Num(); i++)
		{
			if (River.Points[i].Position.Z > River.Points[i - 1].Position.Z)
				River.Points[i].Position.Z = River.Points[i - 1].Position.Z;
		}

		// Step 3: Detect waterfalls — steep gradient between consecutive points
		for (int32 i = 0; i < River.Points.Num() - 1; i++)
		{
			float ZDiff = River.Points[i].Position.Z - River.Points[i + 1].Position.Z;
			float XYDist = FVector::Dist2D(River.Points[i].Position, River.Points[i + 1].Position);
			if (XYDist > 0.1f && ZDiff / XYDist > WaterfallThreshold)
			{
				River.Points[i].bIsWaterfall = true;
			}
		}

		Rivers.Add(MoveTemp(River));
	}
}

void AIslandGenerator::CarveRiverBeds(TArray<FVector>& Vertices)
{
	int32 NumVerts = Vertices.Num();
	FSimplexNoise WidthNoise(Seed + 7777);

	// Helper: compute noise-modulated width at a river point
	auto GetRiverWidth = [&](const FRiverPoint& RP, float Progress) -> float
	{
		float BaseW = RiverWidth * (0.7f + Progress * 0.3f);
		float NoiseVal = WidthNoise.Noise2D(RP.Position.X * 0.005f, RP.Position.Y * 0.005f);
		float W = BaseW * (1.0f + RiverWidthVariation * NoiseVal * 0.5f);
		return FMath::Max(W, RiverWidth * 0.4f);
	};

	// Pass 1: Carve the river channel with soft banks
	for (const FRiverPath& River : Rivers)
	{
		int32 PathLen = River.Points.Num();
		for (int32 pi = 0; pi < PathLen; pi++)
		{
			const FRiverPoint& RP = River.Points[pi];
			if (RP.bIsWaterfall) continue;

			float Progress = (float)pi / (float)(PathLen - 1);
			float W = GetRiverWidth(RP, Progress);

			// Basin: not just the point after waterfall, but next 3 points (smooth transition)
			bool bIsBasin = false;
			float BasinBlend = 0.0f;
			for (int32 lookback = 1; lookback <= 4; lookback++)
			{
				if (pi - lookback >= 0 && River.Points[pi - lookback].bIsWaterfall)
				{
					bIsBasin = true;
					BasinBlend = 1.0f - (float)(lookback - 1) / 4.0f;
					break;
				}
			}
			if (bIsBasin)
			{
				float BasinW = FMath::Lerp(W, WaterfallBasinSize, BasinBlend);
				W = FMath::Max(W, BasinW);
			}

			float Depth = bIsBasin ? RiverDepth * (1.0f + 0.5f * BasinBlend) : RiverDepth;

			// Soft bank: extend carve zone beyond the river core
			float SoftW = W * (1.0f + RiverBankSoftness);

			for (int32 i = 0; i < NumVerts; i++)
			{
				float D = FVector::Dist2D(Vertices[i], RP.Position);
				if (D < SoftW)
				{
					float Nd = D / SoftW;
					// Smooth cosine-based profile across the full width:
					// Center = full depth, edge = zero, C1-continuous everywhere
					float DepthFactor = 0.5f * (1.0f + FMath::Cos(Nd * PI));

					float TargetZ = RP.Position.Z - Depth * DepthFactor;
					if (TargetZ < Vertices[i].Z)
					{
						Vertices[i].Z = FMath::Lerp(Vertices[i].Z, TargetZ, 0.8f);
					}
				}
			}
		}
	}

	// Pass 2: Correction — ensure NO terrain vertex within the river corridor
	// is above the water surface — uses same noise-modulated width
	for (const FRiverPath& River : Rivers)
	{
		int32 PathLen = River.Points.Num();

		for (int32 i = 0; i < NumVerts; i++)
		{
			float ClosestDist = FLT_MAX;
			float ClosestRiverZ = 0.0f;
			float ClosestWidth = 0.0f;

			for (int32 pi = 0; pi < PathLen; pi++)
			{
				const FRiverPoint& RP = River.Points[pi];
				float D = FVector::Dist2D(Vertices[i], RP.Position);
				if (D < ClosestDist)
				{
					ClosestDist = D;
					ClosestRiverZ = RP.Position.Z;
					float Progress = (float)pi / (float)(PathLen - 1);
					ClosestWidth = GetRiverWidth(RP, Progress);
				}
			}

			if (ClosestDist < ClosestWidth)
			{
				float WaterSurfaceZ = ClosestRiverZ + 1.0f;
				if (Vertices[i].Z > WaterSurfaceZ)
				{
					Vertices[i].Z = WaterSurfaceZ;
				}
			}
		}
	}

	// Pass 3: Smooth the river corridor to prevent sharp edges at banks
	for (const FRiverPath& River : Rivers)
	{
		// Collect all vertices in the river corridor — include the soft bank zone
		float CorridorWidth = RiverWidth * (1.0f + RiverBankSoftness) * 1.3f;
		TSet<int32> Corridor;
		for (const FRiverPoint& RP : River.Points)
		{
			for (int32 i = 0; i < NumVerts; i++)
			{
				if (FVector::Dist2D(Vertices[i], RP.Position) < CorridorWidth)
				{
					Corridor.Add(i);
				}
			}
		}

		// 4 smoothing passes for soft bank transitions
		for (int32 Pass = 0; Pass < 4; Pass++)
		{
			TArray<float> SmZ;
			SmZ.SetNum(NumVerts);
			for (int32 i = 0; i < NumVerts; i++) SmZ[i] = Vertices[i].Z;

			for (int32 Vi : Corridor)
			{
				if (Vi == 0)
				{
					// Center vertex: average of ring 1
					float Avg = 0.0f;
					for (int32 ss = 0; ss < Segments; ss++)
						Avg += Vertices[VertexIndex(1, ss)].Z;
					SmZ[0] = FMath::Lerp(Vertices[0].Z, Avg / Segments, 0.4f);
					continue;
				}

				int32 r = (Vi - 1) / Segments + 1;
				int32 s = (Vi - 1) % Segments;
				if (r < 1 || r > Rings) continue;

				float Avg = 0.0f; int32 Cnt = 0;
				Avg += Vertices[VertexIndex(r, (s-1+Segments)%Segments)].Z; Cnt++;
				Avg += Vertices[VertexIndex(r, (s+1)%Segments)].Z; Cnt++;
				if (r > 1) { Avg += Vertices[VertexIndex(r-1, s)].Z; Cnt++; }
				else { Avg += Vertices[0].Z; Cnt++; }
				if (r < Rings) { Avg += Vertices[VertexIndex(r+1, s)].Z; Cnt++; }
				SmZ[Vi] = FMath::Lerp(Vertices[Vi].Z, Avg / Cnt, 0.4f);
			}

			for (int32 Vi : Corridor)
				Vertices[Vi].Z = SmZ[Vi];
		}
	}
}

void AIslandGenerator::BuildRiverMesh()
{
	RiverMesh->ClearAllMeshSections();
	if (Rivers.Num() == 0) return;

	FSimplexNoise WidthNoise(Seed + 7777); // same seed as CarveRiverBeds
	FColor RC = WaterColor.ToFColor(true);
	FColor WFC = WaterfallColor.ToFColor(true);
	int32 SectionIdx = 0;

	for (const FRiverPath& River : Rivers)
	{
		if (River.Points.Num() < 3) continue;

		int32 PLen = River.Points.Num();

		// Pre-compute per-point data shared by both river and waterfall sections
		struct FRiverVertPair
		{
			FVector Left, Right;
			FVector2D UVL, UVR;
			bool bIsWaterfall;
		};
		TArray<FRiverVertPair> VertPairs;
		VertPairs.SetNum(PLen);
		float AccumDist = 0.0f;

		for (int32 i = 0; i < PLen; i++)
		{
			const FRiverPoint& P = River.Points[i];
			float Progress = (float)i / (float)(PLen - 1);

			if (i > 0)
				AccumDist += FVector::Dist(River.Points[i - 1].Position, P.Position);

			// Direction (averaged)
			FVector D = FVector::ZeroVector;
			if (i < PLen - 1) D += River.Points[i + 1].Position - P.Position;
			if (i > 0) D += P.Position - River.Points[i - 1].Position;
			D.Z = 0;
			D = D.GetSafeNormal();
			if (D.IsNearlyZero()) D = FVector::ForwardVector;

			FVector RightDir = FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal();
			if (RightDir.IsNearlyZero()) RightDir = FVector::RightVector;

			// Noise-modulated width (matching CarveRiverBeds)
			float BaseHalfW = RiverWidth * (0.5f + Progress * 0.2f);
			float NoiseVal = WidthNoise.Noise2D(P.Position.X * 0.005f, P.Position.Y * 0.005f);
			float HalfW = BaseHalfW * (1.0f + RiverWidthVariation * NoiseVal * 0.5f);
			HalfW = FMath::Max(HalfW, RiverWidth * 0.2f);

			float WZ = P.Position.Z + 4.0f;

			VertPairs[i].Left  = FVector(P.Position.X + RightDir.X * HalfW, P.Position.Y + RightDir.Y * HalfW, WZ);
			VertPairs[i].Right = FVector(P.Position.X - RightDir.X * HalfW, P.Position.Y - RightDir.Y * HalfW, WZ);
			float V = AccumDist * 0.005f;
			VertPairs[i].UVL = FVector2D(0.0f, V);
			VertPairs[i].UVR = FVector2D(1.0f, V);
			VertPairs[i].bIsWaterfall = P.bIsWaterfall;
		}

		// Helper: emit a contiguous run of quads as a mesh section
		auto EmitSection = [&](int32 StartPt, int32 EndPt, bool bWaterfall)
		{
			int32 RunLen = EndPt - StartPt + 1;
			if (RunLen < 2) return;

			TArray<FVector> Verts;
			TArray<int32> Tris;
			TArray<FVector2D> UVs;
			TArray<FVector> Norms;
			TArray<FColor> Colors;

			FColor C = bWaterfall ? WFC : RC;

			for (int32 j = StartPt; j <= EndPt; j++)
			{
				Verts.Add(VertPairs[j].Left);
				Verts.Add(VertPairs[j].Right);
				// Waterfall normals should face outward (use averaged direction), river = up
				Norms.Add(FVector::UpVector);
				Norms.Add(FVector::UpVector);
				UVs.Add(VertPairs[j].UVL);
				UVs.Add(VertPairs[j].UVR);
				Colors.Add(C);
				Colors.Add(C);
			}

			for (int32 j = 0; j < RunLen - 1; j++)
			{
				int32 TL = j * 2, TR = j * 2 + 1;
				int32 BL = (j + 1) * 2, BR = (j + 1) * 2 + 1;
				Tris.Add(TL); Tris.Add(TR); Tris.Add(BL);
				Tris.Add(TR); Tris.Add(BR); Tris.Add(BL);
			}

			if (Tris.Num() == 0) return;

			TArray<FProcMeshTangent> Tangents;
			Tangents.SetNum(Verts.Num());
			for (int32 j = 0; j < Verts.Num(); j++)
				Tangents[j] = FProcMeshTangent(FVector::ForwardVector, false);

			RiverMesh->CreateMeshSection(SectionIdx, Verts, Tris, Norms, UVs, Colors, Tangents, false);

			// Waterfall sections: opaque vertex color material
			// River sections: translucent water material
			if (bWaterfall)
			{
				if (VertexColorMaterial)
					RiverMesh->SetMaterial(SectionIdx, VertexColorMaterial);
			}
			else
			{
				if (VertexColorMaterial)
					RiverMesh->SetMaterial(SectionIdx, VertexColorMaterial);
			}
			SectionIdx++;
		};

		// Split the river into runs of same type (waterfall vs normal)
		// Include 1 point of overlap at transitions for seamless joins
		int32 RunStart = 0;
		bool bCurrentWaterfall = VertPairs[0].bIsWaterfall;

		for (int32 i = 1; i < PLen; i++)
		{
			bool bThisWaterfall = VertPairs[i].bIsWaterfall;

			// Also treat the point AFTER a waterfall as waterfall for visual continuity
			if (i > 0 && VertPairs[i - 1].bIsWaterfall)
				bThisWaterfall = true;

			if (bThisWaterfall != bCurrentWaterfall)
			{
				// Emit previous run (overlap by 1 point for seamless join)
				EmitSection(RunStart, i, bCurrentWaterfall);
				RunStart = i; // start new run from this point (shared vertex)
				bCurrentWaterfall = bThisWaterfall;
			}
		}
		// Emit final run
		EmitSection(RunStart, PLen - 1, bCurrentWaterfall);
	}

	RiverMesh->SetCastShadow(false);
}

// ============================================================
// Cliff Walls — vertical skirt from top edge downward
// ============================================================

void AIslandGenerator::BuildCliffWalls()
{
	const FProcMeshSection* TopSection = TopMesh->GetProcMeshSection(0);
	const FProcMeshSection* BotSection = BottomMesh->GetProcMeshSection(0);
	if (!TopSection || TopSection->ProcVertexBuffer.Num() == 0) return;
	if (!BotSection || BotSection->ProcVertexBuffer.Num() == 0) return;

	FSimplexNoise Noise(Seed + 5555);

	int32 NumVerts = (CliffSteps + 1) * Segments;
	TArray<FVector> Vertices;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	TArray<int32> Triangles;
	Vertices.SetNum(NumVerts);
	UVs.SetNum(NumVerts);
	Colors.SetNum(NumVerts);
	CliffVertexMeta.SetNumZeroed(NumVerts);

	// Pre-compute ledge positions (T values along the cliff)
	TArray<float> LedgeTs;
	for (int32 L = 0; L < CliffLedgeCount; L++)
	{
		// Distribute ledges in the middle 20%-80% of the cliff
		float LedgeNoise = Noise.Noise2D(L * 123.0f + Seed * 0.5f, 0.0f);
		float BaseT = 0.25f + (float)L / FMath::Max(1.0f, (float)CliffLedgeCount) * 0.5f;
		BaseT += LedgeNoise * 0.08f;
		LedgeTs.Add(FMath::Clamp(BaseT, 0.15f, 0.85f));
	}

	for (int32 s = 0; s < Segments; s++)
	{
		int32 EdgeIdx = VertexIndex(Rings, s);

		FVector TopPos = TopSection->ProcVertexBuffer[EdgeIdx].Position;
		FVector BotPos = BotSection->ProcVertexBuffer[EdgeIdx].Position;

		float TopZ = TopPos.Z;
		float BotZ = BotPos.Z;
		float CliffHeight = TopZ - BotZ;

		FVector Outward = FVector(TopPos.X, TopPos.Y, 0).GetSafeNormal();

		// Per-segment noise for variation
		float SegNoise = Noise.Noise2D(TopPos.X * 0.005f, TopPos.Y * 0.005f);

		for (int32 step = 0; step <= CliffSteps; step++)
		{
			float T = (float)step / (float)CliffSteps;
			int32 VIdx = step * Segments + s;
			float LedgeOffset = 0.0f; // declared here so it's available for metadata

			if (step == 0)
			{
				Vertices[VIdx] = TopPos; // already includes edge overhang from TopMesh
			}
			else if (step == CliffSteps)
			{
				Vertices[VIdx] = BotPos;
			}
			else
			{
				float Z = FMath::Lerp(TopZ, BotZ, T);

				// --- 3.1: Parametric cliff profile ---
				// Overhang: bulge outward near top (T ~ 0.0-0.3)
				float OverhangProfile = FMath::Exp(-T * 5.0f) * CliffOverhang;

				// Undercut: carve inward in the middle (T ~ 0.3-0.7)
				float UndercutCenter = 0.5f;
				float UndercutWidth = 0.3f;
				float UndercutDist = FMath::Abs(T - UndercutCenter) / UndercutWidth;
				float UndercutProfile = -FMath::Exp(-UndercutDist * UndercutDist * 2.0f) * CliffUndercut;

				// Taper: narrow inward at the bottom (T ~ 0.7-1.0)
				float TaperProfile = -FMath::Pow(FMath::Max(T - 0.6f, 0.0f) / 0.4f, 2.0f) * CliffTaper;

				float ProfileOffset = (OverhangProfile + UndercutProfile + TaperProfile) * CliffHeight * 0.15f;

				// --- 3.2: Rock ledges ---
				for (int32 L = 0; L < LedgeTs.Num(); L++)
				{
					float LedgeT = LedgeTs[L];
					float DistToLedge = FMath::Abs(T - LedgeT);
					// Per-segment ledge variation
					float LedgeNoise = Noise.Noise2D(TopPos.X * 0.01f + L * 200.0f, TopPos.Y * 0.01f);
					float ThisLedgeDepth = CliffLedgeDepth * (0.6f + FMath::Abs(LedgeNoise) * 0.8f);
					float ThisLedgeWidth = CliffLedgeWidth * (0.7f + FMath::Abs(LedgeNoise) * 0.6f);

					if (DistToLedge < ThisLedgeWidth)
					{
						// Flat top, rounded edge profile
						float LedgeNd = DistToLedge / ThisLedgeWidth;
						float LedgeFactor = FMath::Cos(LedgeNd * PI * 0.5f);
						LedgeOffset = FMath::Max(LedgeOffset, ThisLedgeDepth * LedgeFactor);
					}
				}

				// Wall roughness noise — allow some noise near the top for edge softening
				float SeamBlend = FMath::Min(4.0f * T, 4.0f * (1.0f - T)); // linear fade at both seams
				SeamBlend = FMath::Clamp(SeamBlend, 0.0f, 1.0f);
				float WallNoise = Noise.Noise2D(
					TopPos.X * 0.008f + step * 40.0f,
					TopPos.Y * 0.008f) * 25.0f * SeamBlend;

				// Additional medium-frequency noise for rockface variation
				float MedNoise = Noise.Noise2D(
					TopPos.X * 0.02f + step * 20.0f + 500.0f,
					TopPos.Y * 0.02f) * 12.0f * SeamBlend;

				float TotalOffset = ProfileOffset + LedgeOffset + WallNoise + MedNoise;

				Vertices[VIdx] = FVector(
					TopPos.X + Outward.X * TotalOffset,
					TopPos.Y + Outward.Y * TotalOffset,
					Z);
			}

			// World-space UVs: horizontal = world XY, vertical = cliff depth
			UVs[VIdx] = FVector2D(
				(Vertices[VIdx].X + Vertices[VIdx].Y) * UVScale,
				Vertices[VIdx].Z * UVScale);

			// --- 3.3: Cliff color variation ---
			// Base rock color gradient (top to bottom)
			FLinearColor RockColor = FMath::Lerp(
				FLinearColor(RockColorTop), FLinearColor(RockColorBottom), T);

			// Strata: horizontal rock layers with alternating brightness
			float StrataWave = 0.0f;
			if (CliffStrataCount > 0)
			{
				float StrataPhase = T * CliffStrataCount;
				StrataWave = FMath::Sin(StrataPhase * PI * 2.0f);
				float StrataNoise = Noise.Noise2D(TopPos.X * 0.015f + 333.0f, T * 50.0f);
				StrataWave = StrataWave * 0.6f + StrataNoise * 0.4f;
				RockColor *= (1.0f + StrataWave * CliffStrataVariation);
			}

			// General noise variation
			float ColorNoise = Noise.Noise2D(TopPos.X * 0.01f + step * 15.0f, TopPos.Y * 0.01f);
			RockColor *= (0.85f + ColorNoise * 0.15f);

			// Moss on surfaces that face roughly north (negative Y in UE)
			float MossFactor = 0.0f;
			if (CliffMossAmount > 0.0f)
			{
				float NorthFacing = FMath::Max(0.0f, -Outward.Y);
				float MossNoise = Noise.Noise2D(TopPos.X * 0.03f + 777.0f, TopPos.Y * 0.03f + T * 20.0f);
				MossFactor = NorthFacing * CliffMossAmount * FMath::Clamp(MossNoise + 0.3f, 0.0f, 1.0f);
				MossFactor *= FMath::Clamp(1.0f - T * 1.2f, 0.0f, 1.0f);
				for (float LedgeT : LedgeTs)
				{
					if (FMath::Abs(T - LedgeT) < CliffLedgeWidth * 1.5f)
						MossFactor = FMath::Max(MossFactor, CliffMossAmount * 0.6f);
				}
				RockColor = FMath::Lerp(RockColor, FLinearColor(CliffMossColor), MossFactor);
			}

			// Weathering: darker in crevices (where undercut is deepest)
			float UndercutDist2 = FMath::Abs(T - 0.5f) / 0.3f;
			float CreviceDark = FMath::Exp(-UndercutDist2 * UndercutDist2 * 2.0f) * CliffUndercut * 0.3f;
			RockColor *= (1.0f - CreviceDark);

			RockColor = RockColor.GetClamped();
			Colors[VIdx] = RockColor.ToFColor(true);

			// --- Store cliff metadata ---
			FCliffVertexMeta& CMeta = CliffVertexMeta[VIdx];
			CMeta.DepthT = T;
			CMeta.MossFactor = MossFactor;
			CMeta.LedgeFactor = LedgeOffset / FMath::Max(CliffLedgeDepth, 1.0f);
			CMeta.StrataValue = StrataWave;
			CMeta.Weathering = CreviceDark;
		}
	}

	// Triangles: vertical strips, CW winding facing outward
	for (int32 step = 0; step < CliffSteps; step++)
	{
		for (int32 s = 0; s < Segments; s++)
		{
			int32 Next = (s + 1) % Segments;
			int32 TL = step * Segments + s;
			int32 TR = step * Segments + Next;
			int32 BL = (step + 1) * Segments + s;
			int32 BR = (step + 1) * Segments + Next;

			Triangles.Add(TL);
			Triangles.Add(TR);
			Triangles.Add(BL);

			Triangles.Add(TR);
			Triangles.Add(BR);
			Triangles.Add(BL);
		}
	}

	TArray<FVector> Normals;
	ComputeSmoothNormals(Vertices, Triangles, Normals);

	// Fix seam normals: copy from adjacent meshes for lighting continuity
	for (int32 s = 0; s < Segments; s++)
	{
		int32 EdgeIdx = VertexIndex(Rings, s);

		int32 TopVIdx = 0 * Segments + s;
		if (EdgeIdx < TopSection->ProcVertexBuffer.Num())
			Normals[TopVIdx] = TopSection->ProcVertexBuffer[EdgeIdx].Normal;

		int32 BotVIdx = CliffSteps * Segments + s;
		if (EdgeIdx < BotSection->ProcVertexBuffer.Num())
			Normals[BotVIdx] = BotSection->ProcVertexBuffer[EdgeIdx].Normal;
	}

	TArray<FProcMeshTangent> Tangents;
	Tangents.SetNum(NumVerts);
	for (int32 i = 0; i < NumVerts; i++)
	{
		Tangents[i] = FProcMeshTangent(FVector::UpVector, false);
	}

	CliffMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
	if (VertexColorMaterial)
	{
		CliffMesh->SetMaterial(0, VertexColorMaterial);
	}
}

// ============================================================
// Phase 6: Bottom Shell
// ============================================================

void AIslandGenerator::BuildBottomMesh()
{
	// Read top mesh vertices to build bottom
	const FProcMeshSection* TopSection = TopMesh->GetProcMeshSection(0);
	if (!TopSection || TopSection->ProcVertexBuffer.Num() == 0) return;

	int32 NumVerts = 1 + Rings * Segments;
	TArray<FVector> Vertices;
	TArray<FVector2D> UVs;
	TArray<int32> Triangles;
	Vertices.SetNum(NumVerts);
	UVs.SetNum(NumVerts);

	FSimplexNoise Noise(Seed + 9999);

	// Center
	float TopCenterZ = TopSection->ProcVertexBuffer[0].Position.Z;
	float CenterBottomZ = -BottomDepth;
	CenterBottomZ = FMath::Min(CenterBottomZ, TopCenterZ - 50.0f);
	Vertices[0] = FVector(0, 0, CenterBottomZ);
	UVs[0] = FVector2D(0.0f, 0.0f);

	for (int32 r = 1; r <= Rings; r++)
	{
		float RingFrac = (float)r / (float)Rings;

		for (int32 s = 0; s < Segments; s++)
		{
			int32 Idx = VertexIndex(r, s);
			const FVector& TopPos = TopSection->ProcVertexBuffer[Idx].Position;

			// Bottom depth tapers toward edge
			float EdgeFactor = FMath::Pow(RingFrac, BottomSteepness);
			float Depth = BottomDepth * (1.0f - EdgeFactor);

			// Add some noise to bottom
			float BNoise = Noise.Noise2D(TopPos.X * 0.003f, TopPos.Y * 0.003f) * Depth * 0.15f;

			float BottomZ = -Depth + BNoise;

			// Clamp: bottom must be below top
			BottomZ = FMath::Min(BottomZ, TopPos.Z - 10.0f);

			Vertices[Idx] = FVector(TopPos.X, TopPos.Y, BottomZ);
			UVs[Idx] = FVector2D(TopPos.X * UVScale, TopPos.Y * UVScale);
		}
	}

	// Triangles — flipped winding for outward-facing normals on bottom
	// Center fan (CCW from above = front-face from below, reversed cross gives DOWN normals)
	for (int32 s = 0; s < Segments; s++)
	{
		int32 Next = (s + 1) % Segments;
		Triangles.Add(0);
		Triangles.Add(VertexIndex(1, s));
		Triangles.Add(VertexIndex(1, Next));
	}

	// Ring quads (CCW from above = visible from below)
	for (int32 r = 1; r < Rings; r++)
	{
		for (int32 s = 0; s < Segments; s++)
		{
			int32 Next = (s + 1) % Segments;

			int32 TL = VertexIndex(r, s);
			int32 TR = VertexIndex(r, Next);
			int32 BL = VertexIndex(r + 1, s);
			int32 BR = VertexIndex(r + 1, Next);

			Triangles.Add(TL);
			Triangles.Add(BL);
			Triangles.Add(TR);

			Triangles.Add(BL);
			Triangles.Add(BR);
			Triangles.Add(TR);
		}
	}

	// Normals
	TArray<FVector> Normals;
	ComputeSmoothNormals(Vertices, Triangles, Normals);

	// Colors
	TArray<FColor> Colors;
	Colors.SetNum(NumVerts);
	for (int32 i = 0; i < NumVerts; i++)
	{
		float NR = (i > 0) ? ((float)((i - 1) / Segments + 1) / (float)Rings) : 0.0f;
		Colors[i] = ComputeBottomColor(Vertices[i], NR);
	}

	// Tangents
	TArray<FProcMeshTangent> Tangents;
	Tangents.SetNum(NumVerts);
	for (int32 i = 0; i < NumVerts; i++)
	{
		FVector T = FVector::CrossProduct(Normals[i], FVector::UpVector);
		if (T.IsNearlyZero()) T = FVector::ForwardVector;
		Tangents[i] = FProcMeshTangent(T.GetSafeNormal(), false);
	}

	BottomMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
	if (VertexColorMaterial)
	{
		BottomMesh->SetMaterial(0, VertexColorMaterial);
	}
}

// ============================================================
// Dynamic Lake Water — contour-fitted to terrain
// ============================================================

void AIslandGenerator::BuildWaterMesh()
{
	WaterMesh->ClearAllMeshSections();
	if (DetectedLakes.Num() == 0) return;

	const FProcMeshSection* TopSection = TopMesh->GetProcMeshSection(0);
	if (!TopSection || TopSection->ProcVertexBuffer.Num() == 0) return;

	// Terrain height sampler from the finalized top mesh
	auto SampleTerrainZ = [&](float X, float Y) -> float
	{
		float D2C = FMath::Sqrt(X * X + Y * Y);
		float Ang = FMath::Atan2(Y, X); if (Ang < 0) Ang += 2.0f * PI;
		int32 aS = FMath::Clamp((int32)(Ang / (2.0f * PI) * Segments), 0, Segments - 1);
		int32 aR = FMath::Clamp((int32)(D2C / Radius * Rings), 1, Rings);
		float BestDist = FLT_MAX;
		float BestZ = 0.0f;
		for (int32 dr = -3; dr <= 3; dr++)
			for (int32 ds = -3; ds <= 3; ds++)
			{
				int32 r = FMath::Clamp(aR + dr, 1, Rings);
				int32 s = (aS + ds + Segments) % Segments;
				int32 Idx = VertexIndex(r, s);
				if (Idx >= TopSection->ProcVertexBuffer.Num()) continue;
				const FVector& P = TopSection->ProcVertexBuffer[Idx].Position;
				float D = FMath::Square(P.X - X) + FMath::Square(P.Y - Y);
				if (D < BestDist) { BestDist = D; BestZ = P.Z; }
			}
		return BestZ;
	};

	FColor WC = WaterColor.ToFColor(true);
	int32 SectionIdx = 0;
	int32 LakeSegs = LakeEdgeSegments;

	for (const FLakeInfo& Lake : DetectedLakes)
	{
		if (Lake.BasinRadius < 10.0f) continue;

		float WaterSurfaceZ = Lake.WaterZ + 3.0f;

		// --- 2.1: Find terrain-conforming edge per angle ---
		TArray<float> EdgeRadii;
		EdgeRadii.SetNum(LakeSegs);
		float StepSize = 5.0f;
		float MaxSearch = Lake.BasinRadius * 1.5f;
		float FallbackR = Lake.BasinRadius * 0.85f;

		for (int32 s = 0; s < LakeSegs; s++)
		{
			float A = (float)s / (float)LakeSegs * 2.0f * PI;
			float DirX = FMath::Cos(A);
			float DirY = FMath::Sin(A);

			float FoundR = FallbackR;
			float PrevDist = 0.0f;

			for (float Dist = StepSize; Dist < MaxSearch; Dist += StepSize)
			{
				float SX = Lake.Center.X + DirX * Dist;
				float SY = Lake.Center.Y + DirY * Dist;
				float TZ = SampleTerrainZ(SX, SY);

				if (TZ > WaterSurfaceZ)
				{
					// Bisection refinement
					float Lo = PrevDist;
					float Hi = Dist;
					for (int32 Ref = 0; Ref < 5; Ref++)
					{
						float Mid = (Lo + Hi) * 0.5f;
						float MZ = SampleTerrainZ(
							Lake.Center.X + DirX * Mid,
							Lake.Center.Y + DirY * Mid);
						if (MZ > WaterSurfaceZ) Hi = Mid;
						else Lo = Mid;
					}
					FoundR = (Lo + Hi) * 0.5f;
					break;
				}
				PrevDist = Dist;
			}

			// Clamp to reasonable range
			EdgeRadii[s] = FMath::Clamp(FoundR, Lake.BasinRadius * 0.2f, Lake.BasinRadius * 1.2f);
		}

		// Smooth edge radii to avoid jagged water boundary
		for (int32 Pass = 0; Pass < 2; Pass++)
		{
			TArray<float> Smoothed;
			Smoothed.SetNum(LakeSegs);
			for (int32 s = 0; s < LakeSegs; s++)
			{
				int32 Prev = (s - 1 + LakeSegs) % LakeSegs;
				int32 Next = (s + 1) % LakeSegs;
				Smoothed[s] = EdgeRadii[Prev] * 0.25f + EdgeRadii[s] * 0.5f + EdgeRadii[Next] * 0.25f;
			}
			EdgeRadii = MoveTemp(Smoothed);
		}

		// Find max radius for UV normalization
		float MaxEdgeR = 1.0f;
		for (float R : EdgeRadii) MaxEdgeR = FMath::Max(MaxEdgeR, R);

		// --- Build mesh ---
		int32 NV = 1 + LakeSegs;
		TArray<FVector> WV;
		TArray<FVector2D> WU;
		TArray<FVector> WN;
		TArray<FColor> WC2;
		TArray<int32> WT;
		WV.SetNum(NV); WU.SetNum(NV); WN.SetNum(NV); WC2.SetNum(NV);

		// Center
		WV[0] = FVector(Lake.Center.X, Lake.Center.Y, WaterSurfaceZ);
		WU[0] = FVector2D(0.5f, 0.5f);
		WN[0] = FVector::UpVector;
		WC2[0] = WC;

		// Edge ring — terrain-conforming
		for (int32 s = 0; s < LakeSegs; s++)
		{
			float A = (float)s / (float)LakeSegs * 2.0f * PI;
			float R = EdgeRadii[s];
			WV[1+s] = FVector(Lake.Center.X + FMath::Cos(A) * R,
			                   Lake.Center.Y + FMath::Sin(A) * R,
			                   WaterSurfaceZ);
			float UVNorm = R / MaxEdgeR;
			WU[1+s] = FVector2D(0.5f + FMath::Cos(A) * UVNorm * 0.5f,
			                     0.5f + FMath::Sin(A) * UVNorm * 0.5f);
			WN[1+s] = FVector::UpVector;
			WC2[1+s] = WC;
		}

		// Fan triangles (CW)
		for (int32 s = 0; s < LakeSegs; s++)
		{
			WT.Add(0);
			WT.Add(1 + (s + 1) % LakeSegs);
			WT.Add(1 + s);
		}

		TArray<FProcMeshTangent> WTan;
		WTan.SetNum(NV);
		for (int32 i = 0; i < NV; i++)
			WTan[i] = FProcMeshTangent(FVector::ForwardVector, false);

		WaterMesh->CreateMeshSection(SectionIdx, WV, WT, WN, WU, WC2, WTan, false);
		if (VertexColorMaterial)
			WaterMesh->SetMaterial(SectionIdx, VertexColorMaterial);
		SectionIdx++;
	}

	WaterMesh->SetCastShadow(false);
}
