#pragma once

#include <DirectXMath.h>

#include <assimp/types.h>

class AssimpNodeTransformConverter final
{
public:
	static DirectX::XMFLOAT4X4 ConvertAssimpTransformToEngine(const aiMatrix4x4& matrix) noexcept;
	static DirectX::XMFLOAT4X4 BuildNodeAttachedTranslation(const aiMatrix4x4& nodeWorldTransform, const aiVector3D& sourcePosition, float sourceMetersPerUnit);
	static DirectX::XMFLOAT4X4 BuildNodeAttachedOrientation(
	    const aiMatrix4x4& nodeWorldTransform,
	    const aiVector3D& sourcePosition,
	    const aiVector3D& sourceDirection,
	    const aiVector3D& sourceUp,
	    float sourceMetersPerUnit);
};
