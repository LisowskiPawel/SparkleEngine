// Stores unit world directions in the G-buffer without spending another color attachment.

#pragma once

// Signed octahedral mapping (Cigolle et al. 2014, JCGT, and NVIDIA Donut, utils.hlsli).
namespace GBufferDirections
{
	float2 Fold(float2 projected)
	{
		const float2 signs = float2(projected.x < 0.0f ? -1.0f : 1.0f, projected.y < 0.0f ? -1.0f : 1.0f);
		const float2 folded = (1.0f - abs(projected.yx)) * signs;
		return folded;
	}

	float2 Encode(float3 direction)
	{
		const float2 projected = direction.xy / dot(abs(direction), 1.0f.xxx);
		const float2 encoded = direction.z < 0.0f ? Fold(projected) : projected;
		return encoded;
	}

	float3 Decode(float2 projected)
	{
		const float z = 1.0f - dot(abs(projected), 1.0f.xx);
		const float2 xy = z < 0.0f ? Fold(projected) : projected;
		const float3 direction = normalize(float3(xy, z));
		return direction;
	}

	// Only the tangent view needs this direction. Emissive alpha is FP32, exact for two 12-bit coordinates.
	float PackTangent(float3 tangent)
	{
		const float2 projected = Encode(tangent) * 0.5f + 0.5f;
		const uint2 coordinates = uint2(round(projected * 4095.0f));
		const float packed = float(coordinates.x | (coordinates.y << 12u));
		return packed;
	}

	float3 UnpackTangent(uint packed)
	{
		const float2 coordinates = float2(packed & 4095u, packed >> 12u);
		const float3 tangent = Decode(coordinates * (2.0f / 4095.0f) - 1.0f);
		return tangent;
	}
}
