#pragma once

#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingCVars.h"
#include "Passes/RenderFrame.h"
#include "Passes/RenderFrameGraphResources.h"
#include "Passes/Lighting/Shadows/RayTracedShadowPassData.h"
#include "Passes/SceneShaderParameters.h"

template <typename TParameters> void BindRestirIndirectParameters(
	const RenderFrame& frame, TParameters& parameters, const RenderFrameGraphResources& resources)
{
	parameters->GBufferBaseColor = resources.Transient.GBuffer.BaseColor;
	parameters->GBufferWorldNormal = resources.Transient.GBuffer.WorldNormal;
	parameters->GBufferMaterial = resources.Transient.GBuffer.Material;
	parameters->GBufferSubsurface = resources.Transient.GBuffer.Subsurface;
	parameters->SceneDepth = resources.Transient.Scene.SceneDepth;

	BindSceneShaderParameters(frame, parameters, resources);
	BindRayTracedShadowParameters(frame.PreparedScene, parameters);

	const auto& gbuffer = resources.Transient.GBuffer;
	const auto& lighting = resources.Transient.Lighting;
	parameters->RestirIndirectBounceCount = ResolveRestirIndirectBounceCount();
	parameters->RestirIndirectTemporalReuse = CVarRestirIndirectTemporalReuse.Get() ? 1u : 0u;
	parameters->RestirIndirectSpatialReuse = CVarRestirIndirectSpatialReuse.Get() ? 1u : 0u;
	parameters->RestirIndirectEvaluateDiffuse = IsIndirectDiffuseActive(gbuffer.BaseColor, lighting.IndirectDiffuse) ? 1u : 0u;
	parameters->RestirIndirectEvaluateSpecular = IsIndirectSpecularActive(gbuffer.Material, lighting.IndirectSpecular) ? 1u : 0u;
	parameters->RestirIndirectTraceSecondaryShadows = IsIndirectShadowsActive() ? 1u : 0u;
}
