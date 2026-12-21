#include "Passes/Lighting/LightingTargetClear.h"

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "FrameGraph/Builder/FrameGraphBuilder.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/ResourceUsage.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <array>
#include <cassert>

void AddLightingTargetClearPass(FrameGraphBuilder& builder, std::string_view name, RenderViewportExtent extent, std::span<const FrameGraphTextureHandle> targets)
{
	FrameGraphRasterPass rasterPass;
	assert(!targets.empty() && targets.size() <= rasterPass.Colors.size());
	rasterPass.ColorCount = static_cast<std::uint32_t>(targets.size());
	for (std::size_t index = 0; index < targets.size(); ++index)
	{
		rasterPass.Colors[index] = {.Handle = targets[index], .Load = FrameGraphAttachmentLoadAction::Clear};
	}

	builder.AddPass(
		name,
		EFrameGraphPassKind::Raster,
		[rasterPass](PassResourceBuilder& resources)
		{
			for (const auto& target : std::span(rasterPass.Colors).first(rasterPass.ColorCount))
			{
				resources.DeclareUsage(target.Handle.GetResourceHandle(), ResourceUsage::RenderTarget, "LightingTarget");
			}
		},
		[rasterPass, extent](PassCommandContext& context)
		{
			RenderCommandList& commandList = context.Commands.GetRenderCommandList();
			const RhiRect scissorRect{.Left = 0, .Top = 0, .Right = static_cast<std::int32_t>(extent.Width), .Bottom = static_cast<std::int32_t>(extent.Height)};
			commandList.SetScissorRect(scissorRect);
			context.Resources.BeginRasterPass(commandList, rasterPass);
			commandList.EndRasterPass();
		});
}

void AddSceneColorClearPass(FrameGraphBuilder& builder, RenderViewportExtent extent, const RenderFrameGraphResources& resources)
{
	const std::array targets{resources.Transient.Scene.SceneColor};
	AddLightingTargetClearPass(builder, "SceneColor.Clear", extent, targets);
}

void AddDirectLightingClearPass(FrameGraphBuilder& builder, RenderViewportExtent extent, const RenderFrameGraphResources& resources)
{
	const auto& lighting = resources.Transient.Lighting;
	const std::array targets{lighting.DirectDiffuse, lighting.DirectSpecular, lighting.DirectSubsurface};
	AddLightingTargetClearPass(builder, "DirectLightingTargetClear", extent, targets);
}

void AddIndirectLightingClearPass(FrameGraphBuilder& builder, RenderViewportExtent extent, const RenderFrameGraphResources& resources)
{
	const auto& lighting = resources.Transient.Lighting;
	const std::array targets{lighting.IndirectDiffuse, lighting.IndirectSpecular};
	AddLightingTargetClearPass(builder, "IndirectLightingTargetClear", extent, targets);
}

void AddRayReconstructionGuideClearPass(FrameGraphBuilder& builder, RenderViewportExtent extent, const RenderFrameGraphResources& resources)
{
	const auto& guides = resources.Transient.Lighting.ReconstructionGuides;
	const std::array targets{guides.DiffuseAlbedo, guides.SpecularAlbedo, guides.Roughness, guides.SpecularHitDistance};
	AddLightingTargetClearPass(builder, "RayReconstructionGuideClear", extent, targets);
}
