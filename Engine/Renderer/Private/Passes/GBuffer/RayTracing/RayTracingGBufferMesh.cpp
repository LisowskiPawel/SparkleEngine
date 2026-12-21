#include "Passes/GBuffer/RayTracing/RayTracingGBufferMesh.h"
#include "Frame/RenderFrame.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/GBuffer/RayTracing/RayTracingGBufferShaders.h"
#include "RayTracing/RayTracingMaterialPass.h"
#include "ShaderData/SceneShaderParameters.h"

template <typename TShader> static auto& BuildRayTracingGBufferParameters(FrameGraphBuilder& builder, const RenderFrame& frame, const RenderFrameGraphResources& resources)
{
	const GBufferRenderTargets& targets = resources.Transient.GBuffer;

	auto& parameters = builder.AllocParameters<TShader>();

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

void AddRayTracingGBufferMeshPass(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	RenderViewportExtent sceneExtent,
	RenderRayTracingScene& rayTracingScene,
	const RenderFrameGraphResources& resources)
{
	AddRayTracingMaterialPass<RayTracingGBufferInlineCS, RayTracingGBufferRGS>(
		builder,
		"RayTracingGBuffer",
		rayTracingScene,
		ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u),
		RayTracingDispatchDimensions{.Width = sceneExtent.Width, .Height = sceneExtent.Height, .Depth = 1u},
		[&]<typename TShader>() -> auto& { return BuildRayTracingGBufferParameters<TShader>(builder, frame, resources); });
}
