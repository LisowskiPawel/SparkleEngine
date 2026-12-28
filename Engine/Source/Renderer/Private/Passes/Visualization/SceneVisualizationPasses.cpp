// Replaces the scene color with the debug view the view mode asks for.

#include "Passes/Visualization/SceneVisualizationPasses.h"

#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Visualization/GBufferVisualization.h"
#include "Passes/Visualization/GpuSceneVisualization.h"
#include "Passes/Visualization/LightingVisualization.h"
#include "View/RenderView.h"

void AddSceneVisualizationPasses(
	FrameGraph& graph,
	const RenderView& view,
	const GBufferTextures& gbuffer,
	const DirectLightingTextures& direct,
	const IndirectLightingTextures& indirect,
	FrameGraphTextureHandle sceneColor)
{
	switch (view.ViewMode)
	{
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
			AddGBufferVisualizationPass(graph, view, gbuffer, sceneColor);
			return;

		case RenderViewMode::DirectDiffuse:
		case RenderViewMode::DirectSpecular:
		case RenderViewMode::DirectSubsurface:
		case RenderViewMode::IndirectDiffuse:
		case RenderViewMode::IndirectSpecular:
			AddLightingVisualizationPass(graph, view, direct, indirect, sceneColor);
			return;

		case RenderViewMode::GpuSceneInstances:
			AddGpuSceneVisualizationPass(graph, view.RenderExtent, gbuffer.InstanceIdentity, sceneColor);
			return;

		case RenderViewMode::Lit:
		case RenderViewMode::Wireframe:
		case RenderViewMode::Count:
		default:
			return;
	}
}
