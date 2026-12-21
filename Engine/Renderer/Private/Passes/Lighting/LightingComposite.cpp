#include "Passes/Lighting/LightingComposite.h"

#include "Passes/Lighting/LightingCompositeShader.h"
#include "Core/Public/Math/MathUtils.h"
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

	const std::uint32_t groupCountX = MathUtils::DivideRoundUp(sceneExtent.Width, 8u);
	const std::uint32_t groupCountY = MathUtils::DivideRoundUp(sceneExtent.Height, 8u);

	builder.Dispatch<LightingCompositeCS>(parameters, ComputeDispatchDesc{groupCountX, groupCountY, 1u});
}
