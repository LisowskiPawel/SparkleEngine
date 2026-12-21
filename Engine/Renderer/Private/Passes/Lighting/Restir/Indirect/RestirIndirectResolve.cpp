#include "Passes/Lighting/Restir/Indirect/RestirIndirectResolve.h"

#include "Frame/RenderFrame.h"
#include "Core/Public/Math/MathUtils.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaders.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectShaderParameters.h"
#include "RayReconstruction/RayReconstructionSettings.h"

void AddRestirIndirectResolvePass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	auto& parameters = builder.AllocParameters<RestirIndirectResolveCS>();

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

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<RestirIndirectResolveCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}
