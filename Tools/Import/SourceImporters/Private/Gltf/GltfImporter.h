// Imports a glTF source scene; each stage reads one part of the parsed document into the imported scene.

#pragma once

#include "SourceImporters/Public/SourceSceneImporter.h"

struct cgltf_accessor;
struct cgltf_data;
struct cgltf_node;
struct cgltf_primitive;
struct cgltf_skin;

ImportedScene ImportGltfScene(const std::filesystem::path& filePath, const std::optional<RequiredSourceAnimation>& requiredAnimation);

// Whether the node belongs to the scene that the file displays; one without a default scene displays its first.
bool IsInDisplayedScene(const cgltf_data& data, const cgltf_node& node) noexcept;

void ImportGltfSceneAttachments(const cgltf_data& data, ImportedScene& scene);
void ImportGltfMaterials(const cgltf_data& data, const std::filesystem::path& sourceDirectory, ImportedScene& importedScene);
void ImportGltfGeometry(const cgltf_data& data, ImportedScene& importedScene);
ImportedAnimationClip ImportGltfRequiredAnimation(const cgltf_data& data, const RequiredSourceAnimation& required, const ImportedScene& importedScene);

// The primitive's source indices are left for the caller, which knows where the primitive sits in its file.
ImportedMeshPrimitive ExtractGltfMeshGeometry(const cgltf_primitive& primitive, const ImportedMaterial* material);

// cgltf_validate admits element counts and buffer ranges before these reads.
namespace GltfAccessorReader
{
	float ReadFloat(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMFLOAT2 ReadFloat2(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMFLOAT3 ReadFloat3(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMFLOAT4 ReadFloat4(const cgltf_accessor& accessor, std::size_t index);
	DirectX::XMMATRIX ReadFloat4x4(const cgltf_accessor& accessor, std::size_t index);
}

// Converts from glTF's right-handed coordinates to the engine's.
namespace GltfCoordinateConverter
{
	DirectX::XMMATRIX ComputeNodeLocalTransform(const cgltf_node& node) noexcept;
	DirectX::XMMATRIX ComputeNodeWorldTransform(const cgltf_node& node) noexcept;
	DirectX::XMMATRIX ConvertMatrix(DirectX::FXMMATRIX sourceRowMatrix) noexcept;
	DirectX::XMFLOAT3 ConvertSpatialVector(const DirectX::XMFLOAT3& value) noexcept;
	DirectX::XMFLOAT4 ConvertTangentFrame(const DirectX::XMFLOAT4& value) noexcept;
	DirectX::XMFLOAT4 ConvertRotationComponents(const DirectX::XMFLOAT4& value) noexcept;
}

namespace GltfSkinImporter
{
	// Returns the index of the skeleton in the imported scene; a skin already imported is not imported again.
	std::uint32_t ImportSkeleton(const cgltf_data& data, const cgltf_skin& skin, ImportedScene& importedScene);
	VertexSkinInfluence ReadSkinInfluence(const cgltf_accessor* const (&joints)[2], const cgltf_accessor* const (&weights)[2], std::size_t vertexIndex);
}

namespace GltfTangentGeneration
{
	// Orthonormalizes an engine-space tangent; empty when the authored frame is unusable.
	std::optional<DirectX::XMFLOAT4> BuildAuthoredTangent(const DirectX::XMFLOAT4& tangent, const DirectX::XMFLOAT3& unitNormal) noexcept;
	// Mesh extraction supplies checked triangle indices, unit normals and complete vertex and skin streams.
	void Generate(ImportedMeshPrimitive& primitive);
}
