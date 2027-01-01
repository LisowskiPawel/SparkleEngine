// The vertices and indices a ray hit reads to shade the surface it struck, for every mesh instance of the frame.

#include "Scene/GpuScene/GpuSceneRayTracingHitBuffers.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Hash/FnvHash.h"
#include "Scene/Frame/RenderGeometry.h"
#include "Scene/GpuScene/RayTracingHitGeometry.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuSceneRayTracingHitBuffersLogger, "Renderer.GpuSceneRayTracingHitBuffers");

GpuSceneRayTracingHitBuffers::GpuSceneRayTracingHitBuffers(RhiResourceAllocator& resources, const GpuMeshCache& meshes) noexcept :
	m_resources(resources),
	m_meshes(meshes)
{
}

// A mesh handle is never reused, so the object slots and their mesh handles identify the geometry completely.
static std::uint64_t HashInstanceSet(std::span<const MeshInstance> meshInstances) noexcept
{
	const auto meshInstanceCount = meshInstances.size();
	std::uint64_t hash = Hash::ContinueFnv1a64Value(Hash::kFnv64OffsetBasis, meshInstanceCount);
	for (const MeshInstance& instance : meshInstances)
	{
		const auto objectValue = instance.Object.GetValue();
		hash = Hash::ContinueFnv1a64Value(hash, objectValue);
		hash = Hash::ContinueFnv1a64Value(hash, instance.Mesh.Value);
	}

	const std::uint64_t hashInstanceSet = Hash::FinalizeFnv1a64(hash);
	return hashInstanceSet;
}

GpuSceneHitGeometryBufferViews GpuSceneRayTracingHitBuffers::Update(std::span<const MeshInstance> instances)
{
	const std::uint64_t instanceSetHash = HashInstanceSet(instances);
	const bool bBuiltInstanceSetHashDiffers = m_builtInstanceSetHash != instanceSetHash;
	if (bBuiltInstanceSetHashDiffers)
	{
		Rebuild(instances);
		m_builtInstanceSetHash = instanceSetHash;
	}

	GpuSceneHitGeometryBufferViews update = {.Vertices = m_vertices.GetView(), .SkinInfluences = m_skinInfluences.GetView(), .Indices = m_indices.GetView(), .Instances = m_instances.GetView()};
	return update;
}

void GpuSceneRayTracingHitBuffers::Rebuild(std::span<const MeshInstance> instances)
{
	const RayTracingHitGeometry geometry = BuildRayTracingHitGeometry(instances, m_meshes);

	// Each buffer is written once; the one it replaces is released after the frames that still read it.
	m_vertices = OwnedStructuredBuffer(m_resources, std::as_bytes(std::span(geometry.Vertices)), sizeof(geometry.Vertices[0]), L"RayTracingHitVertices");
	m_skinInfluences = OwnedStructuredBuffer(m_resources, std::as_bytes(std::span(geometry.SkinInfluences)), sizeof(geometry.SkinInfluences[0]), L"RayTracingHitSkinInfluences");
	m_indices = OwnedStructuredBuffer(m_resources, std::as_bytes(std::span(geometry.Indices)), sizeof(geometry.Indices[0]), L"RayTracingHitIndices");
	m_instances = OwnedStructuredBuffer(m_resources, std::as_bytes(std::span(geometry.Instances)), sizeof(geometry.Instances[0]), L"RayTracingHitInstances");

	const bool bMissingVertexData = !m_vertices || !m_skinInfluences;
	const bool bMissingGeometry = !m_indices || !m_instances;
	const bool bMissingMeshData = bMissingVertexData || bMissingGeometry;
	if (bMissingMeshData)
	{
		Diagnostics::Fatal(g_gpuSceneRayTracingHitBuffersLogger, __FILE__, __LINE__, "Ray-tracing hit geometry allocation or upload failed.");
	}
}
