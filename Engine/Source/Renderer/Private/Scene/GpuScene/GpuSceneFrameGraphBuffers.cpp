// Brings the scene's GPU buffers into a frame graph so passes can declare what they read.

#include "Scene/GpuScene/GpuSceneFrameGraphBuffers.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/FrameGraph.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"

#include <format>
#include <string_view>

static FrameGraphBufferHandle ImportGpuSceneBuffer(FrameGraph& graph, const StructuredBufferView& buffer, std::string_view name)
{
	const bool bUploaded = buffer.Resource && buffer.SizeInBytes > 0 && buffer.StrideInBytes > 0;
	if (!bUploaded)
	{
		SPARKLE_DEFINE_LOG_CATEGORY_STATIC(logger, "Renderer.GpuSceneFrameGraphBuffers");
		const std::string message = std::format("Scene GPU buffer '{}' was not uploaded for this frame.", name);
		Diagnostics::Fatal(logger, __FILE__, __LINE__, message);
	}

	const FrameGraphBufferDesc desc = FrameGraphBufferDesc::Create(name, buffer.SizeInBytes, buffer.StrideInBytes);
	return graph.RegisterExternalBuffer(desc, buffer.Resource, RhiResourceState::ShaderResource);
}

GpuSceneFrameGraphBuffers ImportGpuSceneBuffers(FrameGraph& graph, const GpuSceneBuffers& buffers)
{
	return {
		.Lighting =
			{.DirectionalLights = ImportGpuSceneBuffer(graph, buffers.Lighting.DirectionalLights, "DirectionalLights"),
				.PointLights = ImportGpuSceneBuffer(graph, buffers.Lighting.PointLights, "PointLights"),
				.SpotLights = ImportGpuSceneBuffer(graph, buffers.Lighting.SpotLights, "SpotLights"),
				.RectLights = ImportGpuSceneBuffer(graph, buffers.Lighting.RectLights, "RectLights")},
		.Geometry =
			{.MeshInstances = ImportGpuSceneBuffer(graph, buffers.Geometry.MeshInstances, "MeshInstances"),
				.MeshInstanceSlots = ImportGpuSceneBuffer(graph, buffers.Geometry.MeshInstanceSlots, "MeshInstanceSlots"),
				.JointMatrices = ImportGpuSceneBuffer(graph, buffers.Geometry.JointMatrices, "JointMatrices"),
				.PreviousJointMatrices = ImportGpuSceneBuffer(graph, buffers.Geometry.PreviousJointMatrices, "PreviousJointMatrices")},
		.Materials = ImportGpuSceneBuffer(graph, buffers.Materials, "SceneMaterials"),
		.RayTracing =
			{.Vertices = ImportGpuSceneBuffer(graph, buffers.RayTracing.Vertices, "RayTracingHitVertices"),
				.SkinInfluences = ImportGpuSceneBuffer(graph, buffers.RayTracing.SkinInfluences, "RayTracingHitSkinInfluences"),
				.Indices = ImportGpuSceneBuffer(graph, buffers.RayTracing.Indices, "RayTracingHitIndices"),
				.Instances = ImportGpuSceneBuffer(graph, buffers.RayTracing.Instances, "RayTracingHitInstances")},
		.EmissiveTriangles = {
			.Sources = ImportGpuSceneBuffer(graph, buffers.EmissiveTriangles.Sources, "EmissiveTriangleSources"),
			.Offsets = ImportGpuSceneBuffer(graph, buffers.EmissiveTriangles.Offsets, "EmissiveTriangleOffsets")}};
}
