#pragma once

#include <DirectXMath.h>

#include <assimp/matrix4x4.h>
#include <assimp/scene.h>

class AssimpNodeTransformConverter final
{
public:
	static DirectX::XMFLOAT4X4 ConvertAssimpTransformToEngine(const aiMatrix4x4& matrix) noexcept;
	static DirectX::XMFLOAT4X4 BuildNodeAttachedTranslation(const aiNode& node, const aiVector3D& sourcePosition, float sourceMetersPerUnit);
	static DirectX::XMFLOAT4X4 BuildNodeAttachedOrientation(
	    const aiNode& node,
	    const aiVector3D& sourcePosition,
	    const aiVector3D& sourceDirection,
	    const aiVector3D& sourceUp,
	    float sourceMetersPerUnit);
};
