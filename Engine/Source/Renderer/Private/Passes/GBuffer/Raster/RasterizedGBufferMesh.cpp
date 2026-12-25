#include "Passes/GBuffer/Raster/RasterizedGBufferMesh.h"

#include "Passes/RenderFrame.h"
#include "RHI/Public/Config/DepthConvention.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/RenderFrameGraphResources.h"
#include "Passes/GBuffer/Raster/GBufferMeshPass.h"
#include "Passes/GBuffer/Raster/GBufferShaders.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "Scene/Materials/MaterialEmissionCVars.h"
#include "View/RenderView.h"

#include <cstdint>
#include <utility>

static auto& BuildGBufferRasterParameters(FrameGraph& graph, const RenderFrame& frame, const RenderFrameGraphResources& resources)
{
	const RenderFrameGraphImportedSceneResources& externalResources = resources.ImportedScene;

	auto& parameters = graph.AllocParameters<GBufferShaderParameters>(GBufferShaderParameters::GetMetadata());

	parameters->Vertex.MeshInstances = externalResources.Scene.Geometry.MeshInstances;
	parameters->Vertex.MeshInstanceSlots = externalResources.Scene.Geometry.MeshInstanceSlots;
	parameters->Vertex.JointMatrices = externalResources.Scene.Geometry.JointMatrices;
	parameters->Vertex.PreviousJointMatrices = externalResources.Scene.Geometry.PreviousJointMatrices;
	parameters->Pixel.SceneMaterials = externalResources.Scene.Materials;
	parameters->Pixel.GBufferWriteInstanceIdentity = frame.View.viewMode == RenderViewMode::GpuSceneInstances ? 1u : 0u;
	parameters->Pixel.EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;

	parameters->Vertex.ViewCamera = frame.View.cameraUniform;
	parameters->Vertex.ViewTemporal = frame.View.temporalUniform;
	parameters->Pixel.View = frame.View.uniform;
	parameters->Pixel.ViewTemporal = frame.View.temporalUniform;

	return parameters;
}

void AddRasterizedGBufferMeshPass(FrameGraph& graph, const RenderFrame& frame, GpuMeshCache& gpuMeshCache, const RenderFrameGraphResources& resources)
{
	const RhiGraphicsPipelineDesc pipelineState{.Depth = {.DepthFunc = DepthConvention::RasterComparison}};
	const auto& targets = resources.Transient.GBuffer;
	constexpr auto clear = FrameGraphAttachmentLoadAction::Clear;
	FrameGraphRenderTargetBindings attachments{
		.Colors =
		{
			{
				{.Handle = targets.BaseColor, .Load = clear, .Label = "BaseColor"},
				{.Handle = targets.WorldNormal, .Load = clear, .Label = "WorldNormal"},
				{.Handle = targets.WorldTangent, .Load = clear, .Label = "WorldTangent"},
				{.Handle = targets.Material, .Load = clear, .Label = "Material"},
				{.Handle = targets.Emissive, .Load = clear, .Label = "Emissive"},
				{.Handle = targets.Subsurface, .Load = clear, .Label = "Subsurface"},
				{.Handle = targets.MotionVector, .Load = clear, .Label = "MotionVector"},
				{.Handle = targets.InstanceIdentity, .Load = clear, .Label = "InstanceIdentity"}
			}
		},
		.DepthStencil = {.Handle = targets.DeviceZ, .Load = clear, .Label = "DeviceZ"},
		.bHasDepthStencil = true
	};
	attachments.ColorCount = static_cast<std::uint32_t>(attachments.Colors.size());
	auto& parameters = BuildGBufferRasterParameters(graph, frame, resources);
	GBufferMeshPass meshPass(gpuMeshCache, frame.PreparedScene, frame.View);
	graph.DrawRaster(GlobalShader<GBufferPS>::GetRegistration().ShaderName, attachments, parameters, pipelineState, std::move(meshPass));
}
