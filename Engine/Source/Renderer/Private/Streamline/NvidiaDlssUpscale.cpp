// DLSS Super Resolution as a pass of the frame's render graph.

#include "PCH.h"
#include "Streamline/NvidiaDlssUpscale.h"

#include "Core/Public/Diagnostics/Error.h"
#include "FrameGraph/FrameGraph.h"
#include "Providers/RendererImageProviderStack.h"
#include "Streamline/StreamlineResourceInterop.h"
#include "Streamline/StreamlineDlssProvider.h"
#include "Providers/UpscalerPass.h"

#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_upscalerPassLogger, "Renderer.UpscalerPass");

void AddNvidiaDlssUpscalePass(FrameGraph& graph, RenderViewportExtent renderExtent, RenderViewportExtent outputExtent, RendererImageProviderStack& imageProviders, const UpscalerPassResources& inputs)
{
	const RenderViewportExtent exposureExtent{1u, 1u};
	const std::array textures{
		StreamlineTextureBinding{inputs.InputColor, sl::kBufferTypeScalingInputColor, renderExtent, "InputColor"},
		StreamlineTextureBinding{inputs.Depth, sl::kBufferTypeDepth, renderExtent, "Depth"},
		StreamlineTextureBinding{inputs.MotionVectors, sl::kBufferTypeMotionVectors, renderExtent, "MotionVectors"},
		StreamlineTextureBinding{inputs.Exposure, sl::kBufferTypeExposure, exposureExtent, "Exposure"},
		StreamlineTextureBinding{inputs.OutputColor, sl::kBufferTypeScalingOutputColor, outputExtent, "OutputColor"}
	};

	for (const StreamlineTextureBinding& texture : textures)
	{
		if (!texture.Texture.IsValid())
		{
			throw Diagnostics::Error(std::string("NVIDIA DLSS requires a valid ") + texture.Name + " input.");
		}
	}

	StreamlineDlssProvider* const provider = imageProviders.GetUpscalerProvider();
	if (provider == nullptr)
	{
		throw Diagnostics::Error("NVIDIA DLSS graph construction has no initialized upscaler provider.");
	}

	graph.AddPass(
		"Upscaler",
		FrameGraphPassKind::ExternalProvider,
		[textures](PassResourceBuilder& resources) { DeclareStreamlineTextures(resources, textures); },
		[provider, textures, outputExtent](PassCommandContext& context)
		{
			StreamlineFrameResources resources;
			const bool bResolved = resources.Resolve(context, "Evaluate upscaler pass", textures);
			if (!bResolved || !provider->Evaluate(resources, outputExtent))
			{
				Diagnostics::Fatal(g_upscalerPassLogger, __FILE__, __LINE__, "The configured upscaler failed to evaluate the active frame.");
			}
		});
}
