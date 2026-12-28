// Loads and stores scene assets and the meshes, materials, skeletons and animations they reference.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Scene/Animation/SkeletonJoint.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

struct MaterialDesc;
struct SceneDesc;

namespace Assets
{
	// The Ozz archive bytes stay in the cooked file: the animation runtime owns their format.
	struct SkeletonAsset
	{
		std::vector<SkeletonJoint> Joints;
		std::span<const std::uint8_t> OzzArchive;
	};

	// The authored duration can be zero.
	struct AnimationAsset
	{
		float DurationSeconds = 0.0f;
		AssetId TargetSkeletonAssetId = InvalidAssetId;
		std::span<const std::uint8_t> OzzArchive;
	};

	SPARKLE_ASSETS_API SceneDesc ReadScene(std::span<const std::uint8_t> bytes);
	SPARKLE_ASSETS_API void WriteScene(const std::filesystem::path& path, const SceneDesc& scene);

	SPARKLE_ASSETS_API Mesh ReadMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind);

	// A mesh with skin influences is written as skeletal and needs one influence per vertex.
	SPARKLE_ASSETS_API void WriteMesh(
		const std::filesystem::path& path,
		std::span<const VertexData> vertices,
		std::span<const std::uint32_t> indices,
		std::span<const VertexSkinInfluence> skinInfluences);

	// True when the bytes hold a whole mesh of the expected kind.
	SPARKLE_ASSETS_API bool IsCompleteMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind) noexcept;

	SPARKLE_ASSETS_API MaterialDesc ReadMaterial(std::span<const std::uint8_t> bytes);
	SPARKLE_ASSETS_API void WriteMaterial(const std::filesystem::path& path, const MaterialDesc& material);

	SPARKLE_ASSETS_API SkeletonAsset ReadSkeleton(std::span<const std::uint8_t> bytes);
	SPARKLE_ASSETS_API void WriteSkeleton(const std::filesystem::path& path, const SkeletonAsset& skeleton);

	SPARKLE_ASSETS_API AnimationAsset ReadAnimation(std::span<const std::uint8_t> bytes);
	SPARKLE_ASSETS_API void WriteAnimation(const std::filesystem::path& path, const AnimationAsset& animation);
}
