// Reads and writes the cooked files of scenes and their meshes, materials, skeletons and animations.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Scene/Animation/SkeletonJoint.h"
#include "Assets/Public/Scene/Meshes/MeshData.h"
#include "Assets/Public/Scene/Meshes/MeshSkinningData.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

struct MaterialDesc;
struct Mesh;
struct SceneDesc;

namespace Assets
{
	class AssetLoadBudget;

	// The Ozz archive bytes stay in the cooked file: the animation runtime owns their format.
	struct SkeletonAsset
	{
		std::vector<SkeletonJoint> joints;
		std::span<const std::uint8_t> ozzArchive;
	};

	// The authored duration can be zero.
	struct AnimationAsset
	{
		float durationSeconds = 0.0f;
		AssetId targetSkeletonAssetId = InvalidAssetId;
		std::span<const std::uint8_t> ozzArchive;
	};

	SPARKLE_ASSETS_API SceneDesc ReadScene(std::span<const std::uint8_t> bytes, AssetLoadBudget& budget);
	SPARKLE_ASSETS_API void WriteScene(const std::filesystem::path& path, const SceneDesc& scene);

	SPARKLE_ASSETS_API Mesh ReadMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind, AssetLoadBudget& budget);
	// A mesh with skin influences is written as skeletal and needs one influence per vertex.
	SPARKLE_ASSETS_API void WriteMesh(
		const std::filesystem::path& path,
		std::span<const VertexData> vertices,
		std::span<const std::uint32_t> indices,
		std::span<const VertexSkinInfluence> skinInfluences);
	// True when the bytes hold a whole mesh of the expected kind.
	SPARKLE_ASSETS_API bool IsCompleteMesh(std::span<const std::uint8_t> bytes, SceneMeshKind expectedKind) noexcept;

	SPARKLE_ASSETS_API MaterialDesc ReadMaterial(std::span<const std::uint8_t> bytes, AssetLoadBudget& budget);
	SPARKLE_ASSETS_API void WriteMaterial(const std::filesystem::path& path, const MaterialDesc& material);

	SPARKLE_ASSETS_API SkeletonAsset ReadSkeleton(std::span<const std::uint8_t> bytes, AssetLoadBudget& budget);
	SPARKLE_ASSETS_API void WriteSkeleton(const std::filesystem::path& path, const SkeletonAsset& skeleton);

	SPARKLE_ASSETS_API AnimationAsset ReadAnimation(std::span<const std::uint8_t> bytes);
	SPARKLE_ASSETS_API void WriteAnimation(const std::filesystem::path& path, const AnimationAsset& animation);
}
