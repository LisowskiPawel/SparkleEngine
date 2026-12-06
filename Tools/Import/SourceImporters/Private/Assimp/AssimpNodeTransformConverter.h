#pragma once

#include <DirectXMath.h>

#include <assimp/matrix4x4.h>
#include <assimp/scene.h>

#include <cstdint>

class AssimpNodeTransformConverter final
{
public:
	static std::uint32_t FindNodeIndex(const aiScene& scene, const aiNode& target) noexcept;
	static DirectX::XMFLOAT4X4 ConvertAssimpTransformToEngine(const aiMatrix4x4& matrix) noexcept;
	static DirectX::XMFLOAT4X4 BuildNodeAttachedTranslation(const aiNode& node, const aiVector3D& sourcePosition, float sourceMetersPerUnit);
	static DirectX::XMFLOAT4X4 BuildNodeAttachedOrientation(
	    const aiNode& node,
	    const aiVector3D& sourcePosition,
	    const aiVector3D& sourceDirection,
	    const aiVector3D& sourceUp,
	    float sourceMetersPerUnit);

private:
	static bool FindNodeIndex(const aiNode& node, const aiNode& target, std::uint32_t& nextIndex, std::uint32_t& outIndex) noexcept;
};
