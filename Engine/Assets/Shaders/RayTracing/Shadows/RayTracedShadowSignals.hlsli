#ifndef SPARKLE_RAY_TRACED_SHADOW_SIGNALS_HLSLI
#define SPARKLE_RAY_TRACED_SHADOW_SIGNALS_HLSLI

struct ShadowVisibilitySample
{
	float Visibility;
	float HitDistance;
	float Confidence;
	float MaxDistance;
};

ShadowVisibilitySample BuildShadowSignal(bool bOccluded, float hitDistance, float maxDistance)
{
	const ShadowVisibilitySample signal = {bOccluded ? 0.0f : 1.0f, bOccluded ? hitDistance : maxDistance, 1.0f, maxDistance};
	return signal;
}

#endif
