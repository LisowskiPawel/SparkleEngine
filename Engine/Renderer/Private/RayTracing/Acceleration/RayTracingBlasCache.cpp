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

	const bool bSkinned = draw.Geometry.MeshKind == SceneMeshKind::Skeletal;
	const EntryKey key{.Mesh = draw.Geometry.Mesh, .SkinnedSlot = bSkinned ? std::optional{gpuSceneSlot} : std::nullopt};
	Entry& entry = m_entries[key];
	entry.bTouchedThisFrame = true;
	if (bSkinned)
	{
		const auto geometry = BuildSkinnedGeometry(preparedScene, draw, *mesh, entry);
		return BuildBlas(commandList, geometry, entry, diagnostics);
	}

	const auto geometry = mesh->GetRayTracingGeometry();
	if (entry.buffers.Structure && AreRayTracingBlasGeometriesEqual(entry.geometry, geometry))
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

	entry.buffers.Prepare(m_renderHardwareInterface, ERhiRayTracingAccelerationStructureType::BottomLevel, prebuildInfo.ScratchDataSizeInBytes, prebuildInfo.ResultDataMaxSizeInBytes);

	entry.geometry = geometry;
	entry.buffers.Track(m_renderHardwareInterface, commandList);
	auto& resources = m_renderHardwareInterface.GetResourceService();
	const auto scratchAddress = resources.GetResourceGpuVirtualAddress(entry.buffers.Scratch);
	const auto structureAddress = resources.GetResourceGpuVirtualAddress(entry.buffers.Structure);

	{
		auto blasGpuScope = diagnostics != nullptr ? diagnostics->BeginGpuScope("BLAS Build") : ScopedGpuScope{};

		commandList.BuildBottomLevelAccelerationStructure(geometry, scratchAddress, structureAddress);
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
	entry.buffers.Release(m_renderHardwareInterface);
	m_renderHardwareInterface.GetResourceService().ReleaseOwnedResource(entry.dynamicVertexBuffer);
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
	auto geometry = mesh.GetRayTracingGeometry();
	const auto positions = m_renderHardwareInterface.GetResourceService().GetResourceHandle(entry.dynamicVertexBuffer);
	geometry.VertexBuffer = {.Resource = positions};
	geometry.VertexStrideInBytes = sizeof(DirectX::XMFLOAT3);
	geometry.VertexCount = static_cast<std::uint32_t>(m_skinnedPositionScratch.size());
	return geometry;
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

RayTracingBlasCache::BlasHandle RayTracingBlasCache::BuildHandle(const Entry& entry) const noexcept
{
	if (!entry.buffers.Structure)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache entry has no acceleration-structure storage.");
	}

	auto& resources = m_renderHardwareInterface.GetResourceService();
	const BlasHandle handle{.resource = resources.GetResourceHandle(entry.buffers.Structure), .gpuAddress = resources.GetResourceGpuVirtualAddress(entry.buffers.Structure)};

	if (!handle.IsValid())
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache entry has no GPU resource or address.");
	}
	return handle;
}
