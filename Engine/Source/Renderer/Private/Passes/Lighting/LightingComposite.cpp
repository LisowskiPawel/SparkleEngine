// Sums the direct, indirect and emitted light of each surface into the scene color.

#include "Passes/Lighting/LightingComposite.h"

#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Passes/GBuffer/GBufferResources.h"
#include "Passes/Lighting/Restir/Direct/RestirDirectLightingResources.h"
#include "Passes/Lighting/Restir/Indirect/RestirIndirectLightingResources.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <array>

class LightingCompositeCS final : public GlobalShader<LightingCompositeCS>
{
public:
	BEGIN_SHADER_PARAMETER_STRUCT(Parameters, )
		SHADER_PARAMETER_TEXTURE_UAV(RWTexture2D, SceneColor)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferDeviceZ)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DirectDiffuse)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DirectSpecular)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, DirectSubsurface)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, IndirectDiffuse)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, IndirectSpecular)
		SHADER_PARAMETER_TEXTURE_SRV(Texture2D, GBufferEmissive)
	END_SHADER_PARAMETER_STRUCT()
};

IMPLEMENT_GLOBAL_SHADER(LightingCompositeCS, "/Engine/Passes/Lighting/LightingComposite.hlsl", "main", Compute);

FrameGraphTextureHandle AddLightingCompositePass(
	FrameGraph& graph,
	RenderViewportExtent sceneExtent,
	const GBufferTextures& gbuffer,
	const DirectLightingTextures& direct,
	const IndirectLightingTextures& indirect)
{
	// The composite writes only pixels that show a surface; the sky pass fills the rest.
	const FrameGraphTextureHandle sceneColor = graph.CreateTexture({.Name = "SceneColor", .Extent = sceneExtent, .Format = PixelFormat::R32G32B32A32_Float});
	graph.ClearColorAttachments("SceneColor.Clear", std::array{sceneColor});

	auto* parameters = graph.AllocParameters<LightingCompositeCS>();
	parameters->SceneColor = sceneColor;
	parameters->GBufferDeviceZ = gbuffer.DeviceZ;
	parameters->GBufferEmissive = gbuffer.Emissive;
	parameters->DirectDiffuse = direct.Diffuse;
	parameters->DirectSpecular = direct.Specular;
	parameters->DirectSubsurface = direct.Subsurface;
	parameters->IndirectDiffuse = indirect.Diffuse;
	parameters->IndirectSpecular = indirect.Specular;

	const auto groupCount = ComputeDispatchDesc::Cover2D(sceneExtent, 8u, 8u);
	graph.Dispatch<LightingCompositeCS>(parameters, groupCount);
	return sceneColor;
}
