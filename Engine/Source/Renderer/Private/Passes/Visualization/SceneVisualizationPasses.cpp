#include "Passes/Visualization/SceneVisualizationPasses.h"

#include "Passes/RenderFrame.h"
#include "Passes/Visualization/GBufferVisualization.h"
#include "Passes/Visualization/GpuSceneVisualization.h"
#include "Passes/Visualization/LightingVisualization.h"

void AddSceneVisualizationPasses(FrameGraph& graph, const RenderFrame& frame, RenderViewportExtent sceneExtent, RenderFrameGraphResources& resources)
{
	switch (frame.View.viewMode)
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
			AddGBufferVisualizationPass(graph, frame, sceneExtent, resources);
			return;
		case RenderViewMode::DirectDiffuse:
		case RenderViewMode::DirectSpecular:
		case RenderViewMode::DirectSubsurface:
		case RenderViewMode::IndirectDiffuse:
		case RenderViewMode::IndirectSpecular:
			AddLightingVisualizationPass(graph, frame, sceneExtent, resources);
			return;
		case RenderViewMode::GpuSceneInstances:
			AddGpuSceneVisualizationPass(graph, sceneExtent, resources);
			return;
		case RenderViewMode::Lit:
		case RenderViewMode::Wireframe:
		case RenderViewMode::Count:
		default:
			return;
	}
}
