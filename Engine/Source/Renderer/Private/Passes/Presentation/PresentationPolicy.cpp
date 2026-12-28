// Which view modes carry HDR scene color: those are tone mapped and may be resolved by the configured upscaler.

#include "Passes/Presentation/PresentationPolicy.h"

#include "Core/Public/Diagnostics/Error.h"

bool IsSceneColorHdr(RenderViewMode viewMode)
{
	switch (viewMode)
	{
		case RenderViewMode::Lit:
		case RenderViewMode::Wireframe:
		case RenderViewMode::DirectDiffuse:
		case RenderViewMode::DirectSpecular:
		case RenderViewMode::DirectSubsurface:
		case RenderViewMode::IndirectDiffuse:
		case RenderViewMode::IndirectSpecular:
			return true;
		case RenderViewMode::GBufferDiffuse:
		case RenderViewMode::GBufferWorldPixelNormal:
		case RenderViewMode::GBufferWorldVertexNormal:
		case RenderViewMode::GBufferWorldTangent:
		case RenderViewMode::GBufferRoughness:
		case RenderViewMode::GBufferMetallic:
		case RenderViewMode::GBufferEmissive:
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
