#include "PCH.h"
#include "RHI/Public/RayTracing/RhiRayTracingService.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include "RayTracing/Acceleration/RayTracingBlasCache.h"
#include "RayTracing/Acceleration/RayTracingBlasGeometryBuilder.h"

#include "Meshes/GpuMeshCache.h"
#include "RHI/Public/Commands/RenderCommandList.h"
#include "Meshes/GpuMesh.h"
#include "Diagnostics/PassExecutionDiagnostics.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingBlasCacheLogger, "Renderer.RayTracing");

bool RayTracingBlasCache::BlasHandle::IsValid() const noexcept
{
	return resource && gpuAddress != 0;
}

RayTracingBlasCache::RayTracingBlasCache(RenderHardwareInterface& renderHardwareInterface, const GpuMeshCache& meshes) noexcept :
	m_renderHardwareInterface(renderHardwareInterface),
	m_meshes(meshes)
{
}

RayTracingBlasCache::~RayTracingBlasCache() noexcept
{
	Clear();
}

void RayTracingBlasCache::BeginFrame() noexcept
{
	for (auto& [key, entry] : m_entries)
	{
		entry.bTouchedThisFrame = false;
	}
}

RayTracingBlasCache::BlasHandle RayTracingBlasCache::EnsureBlas(
	RenderCommandList& commandList,
	const PreparedRenderScene& preparedScene,
	const MeshDraw& draw,
	std::uint32_t gpuSceneSlot,
	PassExecutionDiagnostics* diagnostics) noexcept
{
	const GpuMesh* mesh = m_meshes.Resolve(draw.Geometry.Mesh);
	if (!mesh || !mesh->IsValid())
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache could not resolve a valid GPU mesh.");
	}

	const bool bSkinned = IsSkinnedRayTracingDraw(draw);
	const EntryKey key{.Mesh = draw.Geometry.Mesh, .SkinnedSlot = bSkinned ? std::optional{gpuSceneSlot} : std::nullopt};
	Entry& entry = m_entries[key];
	entry.bTouchedThisFrame = true;
	if (bSkinned)
	{
		const auto geometry = BuildSkinnedGeometry(preparedScene, draw, *mesh, entry);
		return BuildBlas(commandList, geometry, entry, diagnostics);
	}

	const auto geometry = mesh->GetRayTracingGeometry();
	if (entry.accelerationStructureBuffer && AreRayTracingBlasGeometriesEqual(entry.geometry, geometry))
	{
		return BuildHandle(entry);
	}
	return BuildBlas(commandList, geometry, entry, diagnostics);
}

RayTracingBlasCache::BlasHandle RayTracingBlasCache::BuildBlas(RenderCommandList& commandList, const RhiRayTracingGeometryDesc& geometry, Entry& entry, PassExecutionDiagnostics* diagnostics) noexcept
{
	const RhiRayTracingAccelerationStructurePrebuildInfo prebuildInfo = m_renderHardwareInterface.GetRayTracingService().GetBottomLevelAccelerationStructurePrebuildInfo(geometry);
	if (prebuildInfo.ResultDataMaxSizeInBytes == 0 || prebuildInfo.ScratchDataSizeInBytes == 0)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS prebuild sizing produced an unusable resource layout.");
	}

	EnsureEntryResources(prebuildInfo, entry);

	entry.geometry = geometry;
	auto& resources = m_renderHardwareInterface.GetResourceService();
	commandList.TrackResource(resources.GetResourceHandle(entry.scratchBuffer));
	commandList.TrackResource(resources.GetResourceHandle(entry.accelerationStructureBuffer));

	{
		auto blasGpuScope = diagnostics != nullptr ? diagnostics->BeginGpuScope("BLAS Build") : ScopedGpuScope{};

		commandList.BuildBottomLevelAccelerationStructure(
			geometry,
			resources.GetResourceGpuVirtualAddress(entry.scratchBuffer),
			resources.GetResourceGpuVirtualAddress(entry.accelerationStructureBuffer));
	}
	BlasHandle handle = BuildHandle(entry);
	handle.bBuiltThisFrame = true;
	return handle;
}

void RayTracingBlasCache::EndFrame() noexcept
{
	for (auto it = m_entries.begin(); it != m_entries.end();)
	{
		if (it->second.bTouchedThisFrame)
		{
			++it;
			continue;
		}

		ReleaseEntryResources(it->second);
		it = m_entries.erase(it);
	}
}

void RayTracingBlasCache::Clear() noexcept
{
	for (auto& [key, entry] : m_entries)
	{
		ReleaseEntryResources(entry);
	}
	m_entries.clear();
}

void RayTracingBlasCache::ReleaseEntryResources(Entry& entry) noexcept
{
	auto& resources = m_renderHardwareInterface.GetResourceService();
	resources.ReleaseOwnedResource(entry.scratchBuffer);
	resources.ReleaseOwnedResource(entry.dynamicVertexBuffer);
	resources.ReleaseOwnedResource(entry.accelerationStructureBuffer);
}

RhiRayTracingGeometryDesc RayTracingBlasCache::BuildSkinnedGeometry(
	const PreparedRenderScene& preparedScene, const MeshDraw& draw, const GpuMesh& mesh, Entry& entry) noexcept
{
	if (draw.Skinning.JointMatrixOffset == kInvalidMeshInstanceJointMatrixOffset)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS input has no joint-matrix range.");
	}

	ComputeRayTracingSkinnedPositions(preparedScene, draw, mesh, m_skinnedPositionScratch);
	ReplaceDynamicVertexBuffer(m_skinnedPositionScratch, entry);
	return BuildSkinnedGeometryDesc(mesh, entry, static_cast<std::uint32_t>(m_skinnedPositionScratch.size()));
}

