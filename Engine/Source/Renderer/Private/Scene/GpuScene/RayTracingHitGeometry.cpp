// Gathers the hit geometry of every mesh instance of a frame into the arrays the hit buffers upload.

#include "Scene/GpuScene/RayTracingHitGeometry.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "Meshes/GpuMeshPreparation.h"
#include "Scene/Frame/RenderSceneFrame.h"

#include <limits>
#include <unordered_map>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayTracingHitGeometryLogger, "Renderer.RayTracingHitGeometry");

using MeshHitOffsets = std::unordered_map<const GpuMesh*, RayTracingHitInstance>;

// Instances of one mesh share its vertices and indices.
static RayTracingHitInstance AppendMeshOnce(const GpuMesh& mesh, MeshHitOffsets& meshOffsets, RayTracingHitGeometry& geometry)
{
	{
		const auto existing = meshOffsets.find(&mesh);
		const bool bFoundExisting = existing != meshOffsets.end();
		if (bFoundExisting)
		{
			return existing->second;
		}
	}

	const std::span<const VertexData> meshVertices = mesh.GetVertices();
	const std::span<const std::uint32_t> meshIndices = mesh.GetRayTracingHitIndices();
	const std::span<const VertexSkinInfluence> skinInfluences = mesh.GetSkinInfluences();
	constexpr std::size_t maximumElementCount = (std::numeric_limits<std::uint32_t>::max)();
	const bool bTriangles = meshIndices.size() >= 3u && meshIndices.size() % 3u == 0u;
	const bool bSkinningValid = !mesh.HasSkinInfluences() || skinInfluences.size() == meshVertices.size();
	const bool bHasGeometry = !meshVertices.empty() && bTriangles;
	const bool bMeshReady = bHasGeometry && bSkinningValid;
	const bool bVerticesFit = meshVertices.size() <= maximumElementCount - geometry.Vertices.size();
	const bool bIndicesFit = meshIndices.size() <= maximumElementCount - geometry.Indices.size();
	const bool bInvalidVertices = !bMeshReady || !bVerticesFit;
	const bool bInvalidMesh = bInvalidVertices || !bIndicesFit;
	if (bInvalidMesh)
	{
		Diagnostics::Fatal(g_rayTracingHitGeometryLogger, __FILE__, __LINE__, "Ray-tracing work references invalid mesh hit data.");
	}

	const RayTracingHitInstance offsets{.FirstVertex = static_cast<std::uint32_t>(geometry.Vertices.size()), .FirstIndex = static_cast<std::uint32_t>(geometry.Indices.size())};
	geometry.Vertices.insert(geometry.Vertices.end(), meshVertices.begin(), meshVertices.end());
	geometry.Indices.insert(geometry.Indices.end(), meshIndices.begin(), meshIndices.end());

	const bool bHasSkinInfluences = mesh.HasSkinInfluences();
	if (bHasSkinInfluences)
	{
		// Influences share the vertex index. Shaders read them for skinned instances only, so static meshes get rows
		// just where a skinned mesh follows them.
		geometry.SkinInfluences.resize(offsets.FirstVertex);
		for (const VertexSkinInfluence& influence : skinInfluences)
		{
			const auto skinInfluence = ConvertGpuMeshSkinInfluence(influence);
			geometry.SkinInfluences.push_back(skinInfluence);
		}
	}

	meshOffsets.emplace(&mesh, offsets);
	return offsets;
}

static void AppendInstance(const MeshInstance& instance, const GpuMeshCache& meshes, MeshHitOffsets& meshOffsets, RayTracingHitGeometry& geometry)
{
	const GpuMesh* mesh = meshes.Resolve(instance.Mesh);
	const bool bSkeletal = instance.MeshKind == SceneMeshKind::Skeletal;
	const bool bHasPose = instance.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
	const bool bHasSkin = mesh != nullptr && mesh->HasSkinInfluences();
	const bool bHasSkinning = bHasPose && bHasSkin;
	const bool bMissingSkinning = bSkeletal && !bHasSkinning;
	const bool bMissingMesh = mesh == nullptr || bMissingSkinning;
	if (bMissingMesh)
	{
		Diagnostics::Fatal(g_rayTracingHitGeometryLogger, __FILE__, __LINE__, "Ray-tracing work references incomplete mesh or skinning data.");
	}

	geometry.Instances[instance.Object.GetValue()] = AppendMeshOnce(*mesh, meshOffsets, geometry);
}

RayTracingHitGeometry BuildRayTracingHitGeometry(std::span<const MeshInstance> meshInstances, const GpuMeshCache& meshes)
{
	RayTracingHitGeometry geometry;
	const bool bMeshInstancesEmpty = meshInstances.empty();
	if (bMeshInstancesEmpty)
	{
		// Passes bind the hit buffers of an empty scene too, so each keeps one element.
		geometry.Vertices.resize(1);
		geometry.SkinInfluences.resize(1);
		geometry.Indices.resize(1);
		geometry.Instances.resize(1);
		return geometry;
	}

	// Mesh instances are ordered by object slot.
	const auto objectValue = meshInstances.back().Object.GetValue();
	geometry.Instances.resize(static_cast<std::size_t>(objectValue) + 1u);
	MeshHitOffsets meshOffsets;
	const auto meshInstanceCount = meshInstances.size();
	meshOffsets.reserve(meshInstanceCount);
	for (const MeshInstance& instance : meshInstances)
	{
		AppendInstance(instance, meshes, meshOffsets, geometry);
	}

	const bool bSkinInfluencesEmpty = geometry.SkinInfluences.empty();
	if (bSkinInfluencesEmpty)
	{
		// Passes bind the buffer in a scene without skinned meshes too.
		geometry.SkinInfluences.resize(1);
	}

	return geometry;
}
