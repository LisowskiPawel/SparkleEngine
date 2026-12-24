#pragma once

#include "Assets/Public/Cooked/CookedAssetCommon.h"
#include "GameFramework/Public/GameFrameworkAPI.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"
#include "GameFramework/Public/Scene/Materials/MaterialVariant.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"
#include "Assets/Public/Scene/Transform.h"
#include "GameFramework/Public/World/EntityId.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"

#include <cstdint>
#include <DirectXMath.h>
#include <memory>
#include <optional>
#include <span>
#include <string>

namespace ECS
{
	class GameWorldState;
}

struct WorldCameraReadData final
{
	EntityId Entity;
	std::string Name;
	CameraDesc Description;
	DirectX::XMFLOAT3 LocalScale{1.0f, 1.0f, 1.0f};
	float RollRadians = 0.0f;
	bool bVisible = true;

	SPARKLE_ENGINE_API Transform GetLocalTransform() const noexcept;
};

struct WorldLightReadData final
{
	EntityId Entity;
	SceneLightDesc Description;
};

struct WorldMeshReadData final
{
	EntityId Entity;
	Transform LocalTransform;
	MaterialHandle Material = MaterialHandle::Invalid();
	Assets::CookedAssetId MeshAssetId = Assets::InvalidCookedAssetId;
	SceneMeshKind Kind = SceneMeshKind::Static;
	bool bVisible = true;
};

struct WorldMaterialVariantView final
{
	std::span<const std::string> Names;
	MaterialVariantIndex Active = kInvalidMaterialVariantIndex;
};

class SPARKLE_ENGINE_API WorldReadView final
{
public:
	WorldReadView() noexcept = default;

	bool IsValid() const noexcept { return m_storage != nullptr; }

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	bool SharesSnapshotWith(const WorldReadView& other) const noexcept { return m_storage == other.m_storage && m_generation == other.m_generation; }

	const WorldCameraReadData* GetActiveCamera() const noexcept;
	std::span<const WorldCameraReadData> GetCameras() const noexcept;
	std::span<const WorldLightReadData> GetLights() const noexcept;
	std::span<const WorldMeshReadData> GetMeshes() const noexcept;
	const std::optional<SceneSkyDesc>& GetSkyEnvironment() const noexcept;
	WorldMaterialVariantView GetMaterialVariants() const noexcept;

private:
	struct Storage;
	friend class ECS::GameWorldState;

	WorldReadView(std::shared_ptr<const Storage> storage, std::uint64_t generation) noexcept;

	std::shared_ptr<const Storage> m_storage;
	std::uint64_t m_generation = 0;
};
