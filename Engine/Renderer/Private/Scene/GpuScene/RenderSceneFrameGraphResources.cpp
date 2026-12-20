#include "PCH.h"
#include "Scene/GpuScene/RenderSceneFrameGraphResources.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "RayTracing/RayTracingHitData.h"
#include "RHI/Public/Interop/ResourceState.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"
#include "ShaderData/LightGpuData.h"
#include "ShaderData/MaterialShaderData.h"
#include "ShaderData/MeshInstanceShaderData.h"

static FrameGraphBufferHandle DeclareRenderSceneGpuBuffer(FrameGraphBuilder& builder, const char* name, std::uint32_t strideInBytes)
{
	const FrameGraphBufferDesc desc = FrameGraphBufferDesc::Create(name, strideInBytes, strideInBytes);
	return builder.ReservePersistentBuffer(desc, ResourceState::ShaderResource);
}

static void BindRenderSceneGpuBuffer(FrameGraph& graph, FrameGraphBufferHandle handle, const RenderSceneGpuBufferBinding& buffer) noexcept
{
	if (!buffer)
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "Renderer.RenderSceneGpuResources");
		Diagnostics::Fatal(logger, __FILE__, __LINE__, "Render-scene GPU buffer publication is incomplete.");
	}

	graph.BindPersistentBuffer(handle, buffer.Resource, buffer.SizeInBytes, buffer.StrideInBytes, ResourceState::ShaderResource);
}

RenderSceneGpuResources DeclareRenderSceneGpuResources(FrameGraphBuilder& builder)
{
	return RenderSceneGpuResources{
		.Lighting =
		RenderSceneGpuLightingResources{
			.DirectionalLights = DeclareRenderSceneGpuBuffer(builder, "DirectionalLights", sizeof(DirectionalLightGpuData)),
			.PointLights = DeclareRenderSceneGpuBuffer(builder, "PointLights", sizeof(PointLightGpuData)),
			.SpotLights = DeclareRenderSceneGpuBuffer(builder, "SpotLights", sizeof(SpotLightGpuData)),
			.RectLights = DeclareRenderSceneGpuBuffer(builder, "RectLights", sizeof(RectLightGpuData))
		},
		.Geometry =
		RenderSceneGpuGeometryResources{
			.MeshInstances = DeclareRenderSceneGpuBuffer(builder, "MeshInstances", sizeof(MeshInstanceData)),
			.MeshInstanceSlots = DeclareRenderSceneGpuBuffer(builder, "MeshInstanceSlots", sizeof(std::uint32_t)),
			.JointMatrices = DeclareRenderSceneGpuBuffer(builder, "JointMatrices", sizeof(JointMatrixData)),
			.PreviousJointMatrices = DeclareRenderSceneGpuBuffer(builder, "PreviousJointMatrices", sizeof(JointMatrixData))
		},
		.Materials = DeclareRenderSceneGpuBuffer(builder, "SceneMaterials", sizeof(MaterialShaderData)),
		.RayTracing = RenderSceneGpuRayTracingResources{
			.Vertices = DeclareRenderSceneGpuBuffer(builder, "RayTracingHitVertices", sizeof(RayTracingHitVertex)),
			.SkinInfluences = DeclareRenderSceneGpuBuffer(builder, "RayTracingHitSkinInfluences", sizeof(VertexSkinInfluenceData)),
			.Indices = DeclareRenderSceneGpuBuffer(builder, "RayTracingHitIndices", sizeof(std::uint32_t)),
			.Instances = DeclareRenderSceneGpuBuffer(builder, "RayTracingHitInstances", sizeof(RayTracingHitInstance))
		}
	};
}

void BindRenderSceneGpuResources(FrameGraph& graph, const RenderSceneGpuResources& resources, const RenderSceneGpuBindings& sceneGpuBindings) noexcept
{
	BindRenderSceneGpuBuffer(graph, resources.Lighting.DirectionalLights, sceneGpuBindings.Lighting.DirectionalLights);
	BindRenderSceneGpuBuffer(graph, resources.Lighting.PointLights, sceneGpuBindings.Lighting.PointLights);
	BindRenderSceneGpuBuffer(graph, resources.Lighting.SpotLights, sceneGpuBindings.Lighting.SpotLights);
	BindRenderSceneGpuBuffer(graph, resources.Lighting.RectLights, sceneGpuBindings.Lighting.RectLights);

	BindRenderSceneGpuBuffer(graph, resources.Geometry.MeshInstances, sceneGpuBindings.Geometry.MeshInstances);
	BindRenderSceneGpuBuffer(graph, resources.Geometry.MeshInstanceSlots, sceneGpuBindings.Geometry.MeshInstanceSlots);
	BindRenderSceneGpuBuffer(graph, resources.Geometry.JointMatrices, sceneGpuBindings.Geometry.JointMatrices);

	BindRenderSceneGpuBuffer(graph, resources.Geometry.PreviousJointMatrices, sceneGpuBindings.Geometry.PreviousJointMatrices);
	BindRenderSceneGpuBuffer(graph, resources.Materials, sceneGpuBindings.Materials);

	BindRenderSceneGpuBuffer(graph, resources.RayTracing.Vertices, sceneGpuBindings.RayTracing.Vertices);

	BindRenderSceneGpuBuffer(graph, resources.RayTracing.SkinInfluences, sceneGpuBindings.RayTracing.SkinInfluences);

	BindRenderSceneGpuBuffer(graph, resources.RayTracing.Indices, sceneGpuBindings.RayTracing.Indices);
	BindRenderSceneGpuBuffer(graph, resources.RayTracing.Instances, sceneGpuBindings.RayTracing.Instances);
}
