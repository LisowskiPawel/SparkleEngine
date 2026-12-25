#include "Passes/Lighting/Restir/Indirect/RestirIndirectResolve.h"

#include "Passes/RenderFrame.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaderParameters.h"
#include "Providers/RayReconstructionSettings.h"

void AddRestirIndirectResolvePass(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	auto& parameters = graph.AllocParameters<RestirIndirectResolveCS>();

	parameters->RayReconstructionDiffuseAlbedo = resources.Transient.Lighting.ReconstructionGuides.DiffuseAlbedo;
	parameters->RayReconstructionSpecularAlbedo = resources.Transient.Lighting.ReconstructionGuides.SpecularAlbedo;
	parameters->RayReconstructionRoughness = resources.Transient.Lighting.ReconstructionGuides.Roughness;
	parameters->RayReconstructionSpecularHitDistance = resources.Transient.Lighting.ReconstructionGuides.SpecularHitDistance;
	parameters->WriteRayReconstructionGuides = ShouldUseRayReconstruction(frame.View.viewMode) ? 1u : 0u;

	parameters->CurrentReservoirSampleTexture = resources.History.RestirIndirectReservoir.Sample.Current;
	parameters->CurrentReservoirWeightTexture = resources.History.RestirIndirectReservoir.Weight.Current;
	parameters->IndirectDiffuse = resources.Transient.Lighting.IndirectDiffuse;
	parameters->IndirectSpecular = resources.Transient.Lighting.IndirectSpecular;
	BindRestirIndirectParameters(frame, parameters, resources);

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<RestirIndirectResolveCS>(parameters, groupCount);
}
