// Replaces the scene color with the debug view the view mode asks for.

#include "Passes/Visualization/SceneVisualizationPasses.h"

#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/RenderFrame.h"
#include "Passes/Visualization/GBufferVisualization.h"
#include "Passes/Visualization/GpuSceneVisualization.h"
#include "Passes/Visualization/LightingVisualization.h"

void AddSceneVisualizationPasses(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GBufferTextures& gbuffer,
	const DirectLightingTextures& direct,
	const IndirectLightingTextures& indirect,
	FrameGraphTextureHandle sceneColor)
{
	switch (frame.View.ViewMode)
	{
		case RenderViewMode::GBufferDiffuse:
		case RenderViewMode::GBufferWorldNormal:
		case RenderViewMode::GBufferWorldTangent:
		case RenderViewMode::GBufferRoughness:
		case RenderViewMode::GBufferMetallic:
		case RenderViewMode::GBufferEmissive:
		case RenderViewMode::GBufferAmbientOcclusion:
		case RenderViewMode::GBufferSubsurfaceColor:
		case RenderViewMode::GBufferSubsurfaceStrength:
			AddGBufferVisualizationPass(graph, frame, gbuffer, sceneColor);
			return;

		case RenderViewMode::DirectDiffuse:
		case RenderViewMode::DirectSpecular:
		case RenderViewMode::DirectSubsurface:
		case RenderViewMode::IndirectDiffuse:
		case RenderViewMode::IndirectSpecular:
			AddLightingVisualizationPass(graph, frame, direct, indirect, sceneColor);
			return;

		case RenderViewMode::GpuSceneInstances:
			AddGpuSceneVisualizationPass(graph, frame.View.RenderExtent, gbuffer.InstanceIdentity, sceneColor);
			return;

		case RenderViewMode::Lit:
		case RenderViewMode::Wireframe:
		case RenderViewMode::Count:
		default:
			return;
	}
}
