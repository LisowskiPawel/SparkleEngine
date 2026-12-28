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

	float2 Encode(float3 worldDirection)
	{
		const float2 projected = worldDirection.xy / dot(abs(worldDirection), 1.0f.xxx);
		const float2 encoded = worldDirection.z < 0.0f ? Fold(projected) : projected;
		return encoded;
	}

	float3 Decode(float2 projected)
	{
		const float z = 1.0f - dot(abs(projected), 1.0f.xx);
		const float2 xy = z < 0.0f ? Fold(projected) : projected;
		const float3 worldDirection = normalize(float3(xy, z));
		return worldDirection;
	}

	// One attachment stores both directions for current and previous surfaces.
	float4 PackWorldNormals(float3 worldVertexNormal, float3 worldTriangleNormal)
	{
		const float2 encodedWorldVertexNormal = Encode(worldVertexNormal);
		const float2 encodedWorldTriangleNormal = Encode(worldTriangleNormal);
		return float4(encodedWorldVertexNormal, encodedWorldTriangleNormal);
	}

	float3 UnpackWorldVertexNormal(float4 packed)
	{
		return Decode(packed.xy);
	}

	float3 UnpackWorldTriangleNormal(float4 packed)
	{
		return Decode(packed.zw);
	}

	// Only the tangent view needs this direction. Emissive alpha is FP32, exact for two 12-bit coordinates.
	float PackWorldTangent(float3 worldTangent)
	{
		const float2 projected = Encode(worldTangent) * 0.5f + 0.5f;
		const uint2 coordinates = uint2(round(projected * 4095.0f));
		const float packed = float(coordinates.x | (coordinates.y << 12u));
		return packed;
	}

	float3 UnpackWorldTangent(uint packed)
	{
		const float2 coordinates = float2(packed & 4095u, packed >> 12u);
		const float3 worldTangent = Decode(coordinates * (2.0f / 4095.0f) - 1.0f);
		return worldTangent;
	}
}
