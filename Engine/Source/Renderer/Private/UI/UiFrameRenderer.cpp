// Draws the frame's UI over the presented image and makes the viewport's image available to it.

#include "UI/UiFrameRenderer.h"

#include "FrameGraph/FrameGraph.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/Device/RhiImGuiRenderer.h"
#include "UI/UiRenderPacketPlayer.h"
#include "Viewport/ViewportFrameProducts.h"

UiFrameRenderer::UiFrameRenderer(RhiDeviceResources& deviceResources, bool bOwnsBackend) :
	m_deviceResources(deviceResources),
	m_packetPlayer(std::make_unique<UiRenderPacketPlayer>()),
	m_bOwnsBackend(bOwnsBackend)
{
	if (m_bOwnsBackend)
	{
		m_deviceResources.GetDynamicRhi().GetImGuiRenderer().Initialize();
	}
}

UiFrameRenderer::~UiFrameRenderer() noexcept
{
	if (m_bOwnsBackend)
	{
		m_packetPlayer->Shutdown(m_deviceResources.GetDynamicRhi().GetImGuiRenderer());
		m_deviceResources.GetDynamicRhi().GetImGuiRenderer().Shutdown();
	}
}

void UiFrameRenderer::BeginFrame() noexcept
{
	if (m_bOwnsBackend)
	{
		m_deviceResources.GetDynamicRhi().GetImGuiRenderer().BeginFrame();
	}
}

void UiFrameRenderer::Render(const UiRenderPacket& packet, FrameGraph* frameGraph, const ViewportFrameProducts& viewportProducts) noexcept
{
	m_packetPlayer->SynchronizeTextures(packet, m_deviceResources.GetDynamicRhi().GetImGuiRenderer());

	if (packet.UiFrameId == 0)
	{
		m_viewportTexture = {};
		m_viewportTextureId = 0;
		return;
	}
	RenderViewport(packet, frameGraph, viewportProducts);
}

bool UiFrameRenderer::BeginViewportPresentation(FrameGraph& frameGraph, const ViewportFrameProducts& viewportProducts) noexcept
{
	const FrameGraphTextureHandle texture = viewportProducts.FinalColorLdr;
	if (!texture.IsValid())
	{
		return false;
	}

	TransitionViewportProduct(frameGraph, texture, RhiResourceState::ShaderResource);
	const RhiGpuDescriptorHandle shaderResourceView = frameGraph.ResolveShaderResourceView(texture);
	const std::uint64_t textureId = m_deviceResources.GetDynamicRhi().GetImGuiRenderer().ResolveTextureId(shaderResourceView);
	const UiTextureHandle viewportTexture = UiTextureHandle::Viewport(viewportProducts.Generation);
	if (textureId == 0u || !viewportTexture)
	{
		TransitionViewportProduct(frameGraph, texture, RhiResourceState::Common);
		return false;
	}

	m_viewportTexture = viewportTexture;
	m_viewportTextureId = textureId;
	return true;
}

void UiFrameRenderer::RenderViewport(const UiRenderPacket& packet, FrameGraph* frameGraph, const ViewportFrameProducts& viewportProducts) noexcept
{
	const bool bMatchingViewportGeneration = frameGraph != nullptr && packet.ViewportGeneration == viewportProducts.Generation;
	const bool bPresentingViewport = bMatchingViewportGeneration && (BeginViewportPresentation(*frameGraph, viewportProducts));
	if (!bPresentingViewport)
	{
		m_viewportTexture = {};
		m_viewportTextureId = 0;
	}

	if (packet.HasDrawData())
	{
		constexpr float clearColor[4] = {0.06f, 0.06f, 0.07f, 1.0f};
		RhiPresentationService& presentation = m_deviceResources.GetDynamicRhi().GetPresentationService();
		RhiCommandList& commandList = m_deviceResources.GetCurrentGraphicsCommandList();
		presentation.BeginPresentRenderPass(commandList, clearColor);
		m_packetPlayer->Render(packet, m_viewportTexture, m_viewportTextureId, m_deviceResources.GetDynamicRhi().GetImGuiRenderer(), commandList);
		presentation.EndPresentRenderPass();
	}
	if (bPresentingViewport)
	{
		TransitionViewportProduct(*frameGraph, viewportProducts.FinalColorLdr, RhiResourceState::Common);
	}
}

void UiFrameRenderer::TransitionViewportProduct(FrameGraph& frameGraph, FrameGraphTextureHandle texture, RhiResourceState after) noexcept
{
	const RhiResourceHandle resource = frameGraph.ResolveResource(texture);
	if (!resource)
	{
		return;
	}

	const FrameGraphResourceHandle resourceHandle = texture;
	const RhiResourceState before = frameGraph.GetTrackedResourceState(resourceHandle);
	if (before == after)
	{
		return;
	}

	RhiCommandList& commandList = m_deviceResources.GetCurrentGraphicsCommandList();
	commandList.TransitionResource(resource, before, after);
	frameGraph.UpdateTrackedResourceState(resourceHandle, after);
}
