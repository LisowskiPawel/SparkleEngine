// Runs a Streamline image feature as one pass of the frame graph.

#include "PCH.h"
#include "Integrations/NVIDIA/Streamline/StreamlineFeaturePass.h"

#include "Core/Public/Diagnostics/Error.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "Integrations/NVIDIA/Streamline/StreamlineViewConstants.h"
#include "Passes/RenderFrame.h"
#include "RHI/Public/Commands/RhiCommandList.h"

#include <format>

void RequireStreamlineSuccess(sl::Result result, std::string_view step)
{
	// The feature runs all the same when it exceeds the memory budget.
	const bool bFeatureFailed = result != sl::Result::eOk && result != sl::Result::eWarnOutOfVRAM;
	if (bFeatureFailed)
	{
		const std::string message = std::format("Streamline rejected {}. SDK result {}.", step, static_cast<int>(result));
		throw Diagnostics::Error(message);
	}
}

static const sl::FrameToken& SetFrameConstants(const RenderFrame& frame, DirectX::XMFLOAT2 ndcJitter)
{
	const auto frameIndex = static_cast<std::uint32_t>(frame.FrameId);
	sl::FrameToken* token = nullptr;
	const sl::Result acquired = slGetNewFrameToken(token, &frameIndex);
	RequireStreamlineSuccess(acquired, "the frame token");

	const sl::Constants constants = BuildStreamlineViewConstants(frame.View, ndcJitter);
	const sl::Result constantsSet = slSetConstants(constants, *token, kStreamlineViewport);
	RequireStreamlineSuccess(constantsSet, "the view constants");
	return *token;
}

static void EvaluateFeature(PassCommandContext& context, const StreamlineFeaturePassDesc& pass, const sl::FrameToken& token)
{
	auto* const commandBuffer = static_cast<sl::CommandBuffer*>(context.CommandList.GetNativeHandle().Value);
	const StreamlineFrameResources resources(context, pass.Textures);
	const sl::Result tagged = resources.TagForFrame(token, kStreamlineViewport, commandBuffer);
	RequireStreamlineSuccess(tagged, "the resource tags");

	const sl::BaseStructure* inputs[] = {&kStreamlineViewport};
	const sl::Result evaluated = slEvaluateFeature(pass.Feature, token, inputs, static_cast<std::uint32_t>(std::size(inputs)), commandBuffer);
	RequireStreamlineSuccess(evaluated, pass.Name);
}

void AddStreamlineFeaturePass(FrameGraph& graph, const RenderFrame& frame, StreamlineFeaturePassDesc pass)
{
	const sl::FrameToken& token = SetFrameConstants(frame, pass.NdcJitter);
	std::vector<PassResourceDeclaration> declarations = DescribeStreamlineTextureUsages(pass.Textures);
	const char* const name = pass.Name;
	graph.AddPass(name, FrameGraphPassKind::ExternalProvider, std::move(declarations), [pass = std::move(pass), &token](PassCommandContext& context) { EvaluateFeature(context, pass, token); });
}

void ReleaseStreamlineFeature(sl::Feature feature) noexcept
{
	// The SDK reports an error for a feature that never ran, which holds nothing to free.
	slFreeResources(feature, kStreamlineViewport);
}
