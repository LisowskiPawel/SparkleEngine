#include "PCH.h"
#include "Scene/GpuScene/RenderSceneFrameGraphResources.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/FrameGraph.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"

#include <format>
#include <string_view>

static FrameGraphBufferHandle ImportRenderSceneGpuBuffer(FrameGraph& graph, const RenderSceneGpuBufferBinding& buffer, std::string_view name)
{
	if (!buffer)
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "Renderer.RenderSceneGpuResources");
		const auto message = std::format("Render-scene GPU buffer '{}' has no complete publication.", name);
		Diagnostics::Fatal(logger, __FILE__, __LINE__, message);
	}

	const auto desc = FrameGraphBufferDesc::Create(name, buffer.SizeInBytes, buffer.StrideInBytes);
	return graph.ImportBuffer(desc, buffer.Resource, ResourceState::ShaderResource);
}

RenderSceneGpuResources ImportRenderSceneGpuResources(FrameGraph& graph, const RenderSceneGpuBindings& bindings)
{
	return {
		.Lighting =
		{
			.DirectionalLights = ImportRenderSceneGpuBuffer(graph, bindings.Lighting.DirectionalLights, "DirectionalLights"),
			.PointLights = ImportRenderSceneGpuBuffer(graph, bindings.Lighting.PointLights, "PointLights"),
			.SpotLights = ImportRenderSceneGpuBuffer(graph, bindings.Lighting.SpotLights, "SpotLights"),
			.RectLights = ImportRenderSceneGpuBuffer(graph, bindings.Lighting.RectLights, "RectLights")
		},
		.Geometry =
		{
			.MeshInstances = ImportRenderSceneGpuBuffer(graph, bindings.Geometry.MeshInstances, "MeshInstances"),
			.MeshInstanceSlots = ImportRenderSceneGpuBuffer(graph, bindings.Geometry.MeshInstanceSlots, "MeshInstanceSlots"),
			.JointMatrices = ImportRenderSceneGpuBuffer(graph, bindings.Geometry.JointMatrices, "JointMatrices"),
			.PreviousJointMatrices = ImportRenderSceneGpuBuffer(graph, bindings.Geometry.PreviousJointMatrices, "PreviousJointMatrices")
		},
		.Materials = ImportRenderSceneGpuBuffer(graph, bindings.Materials, "SceneMaterials"),
		.RayTracing = {
			.Vertices = ImportRenderSceneGpuBuffer(graph, bindings.RayTracing.Vertices, "RayTracingHitVertices"),
			.SkinInfluences = ImportRenderSceneGpuBuffer(graph, bindings.RayTracing.SkinInfluences, "RayTracingHitSkinInfluences"),
			.Indices = ImportRenderSceneGpuBuffer(graph, bindings.RayTracing.Indices, "RayTracingHitIndices"),
			.Instances = ImportRenderSceneGpuBuffer(graph, bindings.RayTracing.Instances, "RayTracingHitInstances")
		}
	};
}
