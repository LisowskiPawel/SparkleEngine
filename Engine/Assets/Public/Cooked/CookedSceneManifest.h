#pragma once

#include "Core/Public/Math/MathUtils.h"
#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Cooked/CookedAssetCommon.h"
#include "Assets/Public/Cooked/CookedMeshAsset.h"
#include "Assets/Public/Cooked/CookedSceneCameraRecord.h"
#include "Assets/Public/Cooked/CookedSceneLightRecord.h"
#include "Assets/Public/Cooked/CookedSceneMetadataRecords.h"

#include <DirectXMath.h>

#include <limits>
#include <optional>
#include <type_traits>
#include <vector>

namespace Assets
{
	inline constexpr std::uint32_t kCookedSceneManifestMagic = 0x454E4353u; // SCNE
	inline constexpr std::uint32_t kInvalidCookedMaterialAssetIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kInvalidCookedSceneInstanceGroupIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kInvalidCookedSceneSkeletonRefIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kInvalidCookedSceneSourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();

	enum class CookedSceneInstanceGroupKind : std::uint32_t
	{
		None = 0,
		SharedMeshReference = 1,
		AuthoredInstanceGroup = 2,
	};

	struct CookedSceneMeshAssetRef
	{
		CookedAssetId meshAssetId = InvalidCookedAssetId;
		CookedMeshAssetKind meshAssetKind = CookedMeshAssetKind::Static;
		std::uint32_t reserved = 0;
	};

	using CookedSceneMaterialAssetRef = CookedAssetId;

	struct CookedSceneInstanceRecord
	{
		std::uint64_t sourceInstanceId = 0;
		std::uint32_t meshAssetIndex = 0;
		std::uint32_t materialAssetIndex = 0;
		std::uint32_t groupIndex = kInvalidCookedSceneInstanceGroupIndex;
		std::uint32_t skeletonRefIndex = kInvalidCookedSceneSkeletonRefIndex;
		std::uint32_t sourceNodeIndex = kInvalidCookedSceneSourceNodeIndex;
		DirectX::XMFLOAT4X4 worldTransform = MathUtils::IdentityFloat4x4();
		std::uint32_t padding = 0;
	};

	struct CookedSceneInstanceGroupRecord
	{
		std::uint32_t meshAssetIndex = 0;
		std::uint32_t materialAssetIndex = 0;
		std::uint32_t firstInstance = 0;
		std::uint32_t instanceCount = 0;
		CookedSceneInstanceGroupKind groupKind = CookedSceneInstanceGroupKind::None;
	};

	struct CookedSceneManifestHeader
	{
		CookedAssetHeader fileHeader{kCookedSceneManifestMagic};
		std::uint32_t meshAssetReferenceCount = 0;
		std::uint32_t materialAssetReferenceCount = 0;
		std::uint32_t instanceCount = 0;
		std::uint32_t instanceGroupCount = 0;
		std::uint32_t cameraCount = 0;
		std::uint32_t lightCount = 0;
		std::uint32_t skeletonRefCount = 0;
		std::uint32_t animationRefCount = 0;
		std::uint32_t materialVariantCount = 0;
		std::uint32_t materialVariantMappingCount = 0;
	};

	struct CookedSceneManifest final
	{
		std::vector<CookedSceneMeshAssetRef> meshAssetReferences;
		std::vector<CookedSceneMaterialAssetRef> materialAssetReferences;
		std::vector<CookedSceneInstanceRecord> instances;
		std::vector<CookedSceneInstanceGroupRecord> instanceGroups;
		std::vector<CookedSceneCameraRecord> cameras;
		std::vector<CookedSceneLightRecord> lights;
		std::vector<CookedSceneSkeletonRef> skeletonRefs;
		std::vector<CookedAnimationReference> animationReferences;
		std::vector<CookedSceneMaterialVariantRecord> materialVariants;
		std::vector<CookedSceneMaterialVariantMappingRecord> materialVariantMappings;
	};

	SPARKLE_ASSETS_API std::optional<std::uint64_t> MeasureCookedSceneManifest(const CookedSceneManifestHeader& header) noexcept;
	SPARKLE_ASSETS_API void ValidateCookedSceneManifest(const CookedSceneManifest& manifest);
}

static_assert(std::is_trivially_copyable_v<Assets::CookedSceneMeshAssetRef>, "CookedSceneMeshAssetRef must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedSceneMaterialAssetRef>, "CookedSceneMaterialAssetRef must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedSceneInstanceRecord>, "CookedSceneInstanceRecord must stay trivially copyable.");
static_assert(sizeof(Assets::CookedSceneInstanceRecord) == 96);
static_assert(std::is_trivially_copyable_v<Assets::CookedSceneInstanceGroupRecord>, "CookedSceneInstanceGroupRecord must stay trivially copyable.");
static_assert(std::is_trivially_copyable_v<Assets::CookedSceneManifestHeader>, "CookedSceneManifestHeader must stay trivially copyable.");
