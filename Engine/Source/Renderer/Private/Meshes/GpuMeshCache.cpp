// Keeps the meshes the scene uses resident on the GPU, within budget and without stalling the frame.

#include "PCH.h"
#include "Meshes/GpuMeshCache.h"

#include "Meshes/GpuMeshPreparation.h"
#include "RHI/Public/Device/DynamicRhi.h"

#include <array>
#include <format>
#include <span>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuMeshCacheLogger, "Renderer.GpuMeshCache");

// One scene mesh on its way from the loaded asset to the GPU.
class GpuMeshCache::MeshRequest final : public StreamedAsset
{
public:
	MeshRequest(GpuMeshCache& cache, GpuMeshHandle handle, ImmutableRenderMeshHandle source) :
		StreamedAsset(CalculateSkinInfluenceBytes(*source.GetResource())),
		m_cache(cache),
		m_handle(handle),
		m_source(std::move(source))
	{
	}

private:
	void Prepare() override { m_prepared = PrepareGpuMesh(*m_source.GetResource()); }

	std::uint64_t GetUploadBytes() const noexcept override
	{
		const MeshData& geometry = m_source.GetResource()->Geometry;
		const auto uploadBytes = GetReservedBytes() + geometry.GetVertexBufferSize() + geometry.GetIndexBufferSize();
		return uploadBytes;
	}

	void Upload(RhiCommandList& commandList) override
	{
		const RhiGpuDescriptorHandle staticSkinInfluences = m_cache.m_staticSkinInfluences.GetShaderResourceView();
		m_uploaded = std::make_unique<GpuMesh>(m_cache.m_dynamicRhi, commandList, m_source, m_prepared, staticSkinInfluences);
		m_prepared = {};
	}

	void Activate() override
	{
		m_cache.m_residentBytes += GetUploadBytes();
		const bool bEmplace = static_cast<bool>(m_cache.m_uploadedMeshes.emplace(m_handle.Value, std::move(m_uploaded)).second);
		if (!bEmplace)
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "A GPU mesh handle was activated twice.");
		}
	}

	std::string Describe() const override
	{
		const auto assetId = m_source.GetAssetId();
		auto text = std::format("Mesh asset {}", assetId);
		return text;
	}

	GpuMeshCache& m_cache;
	GpuMeshHandle m_handle;
	ImmutableRenderMeshHandle m_source;
	GpuMeshPreparedData m_prepared;
	std::unique_ptr<GpuMesh> m_uploaded;
};

GpuMeshCache::GpuMeshCache(DynamicRhi& dynamicRhi, const RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks) :
	m_dynamicRhi(dynamicRhi),
	m_streaming(tasks, commandListExecutor)
{
}

GpuMeshHandle GpuMeshCache::Request(const ImmutableRenderMeshHandle& mesh)
{
	const bool bMeshValid = mesh.IsValid();
	if (!bMeshValid)
	{
		Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh cache received an invalid mesh handle.");
	}

	const MeshKey key{mesh.GetAssetId(), mesh.GetGeneration()};
	const auto requested = m_requestedMeshes.find(key);
	const bool bFoundRequested = requested != m_requestedMeshes.end();
	if (bFoundRequested)
	{
		return requested->second;
	}

	const bool bHasRequestCapacity = m_streaming.HasRequestCapacity();
	if (!bHasRequestCapacity)
	{
		return {};
	}

	const GpuMeshHandle handle{m_nextHandle++};
	auto request = std::make_unique<MeshRequest>(*this, handle, mesh);
	m_streaming.Admit(std::move(request));
	m_requestedMeshes.emplace(key, handle);
	return handle;
}

void GpuMeshCache::UploadReadyMeshes(RhiCommandList& commandList)
{
	const bool bGetResource = static_cast<bool>(m_staticSkinInfluences.GetResource());
	if (!bGetResource)
	{
		const std::array<VertexSkinInfluenceData, 1> noInfluence{};
		m_staticSkinInfluences.Upload(m_dynamicRhi, commandList, std::as_bytes(std::span(noInfluence)), RhiBufferKind::Structured, sizeof(VertexSkinInfluenceData), L"GpuMesh_StaticSkinInfluences");
	}

	AdmitUploadedMeshes();
	m_streaming.AdvancePreparations();
	m_streaming.UploadPrepared(commandList);
}

// Every admission makes the frame rebuild the hit geometry of the whole scene. While a level loads, each admission therefore
// at least doubles the resident meshes, so the work grows with the size of the scene and not with its square.
void GpuMeshCache::AdmitUploadedMeshes()
{
	const bool bSkipStreaming = m_streaming.IsIdle() || m_uploadedMeshes.size() >= m_residentMeshes.size();
	if (bSkipStreaming)
	{
		m_residentMeshes.merge(m_uploadedMeshes);
	}
}

const GpuMesh* GpuMeshCache::Resolve(GpuMeshHandle handle) const noexcept
{
	const auto mesh = m_residentMeshes.find(handle.Value);
	const auto gpuMesh = mesh != m_residentMeshes.end() ? mesh->second.get() : nullptr;
	return gpuMesh;
}

void GpuMeshCache::RetireSceneMeshes() noexcept
{
	m_streaming.CancelAll();
	m_streaming.Retire(m_residentBytes);
	m_residentBytes = 0;
	m_requestedMeshes.clear();
	m_residentMeshes.clear();
	m_uploadedMeshes.clear();
}
