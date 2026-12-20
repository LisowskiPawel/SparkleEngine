#include "FrameGraph/Builder/FrameGraphCopyPasses.h"

#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/Execution/PassCommandContext.h"

namespace FrameGraphCopyPasses
{
	void AddTextureCopy(FrameGraphBuilder& builder, std::string_view name, FrameGraphTextureHandle destination, FrameGraphTextureHandle source)
	{
		builder.AddPass(
			name,
			EFrameGraphPassKind::Transfer,
			[destination, source](PassResourceBuilder& resources)
			{
				resources.DeclareUsage(source.GetResourceHandle(), ResourceUsage::CopySource, "Source");
				resources.DeclareUsage(destination.GetResourceHandle(), ResourceUsage::CopyDest, "Destination");
			},
			[destination, source](PassCommandContext& context) { context.Resources.CopyTexture(context.Commands.GetRenderCommandList(), destination, source); },
			EFrameGraphQueuePreference::Copy);
	}

	void AddBufferCopy(FrameGraphBuilder& builder, std::string_view name, FrameGraphBufferHandle destination, FrameGraphBufferHandle source)
	{
		builder.AddPass(
			name,
			EFrameGraphPassKind::Transfer,
			[destination, source](PassResourceBuilder& resources)
			{
				resources.DeclareUsage(source.GetResourceHandle(), ResourceUsage::CopySource, "Source");
				resources.DeclareUsage(destination.GetResourceHandle(), ResourceUsage::CopyDest, "Destination");
			},
			[destination, source](PassCommandContext& context) { context.Resources.CopyBuffer(context.Commands.GetRenderCommandList(), destination, source); },
			EFrameGraphQueuePreference::Copy);
	}
}
