// Reads view depth in metres out of the reversed device depth of the depth buffer, where the sky is the far plane.

#pragma once

// The near plane is one and the far plane, where the cleared sky pixels sit, is zero.
namespace SceneDepthEncoding
{
	bool IsSkyDeviceZ(float deviceZ)
	{
		return !(deviceZ > 0.0f);
	}

	// Solves the projection's own division, deviceZ = (depth m22 + m32) / (depth m23 + m33), for the depth.
	float LinearizeDeviceZ(float deviceZ, float4x4 projection)
	{
		return (projection[3][2] - deviceZ * projection[3][3]) / (deviceZ * projection[2][3] - projection[2][2]);
	}

	// Rounding can leave the sky a little short of the far plane.
	bool IsSkyDepth(float sceneDepth, float farZ)
	{
		return sceneDepth >= farZ - max(1.0e-3f, farZ * 1.0e-6f);
	}
}
