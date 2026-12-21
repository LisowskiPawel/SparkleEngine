#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuides.h"

#include "Core/Public/Math/MathUtils.h"
#include "Frame/RenderFrame.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "Passes/Lighting/Restir/Reconstruction/RayReconstructionSurfaceGuidesShader.h"
#include "RayReconstruction/RayReconstructionSettings.h"
#include "ShaderData/SceneShaderParameters.h"

void AddRayReconstructionSurfaceGuidesPass(FrameGraphBuilder& builder, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	if (!ShouldUseRayReconstruction(frame.View.viewMode) || IsIndirectLightingAdmitted())
	{
		return;
	}

	const auto& gbuffer = resources.Transient.GBuffer;
	const auto& guides = resources.Transient.Lighting.ReconstructionGuides;

	auto& parameters = builder.AllocParameters<RayReconstructionSurfaceGuidesCS>();
	parameters->GBufferBaseColor = gbuffer.BaseColor;
	parameters->GBufferWorldNormal = gbuffer.WorldNormal;
	parameters->GBufferMaterial = gbuffer.Material;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;
	parameters->RayReconstructionDiffuseAlbedo = guides.DiffuseAlbedo;
	parameters->RayReconstructionSpecularAlbedo = guides.SpecularAlbedo;
	parameters->RayReconstructionRoughness = guides.Roughness;
	parameters->RayReconstructionSpecularHitDistance = guides.SpecularHitDistance;
	BindSceneShaderParameters(frame, parameters, resources);

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<RayReconstructionSurfaceGuidesCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}
