#include "Passes/Lighting/LightingComposite.h"

#include "Passes/Lighting/LightingCompositeShader.h"
#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"

void AddLightingCompositePass(FrameGraphBuilder& builder, RenderViewportExtent sceneExtent, const RenderFrameGraphResources& resources)
{
	const auto& lighting = resources.Transient.Lighting;
	auto& parameters = builder.AllocParameters<LightingCompositeCS>();
	parameters->SceneColor = resources.Transient.Scene.SceneColor;
	parameters->GBufferBaseColor = resources.Transient.GBuffer.BaseColor;
	parameters->GBufferDeviceZ = resources.Transient.GBuffer.DeviceZ;
	parameters->DirectDiffuse = lighting.DirectDiffuse;
	parameters->DirectSpecular = lighting.DirectSpecular;
	parameters->DirectSubsurface = lighting.DirectSubsurface;
	parameters->IndirectDiffuse = lighting.IndirectDiffuse;
	parameters->IndirectSpecular = lighting.IndirectSpecular;
	parameters->GBufferEmissive = resources.Transient.GBuffer.Emissive;

	builder.Dispatch<LightingCompositeCS>(parameters, ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u));
}
