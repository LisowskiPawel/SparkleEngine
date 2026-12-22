#include "FrameGraph/Builder/PassResourceBuilder.h"
#include "FrameGraph/FrameGraphRasterPass.h"
#include "Core/Public/Diagnostics/Error.h"

#include <cassert>
#include <string>

PassResourceBuilder::PassResourceBuilder(std::vector<PassResourceDeclaration>& declarations) noexcept :
	m_declarations(declarations)
{
}

void PassResourceBuilder::DeclareUsage(FrameGraphResourceHandle handle, ResourceUsage usage, std::string_view label) noexcept
{
	assert(handle.IsValid());
	assert(ReadsFromUsage(usage) || WritesToUsage(usage));
	m_declarations.push_back(PassResourceDeclaration{.handle = handle, .usage = usage, .label = std::string(label)});
}

void PassResourceBuilder::DeclareRasterAttachments(const FrameGraphRasterPass& pass)
{
	if (pass.ColorCount > pass.Colors.size())
	{
		throw Diagnostics::Error("Raster pass exceeds the supported number of color attachments.");
	}
	for (std::uint32_t index = 0; index < pass.ColorCount; ++index)
	{
		const auto& color = pass.Colors[index];
		if (!color.Handle.IsValid())
		{
			throw Diagnostics::Error("Raster color attachment is not fully declared through the graph.");
		}
		DeclareUsage(color.Handle.GetResourceHandle(), ResourceUsage::RenderTarget, color.Label);
	}
	if (pass.bHasDepthStencil)
	{
		const auto& depth = pass.DepthStencil;
		if (!depth.Handle.IsValid())
		{
			throw Diagnostics::Error("Raster depth-stencil attachment is not fully declared through the graph.");
		}
		const auto usage = depth.DepthStencilAccess == FrameGraphDepthStencilAccess::ReadOnly ? ResourceUsage::DepthRead : ResourceUsage::DepthWrite;
		DeclareUsage(depth.Handle.GetResourceHandle(), usage, depth.Label);
	}
}
