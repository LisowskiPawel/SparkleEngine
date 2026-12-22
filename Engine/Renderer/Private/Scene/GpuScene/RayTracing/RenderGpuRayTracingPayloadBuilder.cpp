#include "PCH.h"
#include "Scene/GpuScene/RayTracing/RenderGpuRayTracingPayloadBuilder.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "Meshes/GpuMeshPreparation.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <limits>
#include <unordered_map>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderGpuRayTracingPayloadBuilderLogger, "Renderer.RenderGpuRayTracingPayloadBuilder");

using MeshHitDataOffsets = std::unordered_map<const GpuMesh*, RayTracingHitInstance>;

static RayTracingHitInstance ResolveMeshOffsets(MeshHitDataOffsets& meshOffsets, const GpuMesh& mesh, RenderGpuRayTracingPayloads& payloads)
{
	if (const auto existing = meshOffsets.find(&mesh); existing != meshOffsets.end())
	{
		return existing->second;
	}

	const std::span<const VertexData> meshVertices = mesh.GetVertices();
	const std::span<const std::uint32_t> meshIndices = mesh.GetRayTracingHitIndices();
	const std::span<const VertexSkinInfluence> skinInfluences = mesh.GetSkinInfluences();
	constexpr std::size_t maximumPayloadElementCount = (std::numeric_limits<std::uint32_t>::max)();
	const bool bTriangles = meshIndices.size() >= 3u && meshIndices.size() % 3u == 0u;
	const bool bSkinningValid = !mesh.HasSkinInfluences() || skinInfluences.size() == meshVertices.size();
	const bool bMeshReady = !meshVertices.empty() && bTriangles && bSkinningValid;
	const bool bVerticesFit = meshVertices.size() <= maximumPayloadElementCount - payloads.Vertices.size();
	const bool bIndicesFit = meshIndices.size() <= maximumPayloadElementCount - payloads.Indices.size();
	if (!bMeshReady || !bVerticesFit || !bIndicesFit)
	{
		Diagnostics::Fatal(g_renderGpuRayTracingPayloadBuilderLogger, __FILE__, __LINE__, "Ray-tracing work references invalid mesh hit data.");
	}

	const RayTracingHitInstance offsets{.FirstVertex = static_cast<std::uint32_t>(payloads.Vertices.size()), .FirstIndex = static_cast<std::uint32_t>(payloads.Indices.size())};

	payloads.Vertices.insert(payloads.Vertices.end(), meshVertices.begin(), meshVertices.end());
	if (mesh.HasSkinInfluences())
	{
		for (const VertexSkinInfluence& influence : skinInfluences)
		{
			payloads.SkinInfluences.push_back(ConvertGpuMeshSkinInfluence(influence));
		}
	}
	else
	{
		payloads.SkinInfluences.resize(payloads.Vertices.size());
	}
	payloads.Indices.insert(payloads.Indices.end(), meshIndices.begin(), meshIndices.end());
	meshOffsets.emplace(&mesh, offsets);
	return offsets;
}

static void AppendInstance(
	const PreparedRenderPrimitive& primitive,
	const GpuMeshCache& meshes,
	RenderGpuRayTracingPayloads& payloads,
	MeshHitDataOffsets& meshOffsets)
{
	const MeshDraw& draw = primitive.Draw;
	const GpuMesh* gpuMesh = meshes.Resolve(draw.Geometry.Mesh);

	const bool bSkeletal = draw.Geometry.MeshKind == SceneMeshKind::Skeletal;
	const bool bHasPose = draw.Skinning.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
	const bool bHasSkin = gpuMesh && gpuMesh->HasSkinInfluences();
	if (!gpuMesh || (bSkeletal && (!bHasPose || !bHasSkin)))
	{
		Diagnostics::Fatal(g_renderGpuRayTracingPayloadBuilderLogger, __FILE__, __LINE__, "Ray-tracing work references incomplete mesh or skinning data.");
	}

	payloads.Instances[primitive.Object.GetValue()] = ResolveMeshOffsets(meshOffsets, *gpuMesh, payloads);
}

RenderGpuRayTracingPayloads BuildRenderGpuRayTracingPayloads(const PreparedRenderScene& preparedScene, const GpuMeshCache& meshes)
{
	RenderGpuRayTracingPayloads payloads;
	const auto& primitives = preparedScene.primitives;
	if (primitives.empty())
	{
		// Keep valid descriptors for passes that bind the empty ray scene.
		payloads.Vertices.resize(1);
		payloads.SkinInfluences.resize(1);
		payloads.Indices.resize(1);
		payloads.Instances.resize(1);
		return payloads;
	}
	// The prepared frame preserves ascending object slots.
	payloads.Instances.resize(static_cast<std::size_t>(primitives.back().Object.GetValue()) + 1u);
	MeshHitDataOffsets meshOffsets;
	meshOffsets.reserve(primitives.size());
	for (const auto& primitive : primitives)
	{
		AppendInstance(primitive, meshes, payloads, meshOffsets);
	}

	if (payloads.Vertices.empty() || payloads.Indices.empty())
	{
		Diagnostics::Fatal(g_renderGpuRayTracingPayloadBuilderLogger, __FILE__, __LINE__, "Ray-tracing work produced no geometry payload.");
	}
	return payloads;
}
