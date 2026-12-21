#pragma once

#include "Core/Public/Math/MathUtils.h"
#include "Assets/Public/AssetsAPI.h"
#include "Assets/Public/Cooked/CookedAssetCommon.h"
#include "Assets/Public/Cooked/CookedMeshAsset.h"
#include "Assets/Public/Scene/Lighting/SceneLightKind.h"

#include <DirectXMath.h>

#include <filesystem>
#include <limits>
#include <optional>
#include <vector>

namespace Files
{
	class FileSetReadScope;
}

namespace Assets
{
	class CookedAssetAllocationBudget;

	inline constexpr std::uint32_t kCookedSceneManifestMagic = 0x454E4353u; // SCNE
	inline constexpr std::uint32_t kInvalidCookedMaterialAssetIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kInvalidCookedSceneInstanceGroupIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kInvalidCookedSceneSkeletonRefIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kInvalidCookedSceneSourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();

	struct CookedSceneMeshAssetRef
	{
		CookedAssetId meshAssetId = InvalidCookedAssetId;
		SceneMeshKind meshAssetKind = SceneMeshKind::Static;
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
		SceneMeshInstanceGroupKind groupKind = SceneMeshInstanceGroupKind::None;
	};

	inline constexpr std::uint32_t kCookedSceneCameraNameCapacity = 64;

	enum class CookedSceneCameraProjectionKind : std::uint32_t
	{
		Perspective = 0,
		Orthographic = 1,
		Unknown = 2,
	};

	struct CookedSceneCameraRecord
	{
		char name[kCookedSceneCameraNameCapacity] = {};
		DirectX::XMFLOAT4X4 worldTransform = MathUtils::IdentityFloat4x4();
		CookedSceneCameraProjectionKind projectionKind = CookedSceneCameraProjectionKind::Unknown;
		float fovYRadians = 0.0f;
		float nearZ = 0.1f;
		float farZ = 1000.0f;
		std::uint32_t sourceNodeIndex = 0;
	};

	inline constexpr std::uint32_t kCookedSceneLightNameCapacity = 64;
	inline constexpr std::uint32_t kInvalidCookedSceneLightSourceNodeIndex = (std::numeric_limits<std::uint32_t>::max)();
	inline constexpr std::uint32_t kCookedSceneLightVisible = 1u;

	struct CookedSceneLightRecord
	{
		char name[kCookedSceneLightNameCapacity] = {};
		SceneLightKind kind = SceneLightKind::Unknown;
		DirectX::XMFLOAT4X4 worldTransform = MathUtils::IdentityFloat4x4();
		DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 0.0f};
		DirectX::XMFLOAT3 color = {1.0f, 1.0f, 1.0f};
		float illuminance = 1.0f;
		float luminousIntensity = 1.0f;
		float luminance = 1.0f;
		float range = 0.0f;
		DirectX::XMFLOAT3 distanceAttenuationCoefficients = {0.0f, 0.0f, 1.0f};
		float radius = 0.05f;
		float innerAngleRadians = 0.0f;
		float outerAngleRadians = DirectX::XM_PIDIV4;
		float angularSizeRadians = 0.009308f;
		DirectX::XMFLOAT3 tangent = {1.0f, 0.0f, 0.0f};
		float width = 1.0f;
		float height = 1.0f;
		std::uint32_t sourceNodeIndex = kInvalidCookedSceneLightSourceNodeIndex;
		std::uint32_t flags = 0;
	};

	using CookedSceneSkeletonRef = CookedAssetId;

	struct CookedAnimationReference
	{
		CookedAssetId animationAssetId = InvalidCookedAssetId;
		std::uint64_t sourceInstanceId = 0;
	};

	inline constexpr std::size_t kCookedSceneMaterialVariantNameCapacity = 64;

	struct CookedSceneMaterialVariantRecord
	{
		char name[kCookedSceneMaterialVariantNameCapacity] = {};
	};

	struct CookedSceneMaterialVariantMappingRecord
	{
		std::uint32_t meshAssetIndex = 0;
		std::uint32_t variantIndex = 0;
		std::uint32_t materialAssetIndex = 0;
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
	SPARKLE_ASSETS_API CookedSceneManifest ReadCookedSceneManifest(const std::filesystem::path& path, const Files::FileSetReadScope& files, CookedAssetAllocationBudget& budget);
	SPARKLE_ASSETS_API void WriteCookedSceneManifest(const std::filesystem::path& path, const CookedSceneManifest& manifest);
	SPARKLE_ASSETS_API void ValidateCookedSceneManifest(const CookedSceneManifest& manifest);
}

static_assert(sizeof(Assets::CookedSceneInstanceRecord) == 96);
