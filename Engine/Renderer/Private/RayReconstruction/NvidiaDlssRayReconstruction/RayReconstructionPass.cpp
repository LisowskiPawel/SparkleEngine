#include "../../PCH.h"
#include "RayReconstruction/RayReconstructionPass.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "RayReconstruction/NvidiaDlssRayReconstruction/NvidiaDlssRayReconstructionProvider.h"
#include "Streamline/StreamlineResourceInterop.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rayReconstructionPassLogger, "Renderer.RayReconstructionPass");

void AddRayReconstructionPass(
    FrameGraphBuilder& builder,
    NvidiaDlssRayReconstructionProvider& provider,
    const char* passName,
    RenderViewportExtent renderExtent,
    RenderViewportExtent outputExtent,
    const RayReconstructionPassResources& inputs)
{
	const RenderViewportExtent exposureExtent{1u, 1u};
	const std::array textures{
	    StreamlineTextureBinding{inputs.NoisyInputColor, sl::kBufferTypeScalingInputColor, renderExtent, "NoisyInputColor"},
	    StreamlineTextureBinding{inputs.OutputColor, sl::kBufferTypeScalingOutputColor, outputExtent, "OutputColor"},
	    StreamlineTextureBinding{inputs.Depth, sl::kBufferTypeDepth, renderExtent, "Depth"},
	    StreamlineTextureBinding{inputs.MotionVectors, sl::kBufferTypeMotionVectors, renderExtent, "MotionVectors"},
	    StreamlineTextureBinding{inputs.Exposure, sl::kBufferTypeExposure, exposureExtent, "Exposure"},
	    StreamlineTextureBinding{inputs.Normals, sl::kBufferTypeNormals, renderExtent, "Normals"},
	    StreamlineTextureBinding{inputs.Roughness, sl::kBufferTypeRoughness, renderExtent, "Roughness"},
	    StreamlineTextureBinding{inputs.DiffuseAlbedo, sl::kBufferTypeAlbedo, renderExtent, "DiffuseAlbedo"},
	    StreamlineTextureBinding{inputs.SpecularAlbedo, sl::kBufferTypeSpecularAlbedo, renderExtent, "SpecularAlbedo"},
	    StreamlineTextureBinding{inputs.SpecularHitDistance, sl::kBufferTypeSpecularHitDistance, renderExtent, "SpecularHitDistance"}};

	builder.AddPass(
	    passName,
	    EFrameGraphPassKind::ExternalProvider,
	    [textures](PassResourceBuilder& resources) { DeclareStreamlineTextures(resources, textures); },
	    [&provider, textures, outputExtent, passName](PassCommandContext& context)
	    {
		    StreamlineFrameResources resources;
		    const bool bResolved = resources.Resolve(context, passName, textures);
		    if (!bResolved || !provider.Evaluate(resources, outputExtent))
		    {
			    Diagnostics::Fatal(g_rayReconstructionPassLogger, __FILE__, __LINE__, "The configured ray-reconstruction provider failed to evaluate the active frame.");
		    }
	    });
}
