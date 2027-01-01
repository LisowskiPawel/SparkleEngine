// The bottom-level acceleration structures of the scene: one per static mesh, one per skinned mesh instance.

#include "Scene/RayTracing/RayTracingBlasCache.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Execution/PassExecutionDiagnostics.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureAllocator.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"
#include "Scene/Frame/RenderGeometry.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingBlasCacheLogger, "Renderer.RayTracing");

RayTracingBlasCache::RayTracingBlasCache(DynamicRhi& dynamicRhi, const GpuMeshCache& meshes) noexcept :
	m_dynamicRhi(dynamicRhi),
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
		entry.bUsedThisFrame = false;
	}
}

RayTracingBlas RayTracingBlasCache::EnsureBlas(
	RhiCommandList& commandList,
	const MeshInstance& instance,
	std::span<const DirectX::XMFLOAT4X4> jointMatrices,
	PassExecutionDiagnostics& diagnostics) noexcept
{
	const GpuMesh* mesh = m_meshes.Resolve(instance.Mesh);
	const bool bMissingMesh = mesh == nullptr;
	if (bMissingMesh)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache could not resolve the GPU mesh of a mesh instance.");
	}

	const bool bSkinned = instance.MeshKind == SceneMeshKind::Skeletal;
	const EntryKey key{.Mesh = instance.Mesh, .SkinnedSlot = bSkinned ? std::optional{instance.Object.GetValue()} : std::nullopt};
	Entry& entry = m_entries[key];
	entry.bUsedThisFrame = true;

	// A skinned instance is rebuilt for every pose; a static mesh never changes once it is built.
	const bool bBuild = bSkinned || !entry.Buffers.Structure;
	if (bBuild)
	{
		const RhiRayTracingGeometryDesc geometry = bSkinned ? BuildSkinnedGeometry(*mesh, instance, jointMatrices, entry) : mesh->GetRayTracingGeometry();
		BuildBlas(commandList, geometry, entry, diagnostics);
	}

	const bool bBuildStaticGeometry = bBuild && !bSkinned;
	if (bBuildStaticGeometry)
	{
		entry.Buffers.ReleaseScratch(m_dynamicRhi);
	}

	RhiResourceAllocator& resources = m_dynamicRhi.GetResourceAllocator();
	const RayTracingBlas blas{
		.Resource = resources.GetResourceHandle(entry.Buffers.Structure),
		.GpuAddress = resources.GetAccelerationStructureAddress(entry.Buffers.Structure),
		.bBuiltThisFrame = bBuild};

	const bool bInvalidBlas = !blas.Resource || blas.GpuAddress == 0;
	if (bInvalidBlas)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS cache entry has no GPU resource or address.");
	}

	return blas;
}

void RayTracingBlasCache::BuildBlas(RhiCommandList& commandList, const RhiRayTracingGeometryDesc& geometry, Entry& entry, PassExecutionDiagnostics& diagnostics) noexcept
{
	const RhiRayTracingAccelerationStructurePrebuildInfo prebuild = m_dynamicRhi.GetAccelerationStructureAllocator().GetBlasPrebuildInfo(geometry);
	const bool bInvalidPrebuild = prebuild.ResultDataMaxSizeInBytes == 0 || prebuild.ScratchDataSizeInBytes == 0;
	if (bInvalidPrebuild)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "BLAS prebuild sizing produced an unusable resource layout.");
	}

	entry.Buffers.Reserve(m_dynamicRhi, RhiRayTracingAccelerationStructureType::BottomLevel, prebuild.ScratchDataSizeInBytes, prebuild.ResultDataMaxSizeInBytes);

	RhiResourceAllocator& resources = m_dynamicRhi.GetResourceAllocator();
	const RhiResourceHandle scratch = resources.GetResourceHandle(entry.Buffers.Scratch);
	const RhiResourceHandle structure = resources.GetResourceHandle(entry.Buffers.Structure);
	const ScopedGpuEvent gpuScope = diagnostics.BeginGpuScope("BLAS Build");
	commandList.BuildBlas(geometry, scratch, structure);
}

// Linear blend skinning: the weighted sum of the vertex transformed by each joint that influences it.
static DirectX::XMFLOAT3 SkinPosition(
	const DirectX::XMFLOAT3& position,
	const VertexSkinInfluence& influence,
	std::span<const DirectX::XMFLOAT4X4> jointMatrices,
	std::uint32_t jointMatrixOffset) noexcept
{
	const DirectX::XMVECTOR sourceObjectPosition = DirectX::XMLoadFloat3(&position);
	DirectX::XMVECTOR skinnedObjectPosition = DirectX::XMVectorZero();
	float totalWeight = 0.0f;
	for (std::size_t influenceIndex = 0u; influenceIndex < std::size(influence.JointWeights); ++influenceIndex)
	{
		const float weight = influence.JointWeights[influenceIndex];
		const bool bWeightAtOrBelowLimit = weight <= 0.0f;
		if (bWeightAtOrBelowLimit)
		{
			continue;
		}

		const std::size_t jointMatrixIndex = static_cast<std::size_t>(jointMatrixOffset) + influence.JointIndices[influenceIndex];
		const bool bJointMatrixIndexAtOrAboveLimit = jointMatrixIndex >= jointMatrices.size();
		if (bJointMatrixIndexAtOrAboveLimit)
		{
			Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS vertex references a joint matrix outside the render scene.");
		}

		const DirectX::XMMATRIX jointMatrix = DirectX::XMLoadFloat4x4(&jointMatrices[jointMatrixIndex]);
		const DirectX::XMVECTOR transformedPosition = DirectX::XMVector3Transform(sourceObjectPosition, jointMatrix);
		const DirectX::XMVECTOR weightedPosition = DirectX::XMVectorScale(transformedPosition, weight);
		skinnedObjectPosition = DirectX::XMVectorAdd(skinnedObjectPosition, weightedPosition);
		totalWeight += weight;
	}

	const bool bTotalWeightAtOrBelowLimit = totalWeight <= 0.0f;
	if (bTotalWeightAtOrBelowLimit)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS vertex has no positive joint influence.");
	}

	DirectX::XMFLOAT3 result;
	DirectX::XMStoreFloat3(&result, skinnedObjectPosition);
	return result;
}

