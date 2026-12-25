#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuides.h"

#include "Passes/RenderFrame.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuidesShader.h"
#include "Providers/RayReconstructionSettings.h"
#include "Passes/SceneShaderParameters.h"

void AddRayReconstructionSurfaceGuidesPass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	if (!ShouldUseRayReconstruction(frame.View.viewMode) || IsIndirectLightingAdmitted())
	{
		return;
	}

	const auto& gbuffer = resources.Transient.GBuffer;
	const auto& guides = resources.Transient.Lighting.ReconstructionGuides;

	auto& parameters = graph.AllocParameters<RayReconstructionSurfaceGuidesCS>();
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldNormal = gbuffer.WorldNormal;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	parameters->RayReconstructionDiffuseAlbedo = guides.DiffuseAlbedo;
	parameters->RayReconstructionSpecularAlbedo = guides.SpecularAlbedo;
	parameters->RayReconstructionRoughness = guides.Roughness;
	parameters->RayReconstructionSpecularHitDistance = guides.SpecularHitDistance;
	BindSceneShaderParameters(frame, parameters, resources);

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<RayReconstructionSurfaceGuidesCS>(parameters, groupCount);
}
