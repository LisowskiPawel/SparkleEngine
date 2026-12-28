// Keeps the meshes the scene uses resident on the GPU, within budget and without stalling the frame.

#pragma once

#include "GameFramework/Public/Rendering/ImmutableRenderMeshHandle.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshHandle.h"
#include "Resources/AssetStreaming.h"

#include <cstdint>
#include <map>
#include <memory>
#include <unordered_map>
#include <utility>

class DynamicRhi;
class RhiCommandList;
class RhiCommandListExecutor;
class TaskLanes;

class GpuMeshCache final
{
public:
	GpuMeshCache(DynamicRhi& dynamicRhi, const RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks);

	GpuMeshCache(const GpuMeshCache&) = delete;
	GpuMeshCache& operator=(const GpuMeshCache&) = delete;
	GpuMeshCache(GpuMeshCache&&) = delete;
	GpuMeshCache& operator=(GpuMeshCache&&) = delete;

	// Returns no handle while the request backlog is full; the caller asks again later.
	GpuMeshHandle Request(const ImmutableRenderMeshHandle& mesh);
	void UploadReadyMeshes(RhiCommandList& commandList);

	void RecordUploadSubmission(RhiSubmissionToken token) noexcept { m_streaming.RecordUploadSubmission(token); }

	void PollResidency() noexcept { m_streaming.SettleUploads(); }

	void RetireSceneMeshes() noexcept;

	const GpuMesh* Resolve(GpuMeshHandle handle) const noexcept;

private:
	class MeshRequest;

	// The asset's generation keeps a reloaded mesh from resolving to the buffers of its predecessor.
	using MeshKey = std::pair<std::uint64_t, std::uint32_t>;
	using MeshesByHandle = std::unordered_map<std::uint64_t, std::unique_ptr<GpuMesh>>;

	void AdmitUploadedMeshes();

	DynamicRhi& m_dynamicRhi;

	// One zeroed element that every static mesh binds, because shaders read influences only for skinned instances.
	GpuMeshBuffer m_staticSkinInfluences;
	std::uint64_t m_nextHandle = 1;
	std::map<MeshKey, GpuMeshHandle> m_requestedMeshes;
	MeshesByHandle m_residentMeshes;

	// On the GPU, but not drawn until they are admitted to the resident meshes.
	MeshesByHandle m_uploadedMeshes;
	std::uint64_t m_residentBytes = 0;

	// Destroyed first: its requests refer to the members above.
	AssetStreaming m_streaming;
};
