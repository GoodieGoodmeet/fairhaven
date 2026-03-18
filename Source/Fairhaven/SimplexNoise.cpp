// SimplexNoise.cpp — 2D Simplex Noise implementation
#include "SimplexNoise.h"

const float FSimplexNoise::Grad3[12][3] = {
	{1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},
	{1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},
	{0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1}
};

FSimplexNoise::FSimplexNoise(int32 InSeed)
{
	Seed(InSeed);
}

void FSimplexNoise::Seed(int32 InSeed)
{
	// Fisher-Yates shuffle of [0..255]
	uint8 Source[256];
	for (int32 i = 0; i < 256; i++) Source[i] = (uint8)i;

	FRandomStream Rng(InSeed);
	for (int32 i = 255; i > 0; i--)
	{
		int32 j = Rng.RandRange(0, i);
		Swap(Source[i], Source[j]);
	}

	for (int32 i = 0; i < 512; i++)
	{
		Perm[i] = Source[i & 255];
		Perm12[i] = Perm[i] % 12;
	}
}

float FSimplexNoise::DotGrad(int32 Hash, float X, float Y) const
{
	int32 H = Hash & 11;
	return Grad3[H][0] * X + Grad3[H][1] * Y;
}

float FSimplexNoise::Noise2D(float X, float Y) const
{
	// Skewing / unskewing factors for 2D
	const float F2 = 0.3660254037844386f;  // (sqrt(3) - 1) / 2
	const float G2 = 0.21132486540518713f; // (3 - sqrt(3)) / 6

	float S = (X + Y) * F2;
	int32 I = FMath::FloorToInt32(X + S);
	int32 J = FMath::FloorToInt32(Y + S);

	float T = (I + J) * G2;
	float X0 = X - (I - T);
	float Y0 = Y - (J - T);

	int32 I1, J1;
	if (X0 > Y0) { I1 = 1; J1 = 0; }
	else          { I1 = 0; J1 = 1; }

	float X1 = X0 - I1 + G2;
	float Y1 = Y0 - J1 + G2;
	float X2 = X0 - 1.0f + 2.0f * G2;
	float Y2 = Y0 - 1.0f + 2.0f * G2;

	int32 II = I & 255;
	int32 JJ = J & 255;

	float N0, N1, N2;

	float T0 = 0.5f - X0*X0 - Y0*Y0;
	if (T0 < 0) N0 = 0.0f;
	else { T0 *= T0; N0 = T0 * T0 * DotGrad(Perm[II + Perm[JJ]], X0, Y0); }

	float T1 = 0.5f - X1*X1 - Y1*Y1;
	if (T1 < 0) N1 = 0.0f;
	else { T1 *= T1; N1 = T1 * T1 * DotGrad(Perm[II + I1 + Perm[JJ + J1]], X1, Y1); }

	float T2 = 0.5f - X2*X2 - Y2*Y2;
	if (T2 < 0) N2 = 0.0f;
	else { T2 *= T2; N2 = T2 * T2 * DotGrad(Perm[II + 1 + Perm[JJ + 1]], X2, Y2); }

	// Scale to [-1, 1]
	return 70.0f * (N0 + N1 + N2);
}

float FSimplexNoise::FBM(float X, float Y, int32 Octaves, float Lacunarity, float Gain) const
{
	float Sum = 0.0f;
	float Amp = 1.0f;
	float Freq = 1.0f;
	float Max = 0.0f;

	for (int32 i = 0; i < Octaves; i++)
	{
		Sum += Amp * Noise2D(X * Freq, Y * Freq);
		Max += Amp;
		Amp *= Gain;
		Freq *= Lacunarity;
	}

	return Sum / Max;
}
