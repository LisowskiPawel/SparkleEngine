#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectReservoirPasses.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectResolve.h"
#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "Passes/Lighting/LightingRenderTargets.h"
#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuides.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstructionResources.h"

#include <array>

void AddRestirIndirectLightingPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	CreateIndirectLightingRenderTargets(graph, sceneExtent, resources);
	const auto& lighting = resources.Transient.Lighting;
	graph.ClearColorAttachments("IndirectLightingTargetClear", sceneExtent, std::array{lighting.IndirectDiffuse, lighting.IndirectSpecular});

	CreateRayReconstructionGuideRenderTargets(graph, sceneExtent, resources);
	const auto& guides = lighting.ReconstructionGuides;
	const std::array guideTargets{guides.DiffuseAlbedo, guides.SpecularAlbedo, guides.Roughness, guides.SpecularHitDistance};
	graph.ClearColorAttachments("RayReconstructionGuideClear", sceneExtent, guideTargets);
	AddRayReconstructionSurfaceGuidesPass(graph, frame, sceneExtent, resources);

	if (!IsIndirectLightingAdmitted())
	{
		return;
	}

	AddRestirIndirectReservoirPasses(graph, frame, sceneExtent, resources);
	AddRestirIndirectResolvePass(graph, frame, sceneExtent, resources);
}
