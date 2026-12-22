#include "Passes/GBuffer/Raster/RasterizedGBufferMesh.h"

#include "Frame/RenderFrame.h"
#include "Config/DepthConvention.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Passes/GBuffer/Raster/GBufferMeshPass.h"
#include "Passes/GBuffer/Raster/GBufferShaders.h"
#include "Pipeline/RasterPassRenderState.h"
#include "Scene/Materials/MaterialEmissionControls.h"
#include "View/RenderView.h"

#include <cstdint>
#include <utility>

static auto& BuildGBufferRasterParameters(FrameGraphBuilder& builder, const RenderFrame& frame, const RenderFrameGraphResources& resources)
{
	const RenderFrameGraphImportedSceneResources& externalResources = resources.ImportedScene;

	static const auto metadata = ShaderParameterStructBuilder<GBufferShaderParameters>::BuildMetadata("GBuffer");
	auto& parameters = builder.AllocGraphParameters(metadata);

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

static RasterPassRenderState CreateGBufferRasterState()
{
	RasterPassRenderState renderState;
	renderState.SetOpaqueBlend();
	renderState.SetDepthTest(DepthConvention::RasterComparison);
	renderState.SetDepthWrite(true);
	renderState.DisableStencil();

	return renderState;
}

void AddRasterizedGBufferMeshPass(FrameGraphBuilder& builder, const RenderFrame& frame, GpuMeshCache& gpuMeshCache, const RenderFrameGraphResources& resources)
{
	const RasterPassRenderState renderState = CreateGBufferRasterState();
	const auto& targets = resources.Transient.GBuffer;
	constexpr auto clear = FrameGraphAttachmentLoadAction::Clear;
	FrameGraphRasterPass attachments{
	    .Colors = {{
	        {.Handle = targets.BaseColor, .Load = clear, .Label = "BaseColor"},
	        {.Handle = targets.WorldNormal, .Load = clear, .Label = "WorldNormal"},
	        {.Handle = targets.WorldTangent, .Load = clear, .Label = "WorldTangent"},
	        {.Handle = targets.Material, .Load = clear, .Label = "Material"},
	        {.Handle = targets.Emissive, .Load = clear, .Label = "Emissive"},
	        {.Handle = targets.Subsurface, .Load = clear, .Label = "Subsurface"},
	        {.Handle = targets.MotionVector, .Load = clear, .Label = "MotionVector"},
	        {.Handle = targets.InstanceIdentity, .Load = clear, .Label = "InstanceIdentity"}}},
	    .DepthStencil = {.Handle = targets.DeviceZ, .Load = clear, .Label = "DeviceZ"},
	    .bHasDepthStencil = true};
	attachments.ColorCount = static_cast<std::uint32_t>(attachments.Colors.size());
	auto& parameters = BuildGBufferRasterParameters(builder, frame, resources);
	GBufferMeshPass meshPass(gpuMeshCache, frame.PreparedScene, frame.View);
	builder.DrawRaster(GlobalShader<GBufferPS>::GetRegistration().ShaderName, attachments, parameters, renderState, std::move(meshPass));
}
