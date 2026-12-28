// Exposes one immutable snapshot of the world's cameras, lights, meshes and sky.

#pragma once

#include "Assets/Public/AssetId.h"
#include "Assets/Public/Scene/Camera/CameraDesc.h"
#include "Assets/Public/Scene/Lighting/SceneLightDesc.h"
#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "Assets/Public/Scene/Sky/SceneSkyDesc.h"
#include "Assets/Public/Scene/Transform.h"
#include "GameFramework/Public/GameFrameworkAPI.h"
#include "GameFramework/Public/Rendering/MaterialHandle.h"
#include "GameFramework/Public/World/EntityId.h"

#include <DirectXMath.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>

struct WorldCameraReadData final
{
	EntityId Entity;
	CameraDesc Description;
	DirectX::XMFLOAT3 LocalScale{1.0f, 1.0f, 1.0f};
	float RollRadians = 0.0f;
	bool bVisible = true;

	SPARKLE_GAMEFRAMEWORK_API Transform GetLocalTransform() const noexcept;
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
	MaterialHandle Material;
	Assets::AssetId MeshAssetId = Assets::InvalidAssetId;
	SceneMeshKind Kind = SceneMeshKind::Static;
	bool bVisible = true;
};

class SPARKLE_GAMEFRAMEWORK_API WorldReadView final
{
public:
	WorldReadView() noexcept = default;

	bool IsValid() const noexcept
	{
		const bool bValid = m_generation != 0;
		return bValid;
	}

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	bool SharesSnapshotWith(const WorldReadView& other) const noexcept
	{
		const bool bSharesSnapshotWith = m_storage == other.m_storage && m_generation == other.m_generation;
		return bSharesSnapshotWith;
	}

	const WorldCameraReadData* GetActiveCamera() const noexcept;
	std::span<const WorldCameraReadData> GetCameras() const noexcept;
	std::span<const WorldLightReadData> GetLights() const noexcept;
	std::span<const WorldMeshReadData> GetMeshes() const noexcept;
	const std::optional<SceneSkyDesc>& GetSkyEnvironment() const noexcept;

private:
	struct Storage;
	friend class GameWorld;
	friend class GameWorldState;

	WorldReadView(std::shared_ptr<const Storage> storage, std::uint64_t generation) noexcept;

	std::shared_ptr<const Storage> m_storage;
	std::uint64_t m_generation = 0;
};
