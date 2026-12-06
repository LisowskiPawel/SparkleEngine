#include "PCH.h"
#include "Passes/Presentation/PresentationPolicy.h"

#include "Core/Public/Diagnostics/Error.h"

bool IsSceneColorHdr(RenderViewMode viewMode)
{
	switch (viewMode)
	{
		case RenderViewMode::Lit:
		case RenderViewMode::ReferencePathTracer:
		case RenderViewMode::Wireframe:
		case RenderViewMode::GBufferEmissive:
		case RenderViewMode::DirectDiffuse:
		case RenderViewMode::DirectSpecular:
		case RenderViewMode::DirectSubsurface:
		case RenderViewMode::IndirectDiffuse:
		case RenderViewMode::IndirectSpecular:
			return true;
		case RenderViewMode::GBufferDiffuse:
		case RenderViewMode::GBufferWorldNormal:
		case RenderViewMode::GBufferWorldTangent:
		case RenderViewMode::GBufferRoughness:
		case RenderViewMode::GBufferMetallic:
		case RenderViewMode::GBufferAmbientOcclusion:
		case RenderViewMode::GBufferSubsurfaceColor:
		case RenderViewMode::GBufferSubsurfaceStrength:
		case RenderViewMode::GpuSceneInstances:
			return false;
		case RenderViewMode::Count:
		default:
			throw Diagnostics::Error("Presentation graph construction received an invalid view mode.");
	}
}

SceneUpscalingMethod ResolveSceneUpscalingMethod(RenderViewMode viewMode)
{
	const bool bUseLinearUpscaling = viewMode == RenderViewMode::ReferencePathTracer || !IsSceneColorHdr(viewMode);
	return bUseLinearUpscaling ? SceneUpscalingMethod::Linear : SceneUpscalingMethod::ConfiguredProvider;
}
