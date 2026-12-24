#include "Passes/GBuffer/RayTracing/RayTracingGBufferMesh.h"
#include "Frame/RenderFrame.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/GBuffer/RayTracing/RayTracingGBufferShaders.h"
#include "RayTracing/RayTracingMaterialPass.h"
#include "ShaderData/SceneShaderParameters.h"

template <typename TShader> static auto& BuildRayTracingGBufferParameters(FrameGraph& graph, const RenderFrame& frame, const RenderFrameGraphResources& resources)
{
	const GBufferRenderTargets& targets = resources.Transient.GBuffer;

	auto& parameters = graph.AllocParameters<TShader>();

	parameters->GBufferInstanceIdentity = targets.InstanceIdentity;
	parameters->GBufferWriteInstanceIdentity = frame.View.viewMode == RenderViewMode::GpuSceneInstances ? 1u : 0u;

	parameters->GBufferBaseColor = targets.BaseColor;
	parameters->GBufferWorldNormal = targets.WorldNormal;
	parameters->GBufferWorldTangent = targets.WorldTangent;
	parameters->GBufferMaterial = targets.Material;
	parameters->GBufferEmissive = targets.Emissive;
	parameters->GBufferSubsurface = targets.Subsurface;
	parameters->GBufferDeviceZ = targets.DeviceZ;
	parameters->GBufferMotionVector = targets.MotionVector;

	BindSceneShaderParameters(frame, parameters, resources);

	return parameters;
}

void AddRayTracingGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderRayTracingScene& rayTracingScene, const RenderFrameGraphResources& resources)
{
	AddRayTracingMaterialPass<RayTracingGBufferInlineCS, RayTracingGBufferRGS>(
		graph,
		rayTracingScene,
		sceneExtent,
		[&]<typename TShader>() -> auto& { return BuildRayTracingGBufferParameters<TShader>(graph, frame, resources); });
}