// Poses a skinned mesh on the CPU so its acceleration structure can be built from the posed vertices.
static void ComputeSkinnedPositions(const GpuMesh& mesh, std::span<const DirectX::XMFLOAT4X4> jointMatrices, std::uint32_t jointMatrixOffset, std::vector<DirectX::XMFLOAT3>& positions) noexcept
{
	const std::span<const VertexData> vertices = mesh.GetVertices();
	const std::span<const VertexSkinInfluence> skinInfluences = mesh.GetSkinInfluences();
	const bool bSkinInfluencesAligned = !vertices.empty() && vertices.size() == skinInfluences.size();
	const bool bMissingSkinData = !bSkinInfluencesAligned || jointMatrices.empty();
	if (bMissingSkinData)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS input has incomplete hit, skin-influence, or joint-matrix data.");
	}

	positions.clear();
	const auto vertexCount = vertices.size();
	positions.reserve(vertexCount);
	for (std::size_t vertexIndex = 0; vertexIndex < vertices.size(); ++vertexIndex)
	{
		const DirectX::XMFLOAT3 skinnedObjectPosition = SkinPosition(vertices[vertexIndex].ObjectPosition, skinInfluences[vertexIndex], jointMatrices, jointMatrixOffset);
		positions.push_back(skinnedObjectPosition);
	}
}

RhiRayTracingGeometryDesc RayTracingBlasCache::BuildSkinnedGeometry(const GpuMesh& mesh, const MeshInstance& instance, std::span<const DirectX::XMFLOAT4X4> jointMatrices, Entry& entry) noexcept
{
	const bool bJointMatrixOffsetMatches = instance.JointMatrixOffset == kInvalidMeshInstanceJointMatrixOffset;
	if (bJointMatrixOffsetMatches)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS input has no joint-matrix range.");
	}

	ComputeSkinnedPositions(mesh, jointMatrices, instance.JointMatrixOffset, m_skinnedPositions);
	ReplaceSkinnedVertexBuffer(m_skinnedPositions, entry);

	RhiRayTracingGeometryDesc geometry = mesh.GetRayTracingGeometry();
	geometry.VertexBuffer = {.Resource = m_dynamicRhi.GetResourceAllocator().GetResourceHandle(entry.SkinnedVertexBuffer)};
	geometry.VertexStrideInBytes = sizeof(DirectX::XMFLOAT3);
	geometry.VertexCount = static_cast<std::uint32_t>(m_skinnedPositions.size());
	return geometry;
}

void RayTracingBlasCache::ReplaceSkinnedVertexBuffer(std::span<const DirectX::XMFLOAT3> positions, Entry& entry) noexcept
{
	RhiResourceAllocator& resources = m_dynamicRhi.GetResourceAllocator();
	resources.ReleaseOwnedResource(entry.SkinnedVertexBuffer);

	const RhiBufferResourceDesc desc{.SizeInBytes = positions.size_bytes(), .StrideInBytes = sizeof(DirectX::XMFLOAT3), .Kind = RhiBufferKind::Vertex, .bAllowRayTracingBuildInput = true};
	auto* const positionsData = positions.data();
	entry.SkinnedVertexBuffer = resources.CreateHostUploadBuffer(desc, positionsData, L"RayTracingSkinnedBlasVertices");
	const bool bHasSkinnedVertexBuffer = static_cast<bool>(entry.SkinnedVertexBuffer);
	if (!bHasSkinnedVertexBuffer)
	{
		Diagnostics::Fatal(g_rayTracingBlasCacheLogger, __FILE__, __LINE__, "Skinned BLAS dynamic vertex-buffer allocation failed.");
	}
}

void RayTracingBlasCache::EndFrame() noexcept
{
	for (auto entry = m_entries.begin(); entry != m_entries.end();)
	{
		if (entry->second.bUsedThisFrame)
		{
			++entry;
			continue;
		}

		Release(entry->second);
		entry = m_entries.erase(entry);
	}
}

void RayTracingBlasCache::Clear() noexcept
{
	for (auto& [key, entry] : m_entries)
	{
		Release(entry);
	}

	m_entries.clear();
}

void RayTracingBlasCache::Release(Entry& entry) noexcept
{
	entry.Buffers.Release(m_dynamicRhi);
	m_dynamicRhi.GetResourceAllocator().ReleaseOwnedResource(entry.SkinnedVertexBuffer);
}
