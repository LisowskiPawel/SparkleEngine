#pragma once

#include "Passes/Lighting/Restir/Indirect/IndirectLightingControls.h"
#include "RayTracing/Effects/RestirLighting/RestirIndirectLightingCVars.h"
#include "Frame/RenderFrame.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "RayTracing/Effects/Shadows/RayTracedShadowPassData.h"
#include "ShaderData/SceneShaderParameters.h"

template <typename TParameters> void BindRestirIndirectParameters(
	FrameGraphBuilder& builder, const RenderFrame& frame, TParameters& parameters, const RenderFrameGraphResources& resources)
{
	parameters->GBufferBaseColor = builder.CreateSRV(resources.Transient.GBuffer.BaseColor);
	parameters->GBufferWorldNormal = builder.CreateSRV(resources.Transient.GBuffer.WorldNormal);
	parameters->GBufferMaterial = builder.CreateSRV(resources.Transient.GBuffer.Material);
	parameters->SceneDepth = builder.CreateSRV(resources.Transient.Scene.SceneDepth);

	BindSceneShaderParameters(builder, frame, parameters, resources);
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
