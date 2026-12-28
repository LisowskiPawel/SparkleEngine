// The render thread's scene: the level as the game thread last submitted it, and the GPU scenes drawn and traced from it.

#pragma once

#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"
#include "Meshes/GpuMeshHandle.h"
#include "Scene/GpuScene/GpuScene.h"
#include "Scene/RayTracing/RayTracingScene.h"

#include <DirectXMath.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

class DynamicRhi;
class GpuMaterialTable;
class GpuMeshCache;
class TextureCache;
struct MeshInstance;

struct RenderPrimitive final
{
	RenderObjectId Object;
	RenderObjectStaticData Static;
	RenderObjectDynamicData Dynamic;
	GpuMeshHandle GpuMesh;

	// Where the last frame drew this primitive; empty when that frame did not draw it.
	std::optional<DirectX::XMFLOAT4X4> RenderedObjectToWorldMatrix;
};

class RenderScene final
{
public:
	RenderScene(GpuMeshCache& gpuMeshCache, TextureCache& textureCache, DynamicRhi& dynamicRhi);

	RenderScene(const RenderScene&) = delete;
	RenderScene& operator=(const RenderScene&) = delete;

	// Refuses an update that does not fit the scene it would change.
	bool Apply(RenderSceneUpdate&& update);
	void RequestPendingGpuMeshes() noexcept;
	const std::shared_ptr<const GpuMaterialTable>& UpdateMaterialTable();
	void RecordRenderedTransforms(std::span<const MeshInstance> instances, float skyRotation);

	std::span<const DirectX::XMFLOAT4X4> FindPreviousJointMatrices(const RenderJointMatrixRange& range) const noexcept;

	GpuScene& GetGpuScene() noexcept { return m_gpuScene; }

	RayTracingScene& GetRayTracingScene() noexcept { return m_rayTracingScene; }

	const RayTracingScene& GetRayTracingScene() const noexcept { return m_rayTracingScene; }

	std::span<const RenderPrimitive> GetPrimitives() const noexcept { return m_primitives; }

	const RenderMaterialTable& GetMaterials() const noexcept { return m_materials; }

	const std::optional<SceneSkyDesc>& GetDrawnSky() const noexcept { return m_drawnSky; }

	bool IsFirstSkyLoading() const noexcept
	{
		const bool bFirstSkyLoading = m_sky && !m_drawnSky;
		return bFirstSkyLoading;
	}

	const std::optional<float>& GetRenderedSkyRotation() const noexcept { return m_renderedSkyRotation; }

	std::span<const RenderLightData> GetLights() const noexcept { return m_lights; }

	std::span<const RenderJointMatrixRange> GetJointMatrixRanges() const noexcept { return m_jointMatrixRanges; }

	std::span<const DirectX::XMFLOAT4X4> GetJointMatrices() const noexcept { return m_jointMatrices; }

private:
	bool ValidateDelta(const RenderSceneDelta& delta) const;
	bool ValidateDynamic(const RenderSceneDynamicData& dynamic, const RenderSceneDelta& delta) const;
	bool AdmitOrderedObject(RenderObjectId object, const RenderSceneDelta& delta, std::uint32_t& nextObjectIndex) const noexcept;
	const RenderPrimitive* Find(RenderObjectId object) const noexcept;

	void ApplyStructure(RenderSceneDelta& delta);
	void ApplyDynamic(RenderSceneDynamicData&& dynamic) noexcept;
	void ResetScene();

	void CreatePrimitives(std::span<RenderObjectCreate> creates);

	void ApplyMaterialsAndSky(RenderSceneDelta& delta);
	void DrawSkyOnceResident();
	void SynchronizeTextures();

	GpuMeshCache& m_gpuMeshCache;
	TextureCache& m_textureCache;
	DynamicRhi& m_dynamicRhi;
	std::vector<RenderPrimitive> m_primitives;
	RenderMaterialTable m_materials;
	std::optional<SceneSkyDesc> m_sky;

	// The last sky whose textures were all resident. Frames draw it until those of the submitted sky have loaded.
	std::optional<SceneSkyDesc> m_drawnSky;
	// The rotation the last frame drew the sky with; empty until a frame has drawn the level.
	std::optional<float> m_renderedSkyRotation;
	std::vector<RenderLightData> m_lights;
	std::vector<RenderJointMatrixRange> m_jointMatrixRanges;
	std::vector<DirectX::XMFLOAT4X4> m_jointMatrices;

	// The joint matrices of the last frame that was rendered, which need not be the last one submitted.
	std::vector<DirectX::XMFLOAT4X4> m_previousJointMatrices;
	bool m_bJointMatricesRendered = false;

	// Shared with the frames in flight; dropped when the materials or the textures they bind change.
	std::shared_ptr<const GpuMaterialTable> m_materialTable;
	GpuScene m_gpuScene;
	RayTracingScene m_rayTracingScene;
};
