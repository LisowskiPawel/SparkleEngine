#include "PCH.h"
#include "Scene/GpuScene/RenderSceneFrameGraphResources.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"

#include <format>
#include <string_view>

static FrameGraphBufferHandle ImportRenderSceneGpuBuffer(FrameGraphBuilder& builder, const RenderSceneGpuBufferBinding& buffer, std::string_view name)
{
	if (!buffer)
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "Renderer.RenderSceneGpuResources");
		const auto message = std::format("Render-scene GPU buffer '{}' has no complete publication.", name);
		Diagnostics::Fatal(logger, __FILE__, __LINE__, message);
	}

	const auto desc = FrameGraphBufferDesc::Create(name, buffer.SizeInBytes, buffer.StrideInBytes);
	return builder.ImportBuffer(desc, buffer.Resource, ResourceState::ShaderResource);
}

RenderSceneGpuResources ImportRenderSceneGpuResources(FrameGraphBuilder& builder, const RenderSceneGpuBindings& bindings)
{
	return {
	    .Lighting =
	        {.DirectionalLights = ImportRenderSceneGpuBuffer(builder, bindings.Lighting.DirectionalLights, "DirectionalLights"),
	            .PointLights = ImportRenderSceneGpuBuffer(builder, bindings.Lighting.PointLights, "PointLights"),
	            .SpotLights = ImportRenderSceneGpuBuffer(builder, bindings.Lighting.SpotLights, "SpotLights"),
	            .RectLights = ImportRenderSceneGpuBuffer(builder, bindings.Lighting.RectLights, "RectLights")},
	    .Geometry =
	        {.MeshInstances = ImportRenderSceneGpuBuffer(builder, bindings.Geometry.MeshInstances, "MeshInstances"),
	            .MeshInstanceSlots = ImportRenderSceneGpuBuffer(builder, bindings.Geometry.MeshInstanceSlots, "MeshInstanceSlots"),
	            .JointMatrices = ImportRenderSceneGpuBuffer(builder, bindings.Geometry.JointMatrices, "JointMatrices"),
	            .PreviousJointMatrices = ImportRenderSceneGpuBuffer(builder, bindings.Geometry.PreviousJointMatrices, "PreviousJointMatrices")},
	    .Materials = ImportRenderSceneGpuBuffer(builder, bindings.Materials, "SceneMaterials"),
	    .RayTracing = {
	        .Vertices = ImportRenderSceneGpuBuffer(builder, bindings.RayTracing.Vertices, "RayTracingHitVertices"),
	        .SkinInfluences = ImportRenderSceneGpuBuffer(builder, bindings.RayTracing.SkinInfluences, "RayTracingHitSkinInfluences"),
	        .Indices = ImportRenderSceneGpuBuffer(builder, bindings.RayTracing.Indices, "RayTracingHitIndices"),
	        .Instances = ImportRenderSceneGpuBuffer(builder, bindings.RayTracing.Instances, "RayTracingHitInstances")}};
}
