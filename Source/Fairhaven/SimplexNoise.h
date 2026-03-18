// SimplexNoise.h — Open Simplex 2D noise utility for Fairhaven
#pragma once

#include "CoreMinimal.h"

class FAIRHAVEN_API FSimplexNoise
{
public:
	explicit FSimplexNoise(int32 InSeed = 0);

	/** Single-sample 2D simplex noise, returns [-1, 1]. */
	float Noise2D(float X, float Y) const;

	/** Fractal Brownian Motion — layered noise. */
	float FBM(float X, float Y, int32 Octaves, float Lacunarity = 2.0f, float Gain = 0.5f) const;

private:
	uint8 Perm[512];
	uint8 Perm12[512];

	static const float Grad3[12][3];

	void Seed(int32 InSeed);
	float DotGrad(int32 Hash, float X, float Y) const;
};
