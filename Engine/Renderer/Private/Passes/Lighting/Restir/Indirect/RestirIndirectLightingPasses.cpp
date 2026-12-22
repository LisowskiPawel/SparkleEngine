#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingPasses.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectReservoirPasses.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectResolve.h"
#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "Passes/Lighting/LightingRenderTargets.h"
#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuides.h"
#include "Passes/Lighting/Restir/Reconstruction/RestirRayReconstructionResources.h"

#include <array>

void AddRestirIndirectLightingPasses(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	CreateIndirectLightingRenderTargets(builder, sceneExtent, resources);
	const auto& lighting = resources.Transient.Lighting;
	builder.ClearColorAttachments("IndirectLightingTargetClear", sceneExtent, std::array{lighting.IndirectDiffuse, lighting.IndirectSpecular});

	CreateRayReconstructionGuideRenderTargets(builder, sceneExtent, resources);
	const auto& guides = lighting.ReconstructionGuides;
	const std::array guideTargets{guides.DiffuseAlbedo, guides.SpecularAlbedo, guides.Roughness, guides.SpecularHitDistance};
	builder.ClearColorAttachments("RayReconstructionGuideClear", sceneExtent, guideTargets);
	AddRayReconstructionSurfaceGuidesPass(builder, frame, sceneExtent, resources);

	if (!IsIndirectLightingAdmitted())
	{
		return;
	}

	AddRestirIndirectReservoirPasses(builder, frame, sceneExtent, resources);
	AddRestirIndirectResolvePass(builder, frame, sceneExtent, resources);
}
