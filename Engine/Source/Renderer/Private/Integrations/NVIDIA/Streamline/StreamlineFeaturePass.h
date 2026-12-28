// Runs a Streamline image feature as one pass of the frame graph.

#pragma once

#include "Integrations/NVIDIA/Streamline/StreamlineResourceInterop.h"

#include <DirectXMath.h>
#include <sl.h>

#include <string_view>
#include <vector>

class FrameGraph;
struct RenderFrame;

// The renderer shows one view, and Streamline keeps the features' history and options under its viewport.
inline const sl::ViewportHandle kStreamlineViewport{0u};

struct StreamlineFeaturePassDesc final
{
	const char* Name = nullptr;
	sl::Feature Feature = 0u;

	// The sub-pixel offset the input color was sampled with.
	DirectX::XMFLOAT2 NdcJitter = {};
	std::vector<StreamlineTextureBinding> Textures;
};

// Throws when the SDK refused a step the frame cannot do without.
void RequireStreamlineSuccess(sl::Result result, std::string_view step);

// The feature's options are set before the pass is added; at most one feature runs per frame.
void AddStreamlineFeaturePass(FrameGraph& graph, const RenderFrame& frame, StreamlineFeaturePassDesc pass);

// Frees the feature's history and working memory. The GPU must be done with them.
void ReleaseStreamlineFeature(sl::Feature feature) noexcept;
