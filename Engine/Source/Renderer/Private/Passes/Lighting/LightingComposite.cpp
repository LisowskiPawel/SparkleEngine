#include "Passes/Lighting/LightingComposite.h"

#include "Passes/Lighting/LightingCompositeShader.h"
#include "Passes/RenderFrameGraphResources.h"
#include "FrameGraph/FrameGraph.h"

void AddLightingCompositePass(FrameGraph& graph, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	const auto& lighting = resources.Transient.Lighting;
	auto& parameters = graph.AllocParameters<LightingCompositeCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferBaseColor = resources.Transient.GBuffer.BaseColor;
	parameters->GBufferDeviceZ = resources.Transient.GBuffer.DeviceZ;
	parameters->DirectDiffuse = lighting.DirectDiffuse;
	parameters->DirectSpecular = lighting.DirectSpecular;
	parameters->DirectSubsurface = lighting.DirectSubsurface;
	parameters->IndirectDiffuse = lighting.IndirectDiffuse;
	parameters->IndirectSpecular = lighting.IndirectSpecular;
	parameters->GBufferEmissive = resources.Transient.GBuffer.Emissive;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<LightingCompositeCS>(parameters, groupCount);
}
