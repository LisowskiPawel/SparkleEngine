#ifndef SPARKLE_RAY_TRACED_SHADOW_SIGNAL_PACKING_HLSLI
#define SPARKLE_RAY_TRACED_SHADOW_SIGNAL_PACKING_HLSLI

#include "/Engine/RayTracing/Shadows/RayTracedShadowSignals.hlsli"

float4 PackShadowSignal(ShadowVisibilitySample signal)
{
	return float4(signal.Visibility, signal.HitDistance, signal.Confidence, signal.MaxDistance);
}

float DecodeShadowVisibility(float4 packedSignal)
{
	return packedSignal.x;
}

#endif