void RayTracingBlasCache::ReplaceDynamicVertexBuffer(std::span<const DirectX::XMFLOAT3> positions, Entry& entry) noexcept
{
	if (entry.dynamicVertexBuffer)
	{
		m_renderHardwareInterface.GetResourceService().ReleaseOwnedResource(entry.dynamicVertexBuffer);
		entry.dynamicVertexBuffer = {};
	}

	RhiResourceService& resources = m_renderHardwareInterface.GetResourceService();
	const RhiBufferResourceDesc desc{.SizeInBytes = positions.size_bytes(), .StrideInBytes = sizeof(DirectX::XMFLOAT3), .Kind = RhiBufferKind::Vertex, .bAllowRayTracingBuildInput = true};

	entry.dynamicVertexBuffer = resources.CreateHostUploadBuffer(desc, positions.data(), RhiMemoryCategory::Mesh, L"RayTracingSkinnedBlasVertices");
	if (!entry.dynamicVertexBuffer)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS dynamic vertex-buffer allocation failed.");
	}
}

RhiRayTracingGeometryDesc RayTracingBlasCache::BuildSkinnedGeometryDesc(const GpuMesh& gpuMesh, const Entry& entry, std::uint32_t vertexCount) const noexcept
{
	const RhiIndexBufferView indexBufferView = gpuMesh.GetIndexBufferView();
	RhiResourceService& resources = m_renderHardwareInterface.GetResourceService();

	return RhiRayTracingGeometryDesc{
		.VertexBuffer = RhiRayTracingBufferBinding{.Resource = resources.GetResourceHandle(entry.dynamicVertexBuffer)},
		.VertexStrideInBytes = sizeof(DirectX::XMFLOAT3),
		.VertexCount = vertexCount,
		.IndexBuffer = RhiRayTracingBufferBinding{.Resource = resources.GetResourceHandle(gpuMesh.GetIndexBufferResource())},
		.IndexCount = gpuMesh.GetIndexCount(),
		.IndexFormat = indexBufferView.Format,
		.bOpaque = true
	};
}

void RayTracingBlasCache::EnsureEntryResources(const RhiRayTracingAccelerationStructurePrebuildInfo& prebuildInfo, Entry& entry) noexcept
{
	if (entry.scratchBuffer && entry.scratchBufferSizeInBytes < prebuildInfo.ScratchDataSizeInBytes)
	{
		m_renderHardwareInterface.GetResourceService().ReleaseOwnedResource(entry.scratchBuffer);
		entry.scratchBuffer = {};
		entry.scratchBufferSizeInBytes = 0;
	}
	if (entry.accelerationStructureBuffer && entry.accelerationStructureSizeInBytes < prebuildInfo.ResultDataMaxSizeInBytes)
	{
		m_renderHardwareInterface.GetResourceService().ReleaseOwnedResource(entry.accelerationStructureBuffer);
		entry.accelerationStructureBuffer = {};
		entry.accelerationStructureSizeInBytes = 0;
	}

	if (!entry.scratchBuffer)
	{
		const std::uint64_t alignedScratchSize = AlignRayTracingBlasBufferSize(prebuildInfo.ScratchDataSizeInBytes, m_renderHardwareInterface.GetCapabilities().RayTracing.ScratchBufferByteAlignment);

		entry.scratchBuffer = m_renderHardwareInterface.GetRayTracingService().CreateRayTracingScratchBuffer(alignedScratchSize, L"RayTracingBlasScratch");
		entry.scratchBufferSizeInBytes = alignedScratchSize;
	}
	if (!entry.accelerationStructureBuffer)
	{
		const std::uint64_t alignedAccelerationStructureSize = AlignRayTracingBlasBufferSize(
			prebuildInfo.ResultDataMaxSizeInBytes,
			m_renderHardwareInterface.GetCapabilities().RayTracing.AccelerationStructureByteAlignment);

		entry.accelerationStructureBuffer = m_renderHardwareInterface.GetRayTracingService().CreateRayTracingAccelerationStructureBuffer(
			alignedAccelerationStructureSize,
			ERhiRayTracingAccelerationStructureType::BottomLevel,
			L"RayTracingBlas");

		entry.accelerationStructureSizeInBytes = alignedAccelerationStructureSize;
	}

	if (!entry.scratchBuffer || !entry.accelerationStructureBuffer)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS scratch or acceleration-structure allocation failed.");
	}
}

RayTracingBlasCache::BlasHandle RayTracingBlasCache::BuildHandle(const Entry& entry) const noexcept
{
	if (!entry.accelerationStructureBuffer)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache entry has no acceleration-structure storage.");
	}

	const BlasHandle handle{
		.resource = m_renderHardwareInterface.GetResourceService().GetResourceHandle(entry.accelerationStructureBuffer),
		.gpuAddress = m_renderHardwareInterface.GetResourceService().GetResourceGpuVirtualAddress(entry.accelerationStructureBuffer)
	};

	if (!handle.IsValid())
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache entry has no GPU resource or address.");
	}
	return handle;
}
